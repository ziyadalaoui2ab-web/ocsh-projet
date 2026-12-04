
# ocsh — Mini-shell en C

## Université Internationale de Rabat (UIR)
### ESIN — Systèmes d'Exploitation
### Projet 3 — Groupe GTA IV

## Membres du groupe

- Aymen Eloualadi
- Hamza Elomrany
- Ziyad Alaoui
- Hafsa Ez-Zaky

## 1. Description du projet

Notre projet consiste à développer un mini-shell nommé
ocsh, écrit en langage C et inspiré du fonctionnement
du shell Bash sous Linux.

Ce programme permet à l'utilisateur de saisir,
d'interpréter et d'exécuter des commandes en utilisant
les mécanismes du système d'exploitation.

L'objectif est de mettre en pratique les concepts
étudiés dans le module Systèmes d'Exploitation,
notamment la gestion des processus, les appels système,
les pipes, les redirections et les signaux.

## 2. Objectifs

- Comprendre le fonctionnement d'un shell Linux.
- Créer et gérer des processus.
- Utiliser les appels système du noyau.
- Assurer la communication entre les processus.
- Gérer les entrées et les sorties.
- Développer un interpréteur de commandes personnalisé.

## 3. Fonctionnalités

- Boucle interactive REPL.
- Commandes internes personnalisées.
- Exécution des commandes Linux.
- Gestion des processus avec fork(), execvp() et waitpid().
- Redirections avec >, >> et <.
- Communication entre processus avec les pipes (->).
- Exécution en arrière-plan avec &.
- Gestion des signaux SIGINT et SIGCHLD.
- Variables d'environnement et commande export.
- Expansion des variables $VAR, ${VAR}, $? et $!.
- Substitution de commandes.
- Historique des commandes.
- Complétion automatique avec TAB.
- Fichier de configuration .ocshrc.
- Mode script avec if, for et while.

## 4. Technologies utilisées

- Langage C
- Linux / Ubuntu
- GCC
- GNU Make
- GNU Readline
- Git et GitHub

## 5. Commandes personnalisées

| Commande Bash | Commande ocsh | Description |
|---|---|---|
| cd | go | Changer de répertoire |
| exit | quit | Quitter le shell |
| pwd | path | Afficher le chemin actuel |
| echo | say | Afficher du texte |
| help | info | Afficher les commandes |
| history | past | Afficher l'historique |
| ls | list | Lister les fichiers |
| cat | show | Afficher un fichier |
| cp | copy | Copier un fichier |
| mv | move | Déplacer un fichier |
| rm | del | Supprimer un fichier |
| mkdir | newdir | Créer un dossier |
| touch | newfile | Créer un fichier |
| pipe | -> | Relier deux commandes |

La commande interne `osinfo` affiche :

Systèmes d’Exploitation –- UIR/ESIN

## 6. Installation et compilation

Installer les dépendances nécessaires :

```bash
sudo apt update
sudo apt install build-essential libreadline-dev git -y
```

Cloner le dépôt GitHub :

```bash
git clone https://github.com/ziyadalaoui2ab-web/ocsh-projet.git
```

Accéder au dossier du code :

```bash
cd ocsh-projet/code
```

Compiler avec le Makefile :

```bash
make
```

Ou compiler directement avec GCC :

```bash
gcc -Wall -Wextra ocsh.c -o ocsh -lreadline
```

Lancer le mini-shell :

```bash
./ocsh
```

Le terminal affiche alors :

```text
ocsh>
```

## 7. Exemples d'utilisation

### Commandes simples

```bash
list
path
go ..
info
osinfo
```

### Redirections

```bash
say hello > f.txt
say world >> f.txt
show f.txt
wc -l < f.txt
```

### Pipes

```bash
show f.txt -> wc -l
```

### Exécution en arrière-plan

```bash
sleep 10 &
ps
```

### Variables d'environnement

```bash
export NOM=UIR
say $NOM
say ${NOM}
say $?
say $!
```

### Substitution de commandes

```bash
say $(path)
```

### Historique

```bash
past
```

### Quitter le programme

```bash
quit
```

## 8. Mode script

Le mini-shell permet également d'exécuter des fichiers
contenant plusieurs instructions.

Exemple de boucle :

```bash
for I in 1 2 3
do
    say $I
done
```

Exemple de condition :

```bash
if test -f f.txt
then
    say Le fichier existe
else
    say Le fichier est absent
fi
```

Pour exécuter un script :

```bash
./ocsh script.ocsh
```

## 9. Architecture du programme

| Fonction | Rôle |
|---|---|
| main() | Initialisation et boucle principale |
| lex() | Analyse des commandes |
| run() | Exécution des commandes et des processus |
| internal() | Gestion des commandes internes |
| redirect() | Gestion des redirections |
| capture() | Substitution de commandes |
| script() | Lecture des fichiers scripts |
| block() | Gestion des conditions et des boucles |
| reap() | Récupération des processus terminés |
| sigint() | Gestion du signal SIGINT |
| complete() | Complétion automatique |

## 10. Concepts théoriques

### Programme et processus

Un programme est un ensemble d'instructions.
Un processus est un programme en cours d'exécution.

### fork()

Permet de créer un processus enfant à partir
d'un processus parent.

### execvp()

Remplace le programme du processus courant par
un nouveau programme.

### waitpid()

Permet au processus parent d'attendre un enfant
et de récupérer son état de terminaison.

### Pipes

Les pipes permettent la communication entre deux
processus sans utiliser de fichier intermédiaire.

### dup2()

Permet de modifier les descripteurs de fichiers
afin de réaliser les redirections et les pipes.

### Signaux

SIGINT permet notamment d'interrompre une commande.
SIGCHLD informe le processus parent d'un changement
d'état d'un processus enfant.

### Processus zombie

Un processus terminé dont le parent n'a pas encore
récupéré le statut de terminaison.

### Processus orphelin

Un processus dont le processus parent s'est terminé.

### Commandes internes

Certaines commandes, comme go, doivent être exécutées
directement dans le processus du shell afin de modifier
son environnement.

## 11. Structure du projet

```text
ocsh-projet/
├── code/
│   ├── ocsh.c
│   └── Makefile
├── README.md
├── report.pdf
└── demo.mp4
```

## 12. Limites du projet

ocsh est un mini-shell pédagogique et ne constitue pas
un remplacement complet de Bash.

La syntaxe des scripts est simplifiée.
Le job control avancé (jobs, fg et bg), les expressions
complexes et certaines fonctionnalités avancées de Bash
ne sont pas implémentés.

## 13. Conclusion

Ce projet nous a permis d'approfondir les concepts
fondamentaux des systèmes d'exploitation et de comprendre
le fonctionnement interne d'un interpréteur de commandes.

Il nous a également permis de développer nos compétences
en programmation C, en gestion des processus, en utilisation
des appels système Linux et en travail collaboratif.

---

Projet semestriel — Groupe GTA IV

Université Internationale de Rabat — ESIN

Année universitaire 2026/2027
