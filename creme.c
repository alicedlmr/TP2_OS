#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <signal.h>
#include <unistd.h>
#include "creme.h" 

#define PORT 9998
#define PORT_CIBLE 9998
#define LBUF 512
#define MAX_UTILISATEURS 255
#define IP_BOUCLE_LOCALE "127.0.0.1"
#define TAILLE_MAX_TAMPON 512

// Variable globale
int sid;
char mon_pseudo[256];

// Structure pour stocker les couples IP + pseudo
struct User {
    unsigned long ip;
    char pseudo[256];
};

struct User user_table[MAX_UTILISATEURS];
int nb_utilisateurs = 0;

// Fonction utilitaire pour formater l'adresse IP en chaine de caracteres
char* format_ip(unsigned long A) {
    static char b[16];
    sprintf(b,"%u.%u.%u.%u", (unsigned int)(A>>24&0xFF), (unsigned int)(A>>16&0xFF),
            (unsigned int)(A>>8&0xFF), (unsigned int)(A&0xFF));
    return b;
}

// Fonction pour ajouter ou mettre a jour un utilisateur sans faire de doublon
void ajout_utilisateur(unsigned long ip, const char* pseudo) {
    for (int i = 0; i < nb_utilisateurs; i++) {
        if (user_table[i].ip == ip) {
            // L'utilisateur existe deja, on met a jour son pseudo au cas ou
            strncpy(user_table[i].pseudo, pseudo, 255);
            user_table[i].pseudo[255] = '\0';
            return;
        }
    }
    // Si on ne l'a pas trouve et qu'il reste de la place, on l'ajoute
    if (nb_utilisateurs < MAX_UTILISATEURS) {
        user_table[nb_utilisateurs].ip = ip;
        strncpy(user_table[nb_utilisateurs].pseudo, pseudo, 255);
        user_table[nb_utilisateurs].pseudo[255] = '\0';
        nb_utilisateurs++;
#ifdef TRACE
        printf("[TRACE] Nouvel utilisateur ajoute : %s (%s)\n", pseudo, format_ip(ip));
#endif
    }
}

// Code 0 - Fonction declenchee a l'arret du serveur
void gerer_arret(int sig) {
    struct sockaddr_in BcastSock;
    memset(&BcastSock, 0, sizeof(BcastSock));
    BcastSock.sin_family = AF_INET;
    BcastSock.sin_port = htons(PORT);
    BcastSock.sin_addr.s_addr = inet_addr("192.168.88.255");

    char message_broadcast[LBUF];
    snprintf(message_broadcast, sizeof(message_broadcast), "0BEUIP%s", mon_pseudo);
    
    // Envoi du broadcast de deconnexion
    sendto(sid, message_broadcast, strlen(message_broadcast), 0, (struct sockaddr *)&BcastSock, sizeof(BcastSock));
    
#ifdef TRACE
    printf("\n[TRACE] Signal %d recu. Message de deconnexion (code 0) envoye. Arret du serveur.\n", sig);
#endif
    close(sid); // Ajout d'une fermeture propre du socket
    exit(0); // Fermeture propre
}

//FONCTION DE LA LIBRAIRIE : SERVEUR - Anciennement le main() de servbeuip.c =========================================================
int beuip_serveur(const char* pseudo) {
    int n;
    struct sockaddr_in SockConf, Sock, BcastSock;
    socklen_t ls;
    // Buffer pour recevoir les messages, on ajoute 1 pour le caractere de fin de chaine '\0'
    char buf[LBUF+1];

    // Enregistrement des signaux (Ctrl+C ou kill)
    signal(SIGINT, gerer_arret);
    signal(SIGTERM, gerer_arret);

    // strncpy() permet de copier la chaine pseudo dans mon_pseudo en limitant a 255 caracteres pour eviter les depassements de tampon
    strncpy(mon_pseudo, pseudo, 255);
    mon_pseudo[255] = '\0';

    // Creation du socket UDP
    if ((sid = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        perror("socket");
        return 2;
    }

    // Autorisation d'envoi en broadcast
    int broadcastEnable = 1;
    // setsockopt() est utilise pour configurer les options du socket. 
    // on active l'option SO_BROADCAST pour permettre l'envoi de messages en broadcast sur le reseau local.
    if (setsockopt(sid, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable)) < 0) {
        perror("setsockopt SO_BROADCAST");
        return 3;
    }

    // Initialisation pour le bind()
    // memset() est utilise pour initialiser la structure SockConf a zero avant de la configurer.
    memset(&SockConf, 0, sizeof(SockConf));
    SockConf.sin_family = AF_INET;
    SockConf.sin_port = htons(PORT);
    SockConf.sin_addr.s_addr = INADDR_ANY; 

    if (bind(sid, (struct sockaddr *) &SockConf, sizeof(SockConf)) == -1) {
        perror("bind");
        return 4;
    }
#ifdef TRACE
    printf("[TRACE] Serveur BEUIP attache au port %d avec le pseudo '%s'\n", PORT, mon_pseudo);
#endif

    // Preparation de l'adresse de destination pour le broadcast
    memset(&BcastSock, 0, sizeof(BcastSock));
    BcastSock.sin_family = AF_INET;
    BcastSock.sin_port = htons(PORT);
    BcastSock.sin_addr.s_addr = inet_addr("192.168.88.255");

    // Construction et envoi du message broadcast d'arrivee (code '1')
    char message_broadcast[LBUF];
    snprintf(message_broadcast, sizeof(message_broadcast), "1BEUIP%s", mon_pseudo);
    
    if (sendto(sid, message_broadcast, strlen(message_broadcast), 0, (struct sockaddr *)&BcastSock, sizeof(BcastSock)) == -1) {
        perror("sendto broadcast");
    } else {
#ifdef TRACE
        printf("[TRACE] Message broadcast envoye : %s\n", message_broadcast);
#endif
    }

    // Boucle principale d'ecoute des messages entrants
    for (;;) {
        ls = sizeof(Sock);
        if ((n = recvfrom(sid, buf, LBUF, 0, (struct sockaddr *)&Sock, &ls)) == -1) {
            perror("recvfrom");
            continue;
        }
        
        buf[n] = '\0';

        // Verification de l'entete (taille minimale et chaine "BEUIP")
        if (n >= 6 && strncmp(&buf[1], "BEUIP", 5) == 0) {
            char code = buf[0];
            char* sender_pseudo = &buf[6];
            // ntohl() est utilise pour convertir l'adresse IP du sender du format reseau (big-endian) au format hote (little-endian sur la plupart des machines).
            unsigned long sender_ip = ntohl(Sock.sin_addr.s_addr);

            // On ajoute ou met a jour l'utilisateur dans la table
            if (code == '1' || code == '2') {
                ajout_utilisateur(sender_ip, sender_pseudo);
            }

            // Si le message recu est un broadcast (code '1'), on repond par un AR (code '2')
            if (code == '1') {
                char ar_msg[LBUF];
                snprintf(ar_msg, sizeof(ar_msg), "2BEUIP%s", mon_pseudo);
                
                if (sendto(sid, ar_msg, strlen(ar_msg), 0, (struct sockaddr *)&Sock, ls) == -1) {
                    perror("sendto AR");
                } else {
#ifdef TRACE
                    printf("[TRACE] AR (code 2) envoye a %s\n", format_ip(sender_ip));
#endif
                }
            }
            
            // Verification securite : on s'assure que les codes de commandes viennent bien de notre propre client local
            int provient_du_client_local = (strcmp(format_ip(sender_ip), "127.0.0.1") == 0);

            if (code == '3' && provient_du_client_local) {
                // Commande "liste"
                printf("=== Liste des etudiants presents ===\n");
                if (nb_utilisateurs == 0) {
                    printf(" (Personne n'est connecte pour le moment au serveur)\n");
                } else {
                    for (int i = 0; i < nb_utilisateurs; i++) {
                        printf("- %s (%s)\n", user_table[i].pseudo, format_ip(user_table[i].ip));
                    }
                }
                printf("====================================\n");
            }
            else if (code == '4' && provient_du_client_local) {
                // Commande "message a un pseudo"
                char* pseudo_cible = &buf[6];
                int position_message = 6 + strlen(pseudo_cible) + 1;
                char* message_a_envoyer = &buf[position_message];
                
                unsigned long ip_cible = 0;
                // Recherche de l'IP correspondante dans notre table
                for (int i = 0; i < nb_utilisateurs; i++) {
                    if (strcmp(user_table[i].pseudo, pseudo_cible) == 0) {
                        ip_cible = user_table[i].ip;
                        break;
                    }
                }
                
                if (ip_cible != 0) {
                    // Si on a trouve, on forge le message code 9
                    char tampon_transfert[LBUF];
                    tampon_transfert[0] = '9';
                    strcpy(&tampon_transfert[1], "BEUIP");
                    strcpy(&tampon_transfert[6], message_a_envoyer);
                    int taille_transfert = 6 + strlen(message_a_envoyer) + 1;
                    
                    struct sockaddr_in AdresseDestinataire;
                    memset(&AdresseDestinataire, 0, sizeof(AdresseDestinataire));
                    AdresseDestinataire.sin_family = AF_INET;
                    AdresseDestinataire.sin_port = htons(PORT);
                    AdresseDestinataire.sin_addr.s_addr = htonl(ip_cible); // On remet dans le format reseau
                    
                    sendto(sid, tampon_transfert, taille_transfert, 0, 
                          (struct sockaddr*)&AdresseDestinataire, sizeof(AdresseDestinataire));
#ifdef TRACE
                    printf("[TRACE] Message relaye avec succes a %s.\n", pseudo_cible);
#endif
                } else {
                    printf("Erreur : Pseudo '%s' introuvable dans la table.\n", pseudo_cible);
                }
            }
            else if (code == '5' && provient_du_client_local) {
                // Commande "message a tout le monde"
                char* message_global = &buf[6];
                
                char tampon_transfert[LBUF];
                tampon_transfert[0] = '8'; // On l'envoie comme un message normal (code 8)
                strcpy(&tampon_transfert[1], "BEUIP");
                strcpy(&tampon_transfert[6], message_global);
                int taille_transfert = 6 + strlen(message_global) + 1;

                int messages_envoyes = 0;

                // On boucle sur tous les utilisateurs pour leur envoyer
                for (int i = 0; i < nb_utilisateurs; i++) {
                    if (strcmp(user_table[i].pseudo, mon_pseudo) != 0) {
                        struct sockaddr_in AdresseDestinataire;
                        memset(&AdresseDestinataire, 0, sizeof(AdresseDestinataire));
                        AdresseDestinataire.sin_family = AF_INET;
                        AdresseDestinataire.sin_port = htons(PORT);
                        AdresseDestinataire.sin_addr.s_addr = htonl(user_table[i].ip);
                        
                        sendto(sid, tampon_transfert, taille_transfert, 0, 
                            (struct sockaddr*)&AdresseDestinataire, sizeof(AdresseDestinataire));
                    
                        messages_envoyes++;
                    }
                }
#ifdef TRACE
                printf("[TRACE] Message diffuse a tout le reseau (%d destinataires).\n", messages_envoyes);
#endif
            }
            else if (code == '9') {
                // Reception d'un message entrant d'un autre etudiant
                char* message_recu = &buf[6];
                char* pseudo_expediteur = "Inconnu";
                
                // On identifie l'expediteur grace a son IP
                for (int i = 0; i < nb_utilisateurs; i++) {
                    if (user_table[i].ip == sender_ip) {
                        pseudo_expediteur = user_table[i].pseudo;
                        break;
                    }
                }
                
                if (strcmp(pseudo_expediteur, "Inconnu") != 0) {
                    printf("\nMessage de %s : %s\n", pseudo_expediteur, message_recu);
                } else {
                    printf("\nMessage recu d'une IP non enregistree (%s) : %s\n", format_ip(sender_ip), message_recu);
                }
            }
            else if (code == '8') {
                // Reception d'un message entrant destine a TOUT LE MONDE (protocole ameliore)
                char* message_recu = &buf[6];
                char* pseudo_expediteur = "Inconnu";
                
                // On identifie l'expediteur grace a son IP
                for (int i = 0; i < nb_utilisateurs; i++) {
                    if (user_table[i].ip == sender_ip) {
                        pseudo_expediteur = user_table[i].pseudo;
                        break;
                    }
                }
                
                if (strcmp(pseudo_expediteur, "Inconnu") != 0) {
                    printf("\n[A TOUT LE MONDE] %s a dit : %s\n", pseudo_expediteur, message_recu);
                } else {
                    printf("\n[A TOUT LE MONDE] IP non enregistree (%s) a dit : %s\n", format_ip(sender_ip), message_recu);
                }
            } else if (code == '0') {
                // Reception d'un message de deconnexion
                for (int i = 0; i < nb_utilisateurs; i++) {
                    if (user_table[i].ip == sender_ip) {
                        printf("\nL'utilisateur %s (%s) a quitte le reseau. Suppression de la table.\n", 
                               user_table[i].pseudo, format_ip(sender_ip));
                        
                        // Suppression en decalant les elements suivants vers la gauche
                        for (int j = i; j < nb_utilisateurs - 1; j++) {
                            user_table[j] = user_table[j + 1];
                        }
                        nb_utilisateurs--; // On reduit la taille de la table
                        break;
                    }
                }
            }
        }
    }
    return 0;
}


//FONCTIONS DE LA LIBRAIRIE : CLIENT - Factorisation du code pour envoyer au serveur local========================================================= 

// Fonction pour simplifier l'envoi des commandes depuis le client
static int envoyer_udp_local(char* tampon_donnees, int taille_donnees) {
    int sock_client;
    struct sockaddr_in adresse_serveur_local;

    // Creation du socket UDP pour envoyer les commandes
    if ((sock_client = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        perror("Erreur creation socket client");
        return -1;
    }

    // Configuration de l'adresse de destination (ton propre serveur local)
    memset(&adresse_serveur_local, 0, sizeof(adresse_serveur_local));
    adresse_serveur_local.sin_family = AF_INET;
    adresse_serveur_local.sin_port = htons(PORT_CIBLE);
    adresse_serveur_local.sin_addr.s_addr = inet_addr(IP_BOUCLE_LOCALE);

    // Envoi du datagramme au serveur local
    if (sendto(sock_client, tampon_donnees, taille_donnees, 0, 
              (struct sockaddr *)&adresse_serveur_local, sizeof(adresse_serveur_local)) == -1) {
        perror("Erreur lors de l'envoi (sendto local)");
        close(sock_client);
        return -1;
    }
    
    close(sock_client);
    return 0;
}

// Envoie le code '3' au serveur local pour afficher la liste
int beuip_demander_liste() {
    char tampon_donnees[10];
    sprintf(tampon_donnees, "3BEUIP");
    return envoyer_udp_local(tampon_donnees, 6);
}

// Envoie le code '4' au serveur local pour un message prive
int beuip_envoyer_prive(const char* pseudo_cible, const char* message_a_envoyer) {
    char tampon_donnees[TAILLE_MAX_TAMPON];
    tampon_donnees[0] = '4';
    strcpy(&tampon_donnees[1], "BEUIP");
    strcpy(&tampon_donnees[6], pseudo_cible);
    int position_message = 6 + strlen(pseudo_cible) + 1; 
    strcpy(&tampon_donnees[position_message], message_a_envoyer);
    int taille_donnees = position_message + strlen(message_a_envoyer) + 1;

    return envoyer_udp_local(tampon_donnees, taille_donnees);
}

// Envoie le code '5' au serveur local pour un message a tout le monde
int beuip_envoyer_tous(const char* message_global) {
    char tampon_donnees[TAILLE_MAX_TAMPON];
    tampon_donnees[0] = '5';
    strcpy(&tampon_donnees[1], "BEUIP");
    strcpy(&tampon_donnees[6], message_global);
    int taille_donnees = 6 + strlen(message_global) + 1;

    return envoyer_udp_local(tampon_donnees, taille_donnees);
}