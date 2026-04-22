#ifndef CREME_H
#define CREME_H


//PARTIE SERVEUR
 
// Lance la boucle principale d'ecoute du serveur BEUIP
// Cette fonction est bloquante et il faut donc un processus fils
//int beuip_serveur(const char* pseudo);
void* serveur_udp(void* p); // thread du serveur UDP



//PARTIE CLIENT
//Avec commande interne pour biceps


// Envoie le code '3' au serveur local pour afficher la liste
/*int beuip_demander_liste();

// Envoie le code '4' au serveur local pour un message prive
int beuip_envoyer_prive(const char* pseudo_cible, const char* message);

// Envoie le code '5' au serveur local pour un message a tout le monde
int beuip_envoyer_tous(const char* message);*/

//Prototypes des fonctions de commande interne pour le client, qui seront appelées par la fonction commande
void beuip_cmd_liste();
void beuip_cmd_prive(char *message, char *pseudo_cible);
void beuip_cmd_tous(char *message);
void beuip_cmd_arret();

// On fusionne les fonctions pour les commandes internes 
void commande(char octet1, char *message, char *pseudo);

//LISTE CHAINEE
// Definition de la longueur maximum du pseudo
#define LPSEUDO 23

// Definition de la structure de la liste chainee
struct elt {
    char nom[LPSEUDO+1]; // nom de l'element
    char adip[16];       // IPv4 de l'element
    struct elt *next;    // adresse du prochain element
};

// Variable globale pour la tete de la liste, remplace user_table
extern struct elt *tete_liste;


#endif