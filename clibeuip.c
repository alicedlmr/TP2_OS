#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT_CIBLE 9998
#define IP_BOUCLE_LOCALE "127.0.0.1"
#define TAILLE_MAX_TAMPON 512

int main(int nombre_arguments, char* arguments[]) {
    int descripteur_socket;
    struct sockaddr_in adresse_serveur_local;
    char tampon_donnees[TAILLE_MAX_TAMPON];
    int taille_donnees = 0;

    // Verification des arguments fournis par l'utilisateur
    if (nombre_arguments < 2) {
        printf("Utilisation :\n");
        printf("  %s liste\n", arguments[0]);
        printf("  %s mp <pseudo_destinataire> <message>\n", arguments[0]);
        printf("  %s mt <message>\n", arguments[0]);
        return 1;
    }

    // Creation du socket UDP pour envoyer les commandes
    if ((descripteur_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        perror("Erreur creation socket");
        return 2;
    }

    // Configuration de l'adresse de destination (ton propre serveur local)
    memset(&adresse_serveur_local, 0, sizeof(adresse_serveur_local));
    adresse_serveur_local.sin_family = AF_INET;
    adresse_serveur_local.sin_port = htons(PORT_CIBLE);
    adresse_serveur_local.sin_addr.s_addr = inet_addr(IP_BOUCLE_LOCALE);

    // Analyse de la commande demandee par l'utilisateur
    char* commande = arguments[1];

    if (strcmp(commande, "liste") == 0) {
        // Commande 3 : Demander la liste des presents
        sprintf(tampon_donnees, "3BEUIP");
        taille_donnees = 6;
    } 
    else if (strcmp(commande, "mp") == 0 && nombre_arguments == 4) {
        // Commande 4 : Message prive a un pseudo
        char* pseudo_cible = arguments[2];
        char* message_a_envoyer = arguments[3];
        
        tampon_donnees[0] = '4';
        strcpy(&tampon_donnees[1], "BEUIP");
        
        // On copie le pseudo cible juste apres BEUIP
        strcpy(&tampon_donnees[6], pseudo_cible);
        
        // On calcule la position juste apres le caractere de fin de chaine \0 du pseudo
        int position_message = 6 + strlen(pseudo_cible) + 1; 
        
        // On copie le message a cet endroit
        strcpy(&tampon_donnees[position_message], message_a_envoyer);
        
        // La taille totale prend en compte les deux chaines et leurs \0
        taille_donnees = position_message + strlen(message_a_envoyer) + 1;
    }
    else if (strcmp(commande, "mt") == 0 && nombre_arguments == 3) {
        // Commande 5 : Message a tout le monde
        char* message_global = arguments[2];
        
        tampon_donnees[0] = '5';
        strcpy(&tampon_donnees[1], "BEUIP");
        strcpy(&tampon_donnees[6], message_global);
        
        // La taille est celle de l'entete + le message + le \0
        taille_donnees = 6 + strlen(message_global) + 1;
    }
    else {
        printf("Commande invalide ou arguments manquants.\n");
        return 3;
    }

    // Envoi du datagramme au serveur local
    if (sendto(descripteur_socket, tampon_donnees, taille_donnees, 0, 
              (struct sockaddr *)&adresse_serveur_local, sizeof(adresse_serveur_local)) == -1) {
        perror("Erreur lors de l'envoi (sendto)");
        return 4;
    }

    printf("Commande %s envoyee au serveur avec succes !\n", commande);
    return 0;
}