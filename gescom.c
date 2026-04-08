#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include "gescom.h"
#include <fcntl.h>

//Structure associant un nom et une fonction pour les commandes internes
typedef struct {
    char *nom; // Pointeur vers le nom de la commande interne
    int (*fonction)(int, char **); // Pointeur vers la fonction qui exécute la commande
} CommandeInterne;

//Tableau de CommandeInterne (structure)
CommandeInterne tabCommandesInternes[NBMAXC];
int nbCommandesInternes = 0; // Compteur du nombre de commandes internes enregistrées dans le tableau

// Variables globales 
// static char **Mots : le tableau des mots de la commande 
char **Mots; 
// static int NMots : nombre de mots de la commande 
int NMots;

// analyseCom : analyse la commande saisie et retourne le nombre de mots qu’elle contient
int analyseCom(char *ligne) {
    char *mot_extrait;
    int i = 0;

    // On alloue un tableau de pointeurs pour stocker les mots 
    Mots = (char **)malloc(64 * sizeof(char *)); 
    
    if (Mots == NULL) {
        perror("Erreur de malloc Mots");
        exit(EXIT_FAILURE);
    }

    // strsep() découpe la ligne selon les séparateurs : espace, tabulation et saut de ligne
    while ((mot_extrait = strsep(&ligne, " \t\n")) != NULL) {
        // Si le mot n'est pas vide 
        if (*mot_extrait != '\0') {
            // On utilise strdup maintenant, qui fait une copie dynamique de la chaîne de caractères
            Mots[i] = strdup(mot_extrait);
            i++;
        }
    }

    // On termine le tableau par NULL pour execvp  
    Mots[i] = NULL;
    NMots = i; 
    
    return i;
}

// libereMots : libère les mémoires dynamiques lorsqu'elles ne sont plus utiles 
void libereMots() {
    for (int i = 0; i < NMots; i++) {
        free(Mots[i]); //Libère les mots copiés 
    }
    free(Mots); // Libère le tableau de pointeurs
}

//ajouteCom : ajoute une commande interne dans le tableau et arrete le programme si le tableau est plein
void ajouteCom(char *nom, int (*fonction)(int, char **)) {
    if (nbCommandesInternes >= NBMAXC) {
        fprintf(stderr, "Erreur !!! : nombre maximum de commandes internes atteint, NBMAXC à été dépacé.\n");
        exit(EXIT_FAILURE);
    } else {
    tabCommandesInternes[nbCommandesInternes].nom = nom ; // Copie du nom de la commande pour éviter les problèmes de mémoire
    tabCommandesInternes[nbCommandesInternes].fonction = fonction; // Assignation de la fonction associée à la commande
    nbCommandesInternes++;
    }
}  

void listeComInt(void)
{
    printf("Liste des commandes internes:\n");
    for (int i = 0; i < nbCommandesInternes; i++) {
        printf(" - %s\n", tabCommandesInternes[i].nom);
    }
}

//execComInt : Permet d'executer la commande interne si elle existe, retourne 1 si la commande a été trouvée et exécutée, sinon retourne 0  
int execComInt(int N, char **P)
{
    for (int i = 0; i < nbCommandesInternes; i++) {
        if (strcmp(P[0], tabCommandesInternes[i].nom) == 0) { // Comparaison 
            tabCommandesInternes[i].fonction(N, P); // Exécution de la fonction 
            return 1; 
        }
    }
    return 0; 
}




void execPipe (char *bloc) {
    int fd[2]; // fd[0] pour la lecture, fd[1] pour l'écriture
    int fd_entree = 0; // Initialement, l'entrée est l'entrée standard (0)
    char *commande[64]; // Tableau pour stocker les commandes séparées par '|'
    int nombrecommandes = 0; // Compteur de commandes
    char *p_commande; // Pointeur pour parcourir le bloc de commande

    while ((p_commande = strsep(&bloc, "|")) != NULL) {
        if(*p_commande != '\0' ){
        commande[nombrecommandes] = p_commande; // Stocke la commande dans le tableau
        nombrecommandes++;
        }
    }

    for (int i = 0; i < nombrecommandes; i++) {
        if (i<nombrecommandes - 1) {
            if (pipe(fd) == -1) { // Création du pipe
                perror("biceps: erreur de pipe");
                exit(EXIT_FAILURE);
            }
        }
    
        pid_t pid = fork();
        if (pid == 0) {
            // Rediriger l'entrée depuis le pipe précédent (sauf pour la 1ère commande)
            if (fd_entree != 0) {
                dup2(fd_entree, STDIN_FILENO);
                close(fd_entree);
            }

            // Rediriger la sortie vers le pipe actuel (sauf pour la dernière commande)
            if (i < nombrecommandes - 1) {
                close(fd[0]); // Fermer la lecture du pipe actuel dans le fils
                dup2(fd[1], STDOUT_FILENO);
                close(fd[1]);
            }

            // Analyse et exécution
            if (analyseCom(commande[i]) > 0) {
                if (!execComInt(NMots, Mots)) {
                    execvp(Mots[0], Mots);
                    perror("biceps: execvp");
                }
            }
            exit(EXIT_FAILURE);
        } 
        
        // Fermer le descripteur d'entrée précédent devenu inutile
        if (fd_entree != 0) close(fd_entree);

        // Si ce n'est pas la dernière commande, on prépare l'entrée de la suivante
        if (i < nombrecommandes - 1) {
            close(fd[1]);      // Fermer l'écriture du pipe actuel
            fd_entree = fd[0]; // La sortie de ce pipe devient l'entrée du prochain
        }
    }

    // Le père attend la fin de TOUS les fils créés dans la boucle
    for (int i = 0; i < nombrecommandes; i++) {
        wait(NULL);
    }
}


// Fonction pour gérer les redirections <, >, >>
//On parcourt le tableau de mots pour détecter les opérateurs de redirection et on utilise open() pour ouvrir les fichiers correspondants, puis dup2() pour rediriger l'entrée/sortie standard vers ces fichiers
void gererRedirections(char **Mots) {
    int i = 0;
    int fd;

    while (Mots[i] != NULL) {
        // Redirection de la sortie (écrasement) : >
        // strcmp() permet de comparer les chaînes de caractères
        if (strcmp(Mots[i], ">") == 0) {
            // O_WRONLY (écriture seule), O_CREAT (crée si n'existe pas), O_TRUNC (écrase le contenu)
            // 0644 donne les droits de lecture/écriture au propriétaire (rw-r--r--)
            fd = open(Mots[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) {
                perror("biceps: erreur redirection >");
                exit(EXIT_FAILURE);
            }
            dup2(fd, STDOUT_FILENO); // On remplace l'écran par le fichier
            close(fd);

            // On coupe le tableau Mots ici pour cacher le ">" et "fichier" à execvp
            Mots[i] = NULL; 
            break; 
        }
        // Redirection de la sortie (ajout) : >>
        else if (strcmp(Mots[i], ">>") == 0) {
            // O_APPEND (ajoute à la fin au lieu d'écraser)
            fd = open(Mots[i+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) {
                perror("biceps: erreur redirection >>");
                exit(EXIT_FAILURE);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);

            Mots[i] = NULL;
            break;
        }
        // Redirection de l'entrée : <
        else if (strcmp(Mots[i], "<") == 0) {
            // O_RDONLY (lecture seule)
            fd = open(Mots[i+1], O_RDONLY);
            if (fd < 0) {
                perror("biceps: erreur redirection <");
                exit(EXIT_FAILURE); // Si le fichier n'existe pas, on arrête le fils
            }
            dup2(fd, STDIN_FILENO); // On remplace le clavier par le fichier
            close(fd);

            Mots[i] = NULL;
            break;
        }
        i++;
    }
}

// execComExt : gère l'exécution des commandes externes via fork, execvp et waitpid
//fork() permet de créer un processus fils qui est une copie du processus père
//execvp() permet de remplacer l'image du processus fils par celle de la commande à exécuter, en utilisant le tableau de mots comme arguments
//waitpid() permet au processus père d'attendre la fin du processus fils avant de continuer son exécution
int execComExt(char **P) {
    pid_t pid; // Numero unique du processus 
    int status;

    pid = fork(); // Création du processus fils

    if (pid == 0) {
        // Dans le processus fils, on ignore SIGINT pour éviter que Ctrl-C ne tue le fils
        signal(SIGINT, SIG_DFL); 
        gererRedirections(P);
        // Code du fils
        if (execvp(P[0], P) == -1) {
            perror("biceps: erreur d'exécution");
        }
        exit(EXIT_FAILURE); // Quitte le fils si execvp échoue
    } else if (pid < 0) {
        // Erreur lors du fork
        perror("biceps: erreur de fork");
    } else {
        // Code du père
        waitpid(pid, &status, 0); // Attend la fin du fils
    }
    return 1;
}

int detectPipe(char *bloc) {
    if (bloc == NULL) return 0;
    
    // strchr retourne un pointeur vers la première occurrence du caractère
    if (strchr(bloc, '|') != NULL) {
        return 1; // Un pipe a été détecté
    }
    
    return 0; // Pas de pipe trouvé
}