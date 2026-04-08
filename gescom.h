#ifndef GESCOM_H
#define GESCOM_H

//Nombre maximum de commandes internes
#define NBMAXC 10 

// Variables exportées pour l'analyse 
extern char **Mots;
extern int NMots;

// Prototypes des fonctions de gestion des commandes
int analyseCom(char *ligne);
void libereMots(void);
void ajouteCom(char *nom, int (*fonction)(int, char **));
void majComInt(void);
void listeComInt(void);
int execComInt(int N, char **P);
int execComExt(char **P);

// Détection de | pour detecter les pipes
int detectPipe(char *bloc);

// Execution des pipes
void execPipe(char *bloc);

// Fonction pour gérer les redirections <, >, >>
void gererRedirections(char **Mots);

#endif