#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include "gescom.h"
#include "colors.h"
#include "creme.h"
#include <pthread.h>

#define FICHIER_HISTORIQUE ".historique_biceps" // Stockage de l'historique 

// Variable globale pour stocker le PID du processus serveur en arriere-plan
//pid_t pid_serveur_beuip = 0;

//Variable thread
pthread_t thread_serveur_beuip = 0;
int serveur_actif = 0; // Flag pour indiquer si le serveur est actif

// Fonction exit : quitte le programme
int Sortie(int N, char *P[]) { 
    //On change la logique de la fonction en remplaçant par l'utilisation des threads
    if (serveur_actif) {
        printf("[biceps] Arret du serveur BEUIP en cours...\n");
        
        // pthread_cancel() envoie une requete d'annulation au thread identifie par thread_serveur_beuip
        pthread_cancel(thread_serveur_beuip);
        
        // pthread_join() est utilisee pour attendre la fin du thread apres lui avoir demande de s'arreter, afin de s'assurer qu'il se termine correctement
        pthread_join(thread_serveur_beuip, NULL); 
    }

    write_history(FICHIER_HISTORIQUE); // Sauvegarde du fichier d'historique
    printf("\n[biceps] Sortie ok du programme. Bye bye !\n"); // Message de confirmation
    exit(0); }

// version : affiche la version du programme et la date de compilation   
int vers(int N, char **P) {
    printf("biceps version 2.2 - %s\n", __DATE__);
    return 1;
}

// cd : change le répertoire de travail
int cd(int N, char **P) {
    if (N < 2) {
        // Comportement standard : "cd" seul ramène au dossier personnel (HOME)
        char *home = getenv("HOME");
        if (home != NULL) {
            if (chdir(home) != 0) {
                perror("biceps: cd (HOME)");
            }
        } else {
            // Si variable non définie
            fprintf(stderr, "biceps: cd: variable HOME non définie\n");
        }
    } else {
        // chdir() permet de changer le répertoire de travail du processus courant, en utilisant le chemin spécifié dans P[1]
        if (chdir(P[1]) != 0) {
            perror("biceps: cd");
        }
    }
    return 1;
}

// pwd : affiche le répertoire courant
int pwd(int N, char **P) {
    char cwd[1024]; // Buffer pour stocker le chemin du répertoire courant
    // getcwd() permet de récupérer le chemin du répertoire de travail actuel et de le stocker dans cwd
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("%s\n", cwd); // Affiche le chemin du répertoire courant
    } else {
        perror("biceps: pwd");
    }
    return 1;
}

// Commandes pour gérer le serveur BEUIP 
//beuip start <pseudo> : lance le serveur en arrière-plan avec le pseudo spécifié 
//beuip stop : arrête le serveur s'il est en cours d'exécution
//beuip list : affiche la liste des utilisateurs presents au format "IP : nom", code '3'
//beuip message <pseudo> <message> : envoie un message prive à l'utilisateur spécifié, code '4'
//beuip message all <message> : envoie un message à tous les utilisateurs du reseau, code '5'

int commande_beuip(int N, char **P) {
    if (N < 2) {
        printf("Utilisation : beuip <start|stop|list|message>\n");
        return 1;
    }

    if (strcmp(P[1], "start") == 0) {
        if (N < 3) {
            printf("Erreur : Il manque le pseudo. (ex: beuip start toto)\n");
            return 1;
        }
        // On utilise notre nouvelle variable globale serveur_actif
        if (serveur_actif) {
            printf("Erreur : Un serveur BEUIP tourne deja.\n");
            return 1;
        }

        char *pseudo_pour_thread = strdup(P[2]);
        // Création du thread pour le serveur UDP
        // pthread_create() permet de lancer la fonction serveur_udp dans un thread en arriere-plan
        // P[2] est le pseudo, on le passe en parametre au thread 
        if (pthread_create(&thread_serveur_beuip, NULL, serveur_udp, (void*)pseudo_pour_thread) != 0) {
            perror("Erreur lors de la creation du thread serveur");
            free(pseudo_pour_thread); // Libération de la mémoire en cas d'erreur
        } else {
            serveur_actif = 1; // Le serveur tourne !
            printf("[biceps] Serveur UDP lance en arriere-plan (Thread) avec le pseudo '%s'.\n", P[2]);
        }
    } 
    else if (strcmp(P[1], "stop") == 0) {
        // On verifie d'abord que le serveur tourne avant d'essayer de l'arreter
        if (!serveur_actif) {
            printf("Aucun serveur BEUIP n'est en cours d'execution.\n");
            return 1;
        }
        
        printf("[biceps] Arret du serveur en cours...\n");

        // On prévient les autres avant de couper 
        commande('0', NULL, NULL);
        
        // beuip_envoyer_deconnexion(); 

        // pthread_cancel() envoie une requete d'annulation au thread = kill
        pthread_cancel(thread_serveur_beuip);
        
        // pthread_join() attend que le thread se termine vraiment = waitpid
        pthread_join(thread_serveur_beuip, NULL);
        
        serveur_actif = 0; // On reinitialise le statut car le serveur est maintenant arrete
        printf("[biceps] Serveur BEUIP arrete.\n");
    } 
    else if (strcmp(P[1], "list") == 0) {
        // Affiche la liste des utilisateurs connectés, code '3'
        commande('3', NULL, NULL);
    }
    else if (strcmp(P[1], "message") == 0) {
        if (N < 4) {
            printf("Utilisation : beuip message <pseudo|all> <message>\n");
            return 1;
        }

        // Il faut reconstruire le message si l'utilisateur n'a pas mis de guillemets car gescom a decoupe la ligne en mots
        char message_complet[512] = "";
        for (int i = 3; i < N; i++) {
            strcat(message_complet, P[i]);
            if (i < N - 1) strcat(message_complet, " "); // Remettre les espaces
        }

        if (strcmp(P[2], "all") == 0) {
            // Envoie un message à tout le monde, code '5' + message
            commande('5', message_complet, NULL);
        } else {
            // Envoie un message privé à un utilisateur, code '4' + pseudo + message
            commande('4', P[2], message_complet);
        }
    }
    else {
        printf("Sous-commande inconnue. Utilisation : beuip <start|stop|list|message>\n");
    }

    usleep(100000); // Petit délai pour s'assurer que les messages sont traités avant d'afficher le prompt à nouveau
    return 1;
}

// Commande: mess pour gérer les messages BEUIP depuis le client
// Sous-commandes : 
//mess liste : affiche la liste des utilisateurs connectés, code '3' 
// mess mp <pseudo> <msg>: envoie un message privé à un utilisateur, code '4' + pseudo + message
// mess mt <msg> : envoie un message à tout le monde, code '5' + message
/*int commande_mess(int N, char **P) {
    if (N < 2) {
        printf("Utilisation :\n");
        printf("  mess liste\n");
        printf("  mess mp <pseudo> <message>\n");
        printf("  mess mt <message>\n");
        return 1;
    }

    if (strcmp(P[1], "liste") == 0) {
        // Remplacement par la nouvelle fonction centralisee: code '3'
        commande('3', NULL, NULL);
    } 
    else if (strcmp(P[1], "mp") == 0) {
        if (N < 4) {
            printf("Erreur : mess mp <pseudo> <message>\n");
            return 1;
        }
        // Il faut reconstruire le message si l'utilisateur n'a pas mis de guillemets car gescom a decoupe la ligne en mots
        char message_complet[512] = "";
        for (int i = 3; i < N; i++) {
            strcat(message_complet, P[i]);
            if (i < N - 1) strcat(message_complet, " "); // Remettre les espaces
        }
        // Remplacement par la nouvelle fonction centralisee: code '4', avec le message et le pseudo cible
        commande('4', message_complet, P[2]);
    } 
    else if (strcmp(P[1], "mt") == 0) {
        if (N < 3) {
            printf("Erreur : mess mt <message>\n");
            return 1;
        }
        // Reconstruction du message
        char message_complet[512] = "";
        for (int i = 2; i < N; i++) {
            strcat(message_complet, P[i]);
            if (i < N - 1) strcat(message_complet, " ");
        }
        // Remplacement par la nouvelle fonction centralisee: code '5' avec le message et pas de pseudo cible
        commande('5', message_complet, NULL);
    } 
    else {
        printf("Sous-commande inconnue pour 'mess'.\n");
    }

    usleep(100000); // Petit délai pour s'assurer que les messages sont traités avant d'afficher le prompt à nouveau
    return 1;
}*/


// majComInt: met dans le tableau toutes les fonctions internes que l'on décide d'y mettre et qui sera appelée au tout début du programme
void majComInt(void) {
    ajouteCom("exit", Sortie); 
    ajouteCom("version", vers);
    ajouteCom("cd", cd);
    ajouteCom("pwd", pwd);
    // Commandes pour le serveur BEUIP
    ajouteCom("beuip", commande_beuip);
    //ajouteCom("mess", commande_mess);
}


int main() {
    // Annulation du Control-C
    // signal() est utilisée pour définir le comportement du programme face à un signal spécifique, ici SIGINT (généré par Ctrl-C)
    // on retrouve la corespondance entre le signal et la fonction de gestion associée dans signal.h
    signal(SIGINT, SIG_IGN);

    // Chargement de l'historique
    // read_history() permet de charger l'historique des commandes à partir du fichier spécifié
    read_history(FICHIER_HISTORIQUE);

    //initialistaion des variables et pointeurs pour le prompt
    char nommachine[1024];
    char *nomutilisateur;
    char *prompt;
    char *commande;
    char suffixe;

    majComInt(); // Initialisation des commandes internes
    listeComInt(); // Verification de départ de la liste des commandes internes

    // getenv() pour récupérer le nom utilisateur au niveau des variables d'environnement, le nom correspond à l'utilisateur qui à lancé le programme
    nomutilisateur = getenv("USER"); 
    // si variable non définie, on met "uknown" par sécurité
    if (nomutilisateur == NULL) nomutilisateur = "unknown";

    // gethostname() pour récupérer le nom de la machine, sur laquelle le programme est éxécuté
    if (gethostname(nommachine, sizeof(nommachine)) != 0) {
        strcpy(nommachine, "localhost"); //nom par défaut si variable non définie ou erreur
    }

    // getuid() renvoie l'ID de l'utilisateur courant, 0 = root
    suffixe = (getuid() == 0) ? '#' : '$';

    // construction du prompt -> utilisateur@machine$
    // Taille : user + '@' + host + suffixe + ' ' + '\0'
    int prompt_size = strlen(nomutilisateur) + strlen(nommachine) + 4; // 4 = '@' + suffixe + ' ' + '\0'
    prompt = (char *)malloc(prompt_size * sizeof(char)); 

    if (prompt == NULL) {
        perror("Erreur de malloc prompt");
        exit(EXIT_FAILURE);
    }

    sprintf(prompt, "%s@%s%c ", nomutilisateur, nommachine, suffixe);

    // Boucle interactive 
    printf("Vous êtes dans biceps v2.2 \n");
    
    while (1) {
        // affichage du prompt et lecture de la commande avec readline
        colors(F_CYAN);
        commande = readline(prompt);
        colors(RESET);

        // Gestion de Control-D, si readline retourne NULL
        if (commande == NULL) {
            Sortie(0, NULL);
        }

        // on verifie si la commande a été saisie mais au-dessus
        // strspn() pour vérifier si la commande n'est pas composée uniquement d'espaces, de tabulations ou de sauts de ligne
        if (*commande != '\0' && strspn(commande, " \t\n") != strlen(commande)) {
            add_history(commande);

            char *p_commande = commande;// Pointeur pour parcourir la commande lors du découpage
            char *bloc; // Pointeur pour stocker chaque bloc de commande découpé

            // Découpage selon ';'
            while ((bloc = strsep(&p_commande, ";")) != NULL) {
                if (*bloc == '\0') continue;

                // On regarde d'abord s'il y a des pipes
                if (detectPipe(bloc)) {
                    execPipe(bloc); 
                } else {
                    // Annalyse par bloc 
                    if (analyseCom(bloc) > 0) {
                
                        // Tentative d'exécution en tant que commande interne
                        if (!execComInt(NMots, Mots)) {
                            // On execute ext après interne
                            execComExt(Mots);
                        }

                        libereMots();
                    }
                }
            }
        }   
        // Libération de la mémmoire pour commande 
        free(commande);
        
    }
    // Libération du prompt avant de quitter
    free(prompt);
    return 0;
    
}