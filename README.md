# TP2 OS - Compte-rendu

## Vue d'ensemble

Ce projet est une implémentation complète d'un système de communication UDP en C avec deux composants principaux :
1. **BICEPS** - Un shell interactif avec serveur de messagerie BEUIP intégré
2. **BEUIP** - Serveur et client UDP de messagerie

---

## Structure du Code

### **Fichiers en-têtes (`.h`)**

#### `colors.h`
**Responsabilité** : Utilitaires de formatage du terminal  
**Contenu** :
- Macros ANSI pour les couleurs du texte (noir, rouge, vert, jaune, bleu, violet, cyan, blanc)
- Macros ANSI pour les couleurs d'arrière-plan
- Macro `RESET` pour réinitialiser les styles
- Fonction `colors()` pour appliquer les codes ANSI
- Styles : `BOLD`, `RESET`

**Raison de l'isolation** : Cet en-tête est une simple bibliothèque utilitaire réutilisable dans différents fichiers sans dépendre de la logique métier. Elle permet une meilleure présentation des messages dans le terminal.

---

#### `gescom.h` (Gestion des Commandes)
**Responsabilité** : Interface de gestion des commandes internes et externes  
**Contient** :
- `analyseCom()` - Parse une ligne de commande et extrait les mots
- `libereMots()` - Libère la mémoire des mots parsés
- `ajouteCom()` - Enregistre une commande interne avec sa fonction associée
- `majComInt()` - Met à jour la liste des commandes internes
- `listeComInt()` - Affiche la liste des commandes disponibles
- `execComInt()` - Exécute une commande interne
- `execComExt()` - Exécute une commande externe
- `detectPipe()` - Détecte les pipes (`|`) dans une ligne
- `execPipe()` - Exécute les pipes
- `gererRedirections()` - Gère les redirections (`<`, `>`, `>>`)
- Variables globales : `Mots` (tableau des mots) et `NMots` (nombre de mots)

**Raison de l'isolation** : La gestion des commandes est une fonctionnalité transversale complexe nécessaire pour BICEPS. La séparer permet une maintenance et une évolution indépendante du shell.

---

#### `creme.h` (Communication BEUIP)
**Responsabilité** : Interface client/serveur pour la messagerie BEUIP  
**Contient** (partie serveur) :
- `beuip_serveur()` - Lance le serveur BEUIP en mode bloquant (à exécuter dans un processus fils)

**Contient** (partie client) :
- `beuip_demander_liste()` - Code '3' : Demande la liste des utilisateurs connectés
- `beuip_envoyer_prive()` - Code '4' : Envoie un message privé à un utilisateur
- `beuip_envoyer_tous()` - Code '5' : Envoie un message à tous les utilisateurs

**Raison de l'isolation** : Cette fonctionnalité de messagerie UDP est une caractéristique "bonus" ou d'extension de BICEPS. La séparer dans une bibliothèque permet d'intégrer les fonctions BEUIP dans BICEPS via des commandes internes, et également les réutiliser dans `servbeuip.c` indépendamment.

---

### **Fichiers source (`.c`)**

#### `biceps.c` - Le Shell Principal
**Responsabilité** : Point d'entrée principal - implémente un shell Unix-like interactif  
**Fonctionnalités** :
- Boucle REPL (Read-Eval-Print Loop) avec historique sauvegardé
- Commandes internes implémentées directement dans ce fichier :
  - `exit` - Quitte le programme (arrête aussi le serveur BEUIP s'il tourne)
  - `version` - Affiche la version du programme
  - `cd` - Change de répertoire
  - `pwd` - Affiche le répertoire courant
  - `ls` - Liste le contenu
  - Autres commandes internes BEUIP
- Lancement du serveur BEUIP en arrière-plan via `fork()`
- Gestion du signal SIGTERM pour l'arrêt propre du serveur
- Utilisation de la biblothèque `readline` pour l'historique des commandes

**Pourquoi le code métier est ici** : BICEPS est l'application principale qui intègre les autres fonctionnalités. Les commandes internes sont spécifiques au shell et doivent être enregistrées lors de l'initialisation de BICEPS. La gestion du serveur (pid, signaux) est aussi spécifique à ce processus.

---

#### `gescom.c` - Gestion des Commandes
**Responsabilité** : Implémentation complète du parsing et de l'exécution des commandes  
**Fonctionnalités** :
- Parsing avancé avec `strsep()` pour décomposer les lignes
- Tableau dynamique de structures `CommandeInterne` pour enregistrer les commandes internes
- Exécution des commandes internes via un pointeur de fonction
- Support des commandes externes via `fork()` et `execvp()`
- Gestion des pipes : détecte et exécute les pipes avec les descripteurs de fichiers
- Gestion des redirections d'entrée/sortie : `<`, `>`, `>>`
- Gestion des signaux pour les processus fils

**Pourquoi séparé dans son propre fichier** : C'est une "boîte noire" réutilisable qui peut être intégrée dans n'importe quel shell. Elle encapsule toute la complexité du parsing et de l'exécution.

---

#### `creme.c` - Communication BEUIP
**Responsabilité** : Implémentation complète du système de messagerie UDP BEUIP  
**Structure de données** :
- `struct User` : Stocke IP + pseudo de chaque utilisateur connecté
- Table d'utilisateurs avec limite `MAX_UTILISATEURS` (255)

**Fonctionnalités serveur** :
- Crée une socket UDP sur le port 9998 (localhost 127.0.0.1)
- Boucle d'écoute des messages entrants
- Identification des clients via IP + pseudo
- Gestion des différents codes de commande :
  - Code '3' : Envoie la liste des utilisateurs connectés
  - Code '4' : Relaie un message privé (type "MESSAGE_PRIVE")
  - Code '5' : Relaie un message broadcast (type "MESSAGE_TOUS")

**Fonctionnalités client** :
- Se connecte au serveur BEUIP local via UDP
- `beuip_demander_liste()` : Récupère la liste des utilisateurs
- `beuip_envoyer_prive()` et `beuip_envoyer_tous()` : Envoient des messages

**Pourquoi séparé dans son propre fichier** : La communication réseau est une responsabilité métier distincte qui peut être réutilisée dans d'autres contextes. Elle ne dépend pas directement de la logique du shell BICEPS.

---

#### `servudp.c` - Serveur UDP Simple
**Responsabilité** : Serveur UDP minimal et autonome (exemple/démonstration)  
**Fonctionnalités** :
- Écoute sur le port 9999
- Reçoit des messages UDP et affiche l'IP du client
- Code minimal pour comprendre les bases UDP

**Pourquoi un fichier séparé** : C'est un exemple didactique indépendant, non intégré à BICEPS. Il permet de tester les communications UDP de manière isolée.

---

#### `clbeuip.c` - Client UDP Simple
**Responsabilité** : Client UDP minimal et autonome (exemple/démonstration)  
**Fonctionnalités** :
- Établit une connexion UDP vers un serveur
- Paramètres : nom du serveur, port, message
- Code minimal pour comprendre les bases UDP client

**Pourquoi un fichier séparé** : Comme `servudp.c`, c'est un exemple autonome pour les tests et l'apprentissage.

---

#### `servbeuip.c` - Serveur BEUIP Autonome
**Responsabilité** : Serveur BEUIP pouvant tourner indépendamment  
**Fonctionnalités** :
- Même implémentation que celle intégrée dans `creme.c`
- Lance un serveur UDP BEUIP sur le port 9998
- Gère les utilisateurs et les messages de/vers les clients

**Pourquoi un fichier séparé** : Permet de lancer le serveur indépendamment de BICEPS. Utile pour les tests ou pour avoir un serveur BEUIP persistent sur une machine.

---

### **Fichier de compilation**

#### `Makefile`
Compile les cibles suivantes :

| Cible | Dépendances | Commande |
|-------|-------------|----------|
| `biceps` (défaut) | `biceps.o` `creme.o` `gescom.o` | Relie les 3 fichiers objet, ajoute `-lreadline` |
| `servudp` | `servudp.c` | Serveur UDP simple |
| `cliudp` | `cliudp.c` | Client UDP simple |
| `trace` | (ajoute flag `-DTRACE`) | Recompile BICEPS avec mode debug |
| `clean` | - | Supprime les fichiers objets et exécutables |

**Note** : `-lreadline` est essentiel pour BICEPS car il permet l'historique et l'édition de ligne interactive.

---

## Lancement du Code

### **Prérequis**
```bash
# Sur Ubuntu/Debian
sudo apt-get install build-essential libreadline-dev

# Sur Fedora/RHEL
sudo dnf install gcc libreadline-devel

# Sur macOS
brew install readline
```

### **Compilation**

```bash
# Compiler BICEPS (cible par défaut)
make

# Compiler le serveur UDP simple
make servudp

# Compiler le client UDP simple
make cliudp

# Compiler avec mode trace (debug)
make trace

# Nettoyer les fichiers générés
make clean
```

### **Lancement des Programmes**

#### 1 **BICEPS** - Shell interactif avec messagerie BEUIP

```bash
./biceps
```

**Actions disponibles** :
- Commandes internes : `exit`, `version`, `cd`, `pwd`, `ls`, etc.
- Commandes BEUIP depuis le prompt BICEPS:
  - `serveur_beuip <pseudo>` - Lance le serveur de messagerie en arrière-plan
  - `lister_utilis` - Affiche les utilisateurs connectés au serveur BEUIP
  - `envoyer_prive <pseudo> <message>` - Envoie un message privé
  - `envoyer_tous <message>` - Envoie un message à tous
- Commandes externes : toute commande système (bash, echo, grep, etc.)
- Support des pipes : `ls -la | grep "biceps"`
- Support des redirections : `echo "hello" > fichier.txt`
- L'historique est sauvegardé dans `.historique_biceps`

**Sortie propre** :
```bash
exit
# Arrête le serveur BEUIP s'il tourne, puis quitte BICEPS
```

---

#### 2 **Serveur UDP Simple**

```bash
./servudp
```

N'affiche rien jusqu'à la réception de messages. À utiliser avec `cliudp`.

---

#### 3 **Client UDP Simple**

```bash
./cliudp <serveur> <port> <message>
```

**Exemple** :
```bash
./cliudp localhost 9999 "Hello UDP Server"
```

---

#### 4 **Serveur BEUIP Autonome** (optionnel)

```bash
./servbeuip
```

Lance le serveur BEUIP sur le port 9998, attendant les connexions des clients.

---

## Architecture Globale

```
┌─────────────────────────────────────────────────────┐
│               BICEPS (Shell Principal)              │
│  - Boucle REPL interactive avec readline            │
│  - Historique des commandes                         │
│  - Lance le serveur BEUIP en fork()                 │
└──────────┬──────────────────┬──────────────────────┘
           │                  │
           ▼                  ▼
    ┌─────────────┐     ┌──────────────┐
    │ gescom.c    │     │  creme.c     │
    │ (Parsing &  │     │  (Messaging  │
    │  Exécution) │     │   BEUIP)     │
    └─────────────┘     └──────────────┘
           │                  │
           ▼                  ▼
    ┌─────────────┐     ┌──────────────┐
    │ pipes       │     │ UDP sockets  │
    │ redirection │     │ on port 9998 │
    │ fork/execvp │     │              │
    └─────────────┘     └──────────────┘

┌─────────────────────────────────────────────────────┐
│        Programmes Autonomes (pour tests)           │
├─────────────────┬────────────────┬─────────────────┤
│  servudp (9999) │ cliudp (client)│ servbeuip(9998) │
└─────────────────┴────────────────┴─────────────────┘
```

---

## Exemple de Workflows

### **Workflow 1 : Utiliser BICEPS comme shell simple**

```bash
$ ./biceps
[biceps] > pwd
/home/user/UDP

[biceps] > ls -la | grep ".c"
biceps.c
cliudp.c
creme.c
...

[biceps] > cd ..
[biceps] > ls

[biceps] > exit
[biceps] Sortie ok du programme. Bye bye !
```

### **Workflow 2 : Utiliser la messagerie BEUIP**

Terminal 1 (Serveur) :
```bash
$ ./biceps
[biceps] > serveur_beuip Alice
[biceps] Serveur BEUIP lancé en arrière-plan...

[biceps] > lister_utilis
Utilisateurs connectés:
- Alice
- Bob
- Charlie
```

Terminal 2 (Client) :
```bash
$ ./biceps
[biceps] > envoyer_prive Alice "Salut Alice!"
[biceps] Message envoyé

[biceps] > envoyer_tous "Bonjour à tous!"
[biceps] Message envoyé
```

---

## Points Clés de l'Architecture

| Aspect | Raison |
|--------|--------|
| **Séparation gescom/biceps** | Le parsing des commandes est complexe et peut être réutilisé. BICEPS = l'application, gescom = la vraie logique. |
| **Séparation creme/biceps** | La messagerie UDP est orthogonale au shell. Elle peut tourner indépendamment et être testée isolément. |
| **colors.h seul** | C'est un utilitaire pur sans dépendances. Facile à réutiliser dans d'autres projets. |
| **servudp/cliudp/servbeuip** | Fichiers autonomes pour tests et démonstrations. Pas de dépendances croisées. |
| **readline dans Makefile** | Essentiel pour l'historique et l'édition interactive d'une ligne. Sans cela, impossible d'avoir une UX correcte. |

---

## Notes Importantes

-  **threads** : Le serveur BEUIP doit tourner en arrière-plan (via `fork()` dans BICEPS)
-  **localhost** : Les sockets BEUIP écoutent sur `127.0.0.1` (pas accessible depuis le réseau externe)
-  **port 9998** : BEUIP utilise ce port ; port 9999 est pour l'exemple UDP simple
-  **strdup()** : Utilisé pour copier dynamiquement les strings parsées
-  **execvp()** : Cherche le programme dans le `$PATH` (plus flexible qu'`execv()`)

---

## Conclusion

Ce projet démontre une architecture modulaire bien pensée :
- **Séparation des responsabilités** : Chaque module fait une seule chose bien
- **Réutilisabilité** : `gescom` et `creme` peuvent être intégrés dans d'autres projets
- **Testabilité** : Les composants simples (`servudp`, `cliudp`) permettent des tests isolés (notament dans la première partie du TP)
- **Maintenabilité** : Les modifications dans un module n'affectent pas les autres

