# Projet UDP - Système de Communication et Shell Interactif

NOM: DELMAR
PRENOM: Alice

## Vue d'ensemble

Ce projet implémente un système de communication UDP en C avec un shell interactif (BICEPS) intégrant une messagerie BEUIP. Il comprend des composants serveur/client UDP simples pour les tests et démonstrations.

## Structure des fichiers

### Fichiers source principaux

- **`biceps.c`** : Shell interactif principal avec historique des commandes, support des pipes/redirections, et intégration du serveur BEUIP en arrière-plan.
- **`gescom.c`** / **`gescom.h`** : Bibliothèque de gestion des commandes (parsing, exécution interne/externe, pipes, redirections).
- **`creme.c`** / **`creme.h`** : Implémentation du système de messagerie BEUIP (serveur UDP sur port 9998 avec gestion des utilisateurs et messages).
- **`colors.h`** : Utilitaires pour le formatage coloré du terminal.

### Programmes autonomes (pour tests)

- **`servudp.c`** : Serveur UDP simple (port 9999) pour démonstration basique.
- **`cliudp.c`** : Client UDP simple pour envoi de messages de test.
- **`servbeuip.c`** : Serveur BEUIP autonome (port 9998), version indépendante du serveur intégré dans BICEPS.

### Compilation et exécution

- **`Makefile`** : Compile tous les programmes (`make` pour BICEPS, `make servudp`, `make cliudp`, etc.).

### Exécutables générés

- **`biceps`** : Shell principal avec messagerie intégrée.
- **`servudp`** : Serveur UDP de démonstration.
- **`clibeuip`** : Client UDP (compilé depuis cliudp.c).
- **`servbeuip`** : Serveur BEUIP autonome.

## Comment ça fonctionne ensemble

1. **BICEPS** est le point d'entrée principal : lance un shell interactif et peut démarrer le serveur BEUIP en arrière-plan.
2. **Gescom** gère l'analyse et l'exécution des commandes saisies dans BICEPS (internes comme `cd`, externes comme `ls`, avec support pipes/redirections).
3. **Creme** implémente la messagerie BEUIP : serveur UDP qui gère les connexions utilisateurs et relaie les messages privés/broadcast.
4. Les programmes autonomes (`servudp`, `cliudp`, `servbeuip`) permettent de tester les communications UDP indépendamment de BICEPS.

## Utilisation rapide

```bash
# Compiler tout
make

# Lancer le shell BICEPS
./biceps
```

### Commandes internes disponibles

- **`exit`** - Quitte le programme (arrête aussi le serveur BEUIP s'il tourne)
- **`version`** - Affiche la version du programme et la date de compilation
- **`cd <chemin>`** - Change de répertoire de travail (sans argument : va au HOME)
- **`pwd`** - Affiche le répertoire courant
- **`beuip start <pseudo>`** - Lance le serveur de messagerie en arrière-plan
- **`beuip stop`** - Arrête le serveur de messagerie
- **`beuip list`** - Affiche la liste des utilisateurs connectés
- **`beuip message <pseudo> <message>`** - Envoie un message privé
- **`beuip message all <message>`** - Envoie un message à tous les utilisateurs

### Commandes externes

Vous pouvez également utiliser **toutes les commandes système** disponibles sur votre machine (ls, echo, grep, etc.), avec support complet des **pipes** (`|`) et **redirections** (`<`, `>`, `>>`).

Exemples :
```bash
[biceps] > ls -la | grep ".c"
[biceps] > echo "test" > fichier.txt
[biceps] > cat fichier.txt < other.txt
```

## Ports utilisés

- **9998** : Serveur BEUIP (messagerie)
- **9999** : Serveur UDP simple (démonstration)

