ocsh — Mini-shell en C
Projet semestriel de Systèmes d’Exploitation — UIR / ESIN
Installation sous Ubuntu
```bash
sudo apt update
sudo apt install build-essential libreadline-dev
cd code
make
./ocsh
```
Sur macOS, installer GNU Readline avec Homebrew et compiler avec `make CFLAGS="-std=c11 -Wall -Wextra -O2 -I$(brew --prefix readline)/include" LDLIBS="-L$(brew --prefix readline)/lib -lreadline"`.
Commandes
Bash	ocsh	Fonction
cd             	go              	Changer de répertoire
exit	         quit	                      Quitter
pwd	           path	                Répertoire courant
echo	          say              	     Afficher
help	          info                     Aide
history	         past	                 Historique
ls	            list                   	Lister
cat	            show                    	Lire
cp	            copy                    	Copier
mv	            move                   	Déplacer
rm	            del                   	Supprimer
mkdir	         newdir              	Créer un dossier
touch        	newfile	              Créer un fichier
pipe	          ->               	Relier deux commandes

`osinfo` affiche le nom du module. Les commandes externes ordinaires sont également disponibles via PATH.
#Démonstration interactive
```
list
go ..
path
say hello > f.txt
show f.txt
show f.txt -> wc -l
sleep 10 &
ps
osinfo
export NOM=UIR
say ${NOM}
say $(path)
say `path`
false
say $?
say $!
past
quit
```
Appuyer sur Tab pour compléter une commande interne ou un alias, et sur les flèches pour parcourir l'historique. Tester Ctrl+C pendant `sleep 20`.
#Mode script
Depuis `code/` : `./ocsh demo.ocsh` (crée ou écrase f.txt dans le répertoire courant). Les structures if/then/else/fi et for/while/do/done utilisent une instruction par ligne. Le fichier `~/.ocshrc` est exécuté au démarrage et `~/.ocsh_history` conserve l'historique interactif. Exemple de configuration : `export ECOLE=UIR`.
#Architecture
`main` : initialisation, signaux, historique, boucle REPL.
`lex` : découpage, guillemets, expansion et substitution (`capture`).
`internal` : commandes intégrées, notamment `go` dans le processus parent.
`run` : analyse des opérateurs, fork, execvp, waitpid, pipes et arrière-plan.
`redirect` : open, dup2, close.
`block` / `script` : lecture et interprétation des structures de contrôle.
#Limites
Mini-shell pédagogique, pas un remplacement complet de Bash : pas de job control optionnel, de globbing, de découpage des valeurs expansées, de redirection stderr, de syntaxe composée sur une ligne ni de grammaire complète des substitutions imbriquées. Les variables sont des variables d'environnement. Les processus en arrière-plan ne disposent pas d'un groupe de processus dédié. Readline est une dépendance externe pour l'édition et la complétion.
#Vérification
Le script demo.ocsh a été exécuté sous Linux : redirections, pipe, variables, substitutions, statut, PID et structures if/for/while ont produit les résultats attendus. L'environnement de test ne contenait pas les en-têtes de développement Readline ; la compilation de vérification a utilisé des déclarations compatibles temporaires et la bibliothèque installée. Vérifier le Makefile normal sur Ubuntu et tester les signaux, l'historique et Tab en terminal avant dépôt.
#Dépôt
Compléter les noms du groupe et enregistrer demo.mp4 avec caméra ouverte. Déposer le code, le README, le rapport et la vidéo sur un dépôt GitHub public. Ne pas publier de données privées dans l'historique.
