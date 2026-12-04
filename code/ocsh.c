
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <ctype.h>
#include <errno.h>
#include <readline/readline.h>
#include <readline/history.h>

#define N 256

static int status, exiting;
static pid_t last_bg;
static volatile sig_atomic_t interrupted;

static int run(const char *line);
static int script(FILE *f);

/* Gestion de Ctrl+C */
static void sigint(int s) {
    (void)s;
    interrupted = 1;
    write(1, "\n", 1);
}

/* Recuperation des processus enfants termines */
static void reap(int s) {
    (void)s;
    int e = errno;

    while (waitpid(-1, NULL, WNOHANG) > 0) {
    }

    errno = e;
}

/* Affichage des erreurs */
static void fail(const char *s) {
    perror(s);
}

/* Suppression des espaces inutiles */
static char *trim(char *s) {
    while (isspace((unsigned char)*s))
        s++;

    char *e = s + strlen(s);

    while (e > s && isspace((unsigned char)e[-1]))
        *--e = 0;

    return s;
}

/* Recuperation du code de retour */
static int result(int s) {
    return WIFEXITED(s) ? WEXITSTATUS(s) :
           WIFSIGNALED(s) ? 128 + WTERMSIG(s) : 1;
}

/* Ajout dynamique de caracteres */
static void append(char **s, size_t *n,
                   const char *v, size_t k) {
    char *p = realloc(*s, *n + k + 1);

    if (!p) {
        perror("realloc");
        exit(1);
    }

    *s = p;
    memcpy(p + *n, v, k);
    *n += k;
    p[*n] = 0;
}

/* Substitution de commandes */
static char *capture(const char *cmd) {
    int p[2];

    if (pipe(p) < 0) {
        fail("pipe");
        return strdup("");
    }

    sigset_t m, old;

    sigemptyset(&m);
    sigaddset(&m, SIGCHLD);
    sigprocmask(SIG_BLOCK, &m, &old);

    fflush(NULL);

    pid_t id = fork();

    if (id == 0) {
        close(p[0]);
        dup2(p[1], 1);
        close(p[1]);

        sigprocmask(SIG_SETMASK, &old, NULL);

        int r = run(cmd);

        fflush(NULL);
        _exit(r);
    }

    close(p[1]);

    char *out = strdup("");
    size_t n = 0;
    char b[1024];
    ssize_t k;

    while ((k = read(p[0], b, sizeof b)) > 0)
        append(&out, &n, b, (size_t)k);

    close(p[0]);

    if (id > 0) {
        while (waitpid(id, NULL, 0) < 0 &&
               errno == EINTR) {
        }
    } else {
        fail("fork");
    }

    sigprocmask(SIG_SETMASK, &old, NULL);

    while (n && out[n - 1] == '\n')
        out[--n] = 0;

    return out;
}

/* Analyse lexicale */
typedef struct {
    char *s;
    int op;
} Token;

static int lex(const char *p, Token *t) {
    int n = 0;

    while (*p) {
        while (isspace((unsigned char)*p))
            p++;

        if (!*p || *p == '#')
            break;

        if (n >= N - 1)
            goto bad;

        int k = !strncmp(p, "->", 2) ||
                !strncmp(p, ">>", 2) ? 2 :
                strchr("<>&", *p) ? 1 : 0;

        if (k) {
            t[n++] = (Token){strndup(p, k), 1};
            p += k;
            continue;
        }

        char *w = strdup("");
        size_t len = 0;
        char q = 0;

        while (*p) {
            if (!q &&
                (isspace((unsigned char)*p) ||
                 strchr("<>&", *p) ||
                 !strncmp(p, "->", 2)))
                break;

            if (*p == '\\' && q != '\'' && p[1]) {
                p++;
                append(&w, &len, p++, 1);
                continue;
            }

            if ((*p == '\'' || *p == '"') &&
                (!q || q == *p)) {
                q = q ? 0 : *p;
                p++;
                continue;
            }

            /* Substitution $(...) et backticks */
            if (q != '\'' &&
                (*p == '`' ||
                 (*p == '$' && p[1] == '('))) {

                int tick = *p == '`';

                p += tick ? 1 : 2;

                const char *a = p;
                int depth = 1;

                while (*p) {
                    if (tick) {
                        if (*p == '`')
                            break;
                    } else {
                        if (*p == '(')
                            depth++;

                        if (*p == ')' && --depth == 0)
                            break;
                    }

                    p++;
                }

                if (!*p) {
                    free(w);
                    goto bad;
                }

                char *c = strndup(a, p - a);
                char *v = capture(c);

                append(&w, &len, v, strlen(v));

                free(c);
                free(v);

                p++;
                continue;
            }

            /* Expansion des variables */
            if (q != '\'' && *p == '$') {
                p++;

                char num[64];
                const char *v = NULL;
                char *name = NULL;

                if (*p == '?' || *p == '!') {
                    snprintf(
                        num,
                        sizeof num,
                        "%ld",
                        *p++ == '?' ?
                        (long)status : (long)last_bg
                    );

                    v = num;

                } else if (*p == '{') {
                    const char *a = ++p;

                    while (*p && *p != '}')
                        p++;

                    if (!*p) {
                        free(w);
                        goto bad;
                    }

                    name = strndup(a, p - a);
                    p++;

                } else if (isalpha((unsigned char)*p)
                           || *p == '_') {

                    const char *a = p++;

                    while (isalnum((unsigned char)*p)
                           || *p == '_')
                        p++;

                    name = strndup(a, p - a);

                } else {
                    v = "$";
                }

                if (name)
                    v = getenv(name);

                if (v)
                    append(&w, &len, v, strlen(v));

                free(name);
                continue;
            }

            append(&w, &len, p++, 1);
        }

        if (q) {
            free(w);
            goto bad;
        }

        t[n++] = (Token){w, 0};
    }

    return n;

bad:
    fprintf(stderr,
            "ocsh: syntaxe invalide ou ligne trop longue\n");

    while (n)
        free(t[--n].s);

    return -1;
}

/* Alias des commandes Linux */
static const char *aliases[][2] = {
    {"list", "ls"},
    {"show", "cat"},
    {"copy", "cp"},
    {"move", "mv"},
    {"del", "rm"},
    {"newdir", "mkdir"},
    {"newfile", "touch"},
    {NULL, NULL}
};

/* Liste des commandes internes */
static const char *builtins[] = {
    "go",
    "quit",
    "path",
    "say",
    "info",
    "past",
    "osinfo",
    "export",
    NULL
};

/* Verification des commandes internes */
static int builtin(const char *s) {
    for (int i = 0; builtins[i]; i++) {
        if (!strcmp(s, builtins[i]))
            return 1;
    }

    return 0;
}

/* Execution des commandes internes */
static int internal(char **a) {

    /* go : changer de repertoire */
    if (!strcmp(a[0], "go")) {

        const char *d = a[1] ?
                        a[1] : getenv("HOME");

        if (!d || chdir(d) < 0) {
            fail("go");
            return 1;
        }
    }

    /* quit : quitter le shell */
    else if (!strcmp(a[0], "quit")) {
        exiting = 1;

        return a[1] ? atoi(a[1]) : status;
    }

    /* path : afficher le repertoire courant */
    else if (!strcmp(a[0], "path")) {

        char *d = getcwd(NULL, 0);

        if (!d) {
            fail("getcwd");
            return 1;
        }

        puts(d);
        free(d);
    }

    /* say : afficher du texte */
    else if (!strcmp(a[0], "say")) {

        for (int i = 1; a[i]; i++)
            printf("%s%s",
                   i == 1 ? "" : " ", a[i]);

        puts("");
    }

    /* info : afficher les commandes */
    else if (!strcmp(a[0], "info")) {

        puts("go quit path say info past osinfo export");
        puts("list show copy move del newdir newfile");
        puts("-> > >> < &");
        puts("Variables et scripts multilignes");
    }

    /* past : afficher l'historique */
    else if (!strcmp(a[0], "past")) {

        HIST_ENTRY **h = history_list();

        if (h) {
            for (int i = 0; h[i]; i++)
                printf("%d %s\n", i + 1, h[i]->line);
        }
    }

    /* osinfo : afficher les informations */
    else if (!strcmp(a[0], "osinfo")) {

        puts("Systèmes d’Exploitation –- UIR/ESIN");
    }

    /* export : variables d'environnement */
    else if (!strcmp(a[0], "export")) {

        for (int i = 1; a[i]; i++) {

            char *eq = strchr(a[i], '=');

            if (!eq) {
                if (!getenv(a[i]) &&
                    setenv(a[i], "", 1) < 0)
                    return 1;

                continue;
            }

            *eq = 0;

            int r = setenv(a[i], eq + 1, 1);

            *eq = '=';

            if (r < 0) {
                fail("export");
                return 1;
            }
        }
    }

    return 0;
}

/* Structure d'une commande */
typedef struct {
    char *a[N];
    int argc;
    char *in;
    char *out;
    int append;
} Command;

/* Gestion des redirections */
static int redirect(Command *c) {

    /* Redirection de l'entree < */
    if (c->in) {

        int fd = open(c->in, O_RDONLY);

        if (fd < 0) {
            fail(c->in);
            return -1;
        }

        int r = dup2(fd, 0);

        close(fd);

        if (r < 0)
            return -1;
    }

    /* Redirection de la sortie > et >> */
    if (c->out) {

        int fd = open(
            c->out,
            O_WRONLY | O_CREAT |
            (c->append ? O_APPEND : O_TRUNC),
            0666
        );

        if (fd < 0) {
            fail(c->out);
            return -1;
        }

        int r = dup2(fd, 1);

        close(fd);

        if (r < 0)
            return -1;
    }

    return 0;
}

/* Execution des commandes et des pipes */
static int run(const char *line) {

    Token t[N];

    int nt = lex(line, t);

    if (nt <= 0)
        return nt < 0 ? 2 : 0;

    Command *c = calloc((size_t)nt, sizeof *c);

    if (!c)
        exit(1);

    int nc = 1;
    int bg = 0;
    int r = 2;

    /* Analyse des operateurs */
    for (int i = 0; i < nt; i++) {

        Command *x = &c[nc - 1];

        if (!t[i].op) {
            x->a[x->argc++] = t[i].s;
            continue;
        }

        /* Pipe */
        if (!strcmp(t[i].s, "->")) {

            if (!x->argc)
                goto syntax;

            nc++;
        }

        /* Arriere-plan */
        else if (!strcmp(t[i].s, "&")) {

            if (i != nt - 1)
                goto syntax;

            bg = 1;
        }

        /* Redirections */
        else {

            char *op = t[i].s;

            if (++i >= nt || t[i].op)
                goto syntax;

            if (!strcmp(op, "<")) {

                x->in = t[i].s;

            } else {

                x->out = t[i].s;
                x->append = !strcmp(op, ">>");
            }
        }
    }

    if (!c[nc - 1].argc)
        goto syntax;

    /* Builtin execute dans le processus parent */
    if (nc == 1 && !bg && builtin(c[0].a[0])) {

        fflush(NULL);

        int in = dup(0);
        int out = dup(1);

        r = redirect(c) < 0 ?
            1 : internal(c[0].a);

        fflush(NULL);

        dup2(in, 0);
        dup2(out, 1);

        close(in);
        close(out);

        goto done;
    }

    /* Blocage temporaire de SIGCHLD */
    sigset_t m, old;

    sigemptyset(&m);
    sigaddset(&m, SIGCHLD);

    sigprocmask(SIG_BLOCK, &m, &old);

    pid_t ids[N];

    int count = 0;
    int prev = -1;

    fflush(NULL);

    r = 0;

    /* Creation des processus enfants */
    for (int i = 0; i < nc; i++) {

        int p[2] = {-1, -1};

        if (i < nc - 1 && pipe(p) < 0) {

            fail("pipe");
            r = 1;
            break;
        }

        pid_t id = fork();

        /* Processus enfant */
        if (id == 0) {

            signal(SIGINT, bg ? SIG_IGN : SIG_DFL);
            signal(SIGCHLD, SIG_DFL);

            sigprocmask(SIG_SETMASK, &old, NULL);

            /* Connexion avec le pipe precedent */
            if (prev >= 0) {

                dup2(prev, 0);
                close(prev);
            }

            else if (bg && !c[i].in) {

                int z = open("/dev/null", O_RDONLY);

                if (z >= 0) {
                    dup2(z, 0);
                    close(z);
                }
            }

            /* Connexion avec le pipe suivant */
            if (p[1] >= 0) {

                dup2(p[1], 1);

                close(p[0]);
                close(p[1]);
            }

            /* Application des redirections */
            if (redirect(&c[i]) < 0)
                _exit(1);

            /* Execution d'une commande interne */
            if (builtin(c[i].a[0])) {

                int v = internal(c[i].a);

                fflush(NULL);
                _exit(v);
            }

            /* Remplacement des alias */
            for (int j = 0; aliases[j][0]; j++) {

                if (!strcmp(c[i].a[0],
                            aliases[j][0])) {

                    c[i].a[0] =
                        (char *)aliases[j][1];

                    break;
                }
            }

            /* Execution d'une commande externe */
            execvp(c[i].a[0], c[i].a);

            int e = errno;

            fail(c[i].a[0]);

            _exit(e == ENOENT ? 127 : 126);
        }

        /* Processus parent */
        if (prev >= 0)
            close(prev);

        if (p[1] >= 0)
            close(p[1]);

        prev = p[0];

        if (id < 0) {

            fail("fork");
            r = 1;
            break;
        }

        ids[count++] = id;
    }

    if (prev >= 0)
        close(prev);

    /* Execution en arriere-plan */
    if (bg && count) {

        last_bg = ids[count - 1];

        printf("[PID %ld]\n", (long)last_bg);
    }

    /* Attente des processus enfants */
    else {

        for (int i = 0; i < count; i++) {

            int s;
            pid_t w;

            do {
                w = waitpid(ids[i], &s, 0);
            } while (w < 0 && errno == EINTR);

            if (w > 0 && i == nc - 1)
                r = result(s);
        }
    }

    sigprocmask(SIG_SETMASK, &old, NULL);

    goto done;

syntax:

    fprintf(stderr, "ocsh: syntaxe incorrecte\n");

done:

    for (int i = 0; i < nt; i++)
        free(t[i].s);

    free(c);

    return r;
}

/* Verification du debut d'une instruction */
static int starts(const char *s, const char *k) {

    size_t n = strlen(k);

    return !strncmp(s, k, n) &&
           (!s[n] || isspace((unsigned char)s[n]));
}

/* Execution des blocs if, for et while */
static int block(char **a, int lo, int hi) {

    for (int i = lo; i < hi && !exiting; i++) {

        char *s = a[i];

        if (!*s || *s == '#')
            continue;

        int type = starts(s, "if") ? 1 :
                   starts(s, "while") ? 2 :
                   starts(s, "for") ? 3 : 0;

        if (!type) {

            status = run(s);
            continue;
        }

        int depth = 0;
        int end = -1;
        int alt = -1;

        /* Recherche de la fin du bloc */
        for (int j = i + 1; j < hi; j++) {

            if (starts(a[j], "if") ||
                starts(a[j], "while") ||
                starts(a[j], "for")) {

                depth++;
            }

            else if (!strcmp(a[j], "fi") ||
                     !strcmp(a[j], "done")) {

                if (!depth) {

                    end = j;
                    break;
                }

                depth--;
            }

            else if (!depth &&
                     !strcmp(a[j], "else")) {

                alt = j;
            }
        }

        if (end < 0 ||
            strcmp(a[end], type == 1 ? "fi" : "done")) {

            fprintf(stderr, "ocsh: bloc non ferme\n");

            return status = 2;
        }

        int body = i + 1;

        if (body < end &&
            !strcmp(a[body],
                    type == 1 ? "then" : "do"))
            body++;

        char *cond = trim(
            s + (type == 2 ? 5 : type == 1 ? 2 : 3)
        );

        /* Condition if */
        if (type == 1) {

            status = run(cond);

            if (!status)
                block(a, body, alt < 0 ? end : alt);

            else if (alt >= 0)
                block(a, alt + 1, end);
        }

        /* Boucle while */
        else if (type == 2) {

            while (!exiting &&
                   !interrupted &&
                   (status = run(cond)) == 0) {

                block(a, body, end);
            }

            interrupted = 0;
        }

        /* Boucle for */
        else {

            Token t[N];

            int n = lex(cond, t);

            if (n < 2 || strcmp(t[1].s, "in")) {

                fprintf(stderr,
                        "ocsh: for NOM in valeurs\n");

                if (n > 0) {

                    for (int j = 0; j < n; j++)
                        free(t[j].s);
                }

                return status = 2;
            }

            for (int j = 2;
                 j < n && !exiting && !interrupted;
                 j++) {

                setenv(t[0].s, t[j].s, 1);

                block(a, body, end);
            }

            for (int j = 0; j < n; j++)
                free(t[j].s);

            interrupted = 0;
        }

        i = end;
    }

    return status;
}

/* Lecture et execution d'un fichier script */
static int script(FILE *f) {

    char **a = NULL;
    char *line = NULL;

    size_t cap = 0;
    int n = 0;

    while (getline(&line, &cap, f) >= 0) {

        char **p = realloc(
            a, (n + 1) * sizeof *a
        );

        if (!p)
            exit(1);

        a = p;

        a[n++] = strdup(trim(line));
    }

    free(line);

    int r = block(a, 0, n);

    for (int i = 0; i < n; i++)
        free(a[i]);

    free(a);

    return r;
}

/* Completion automatique avec TAB */
static char *complete(const char *text, int state) {

    static int i;

    if (!state)
        i = 0;

    while (i < 8 && builtins[i]) {

        const char *s = builtins[i++];

        if (!strncmp(s, text, strlen(text)))
            return strdup(s);
    }

    while (i < 15 && aliases[i - 8][0]) {

        const char *s = aliases[i++ - 8][0];

        if (!strncmp(s, text, strlen(text)))
            return strdup(s);
    }

    return NULL;
}

static char **completion(
    const char *text,
    int start,
    int end
) {
    (void)end;

    return start == 0 ?
           rl_completion_matches(text, complete) :
           NULL;
}

/* Fonction principale */
int main(int argc, char **argv) {

    /* Configuration des signaux */
    struct sigaction sa = {0};

    sigemptyset(&sa.sa_mask);

    sa.sa_handler = reap;
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;

    sigaction(SIGCHLD, &sa, NULL);

    sa.sa_handler = sigint;
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, NULL);

    /* Initialisation de l'historique */
    using_history();

    rl_attempted_completion_function = completion;

    const char *home = getenv("HOME");

    char *hist = NULL;

    /* Chargement du fichier .ocshrc */
    if (home) {

        size_t n = strlen(home) + 32;

        char *rc = malloc(n);

        hist = malloc(n);

        snprintf(rc, n, "%s/.ocshrc", home);

        snprintf(hist, n, "%s/.ocsh_history", home);

        read_history(hist);

        FILE *f = fopen(rc, "r");

        if (f) {

            script(f);
            fclose(f);
        }

        free(rc);
    }

    if (!exiting) {

        /* Verification des arguments */
        if (argc > 2) {

            fprintf(stderr,
                    "usage: ocsh [script.ocsh]\n");

            status = 2;
        }

        /* Mode script */
        else if (argc == 2) {

            FILE *f = fopen(argv[1], "r");

            if (!f) {

                fail(argv[1]);
                status = 1;
            }

            else {

                script(f);
                fclose(f);
            }
        }

        else if (!isatty(0)) {

            script(stdin);
        }

        /* Mode interactif : boucle REPL */
        else {

            char *line;

            while (!exiting &&
                   (line = readline("ocsh> "))) {

                interrupted = 0;

                if (*trim(line)) {

                    add_history(line);

                    status = run(line);
                }

                free(line);
            }
        }
    }

    /* Sauvegarde de l'historique */
    if (hist) {

        write_history(hist);
        free(hist);
    }

    return status;
}
