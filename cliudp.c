/*****
* Exemple de client UDP
* socket en mode non connecte
*****/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

/* parametres :
        P[1] = nom de la machine serveur
        P[2] = port
        P[3] = message
*/
int main(int N, char*P[])
{
int sid;
struct hostent *h;
struct sockaddr_in Sock;

    if (N != 4) {
        fprintf(stderr,"Utilisation : %s nom_serveur port message\n", P[0]);
        return(1);
    }
    /* creation du socket */
    if ((sid=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP)) < 0) {
        perror("socket");
        return(2);
    }
    /* recuperation adresse du serveur */
    if (!(h=gethostbyname(P[1]))) {
        perror(P[1]);
        return(3);
    }
    bzero(&Sock,sizeof(Sock));
    Sock.sin_family = AF_INET;
    bcopy(h->h_addr,&Sock.sin_addr,h->h_length);
    Sock.sin_port = htons(atoi(P[2]));
    if (sendto(sid,P[3],strlen(P[3]),0,(struct sockaddr *)&Sock,
                           sizeof(Sock))==-1) {
        perror("sendto");
        return(4);
    }
    printf("Envoi OK !\n");

    //Rception du message de confirmation
    char buffer [512];
    //Stock les données du serveur qui envoir le message 
    struct sockaddr_in fromAddr;
    //Permet de savoir la taille de fromAddr pour la fonction recvfrom()
    socklen_t fromAddrLen = sizeof(fromAddr);
    //Variable pour stocker le resultat de recvfrom()
    int resultatreception;

    printf("En attente de la confirmation du serveur...\n");
    resultatreception = recvfrom(sid, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&fromAddr, &fromAddrLen);
    
    if (resultatreception == -1) {
        perror("recvfrom (AR)");
        return(5);
    }
    
    //Ajout du caractère de fin de chaîne et affichage 
    buffer[resultatreception] = '\0';
    printf("Accusé de réception reçu du serveur : %s\n", buffer);
    return 0;
}

