#ifndef CREME_H
#define CREME_H


//PARTIE SERVEUR
 
// Lance la boucle principale d'ecoute du serveur BEUIP
// Cette fonction est bloquante et il faut donc un processus fils
int beuip_serveur(const char* pseudo);



//PARTIE CLIENT
//Avec commande interne pour biceps


// Envoie le code '3' au serveur local pour afficher la liste
int beuip_demander_liste();

// Envoie le code '4' au serveur local pour un message prive
int beuip_envoyer_prive(const char* pseudo_cible, const char* message);

// Envoie le code '5' au serveur local pour un message a tout le monde
int beuip_envoyer_tous(const char* message);

#endif