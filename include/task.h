#ifndef TASK_H
#define TASK_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <sys/types.h>
#include "request.h"

//La structure task stocke toutes les informations nécessaires pour une tache associée
struct task{
    uint64_t taskID;  // pareil que name mais on met direct en uint64
    timing *time;
    command *cmd;
};

//Crée un élément de struct task à partir des informations récupérées 
// dans le dossier de la task 
struct task* task_new(uint64_t id, timing* t, command* c);

//Fonction permettant de tester si la tache a correctement 
// été créée. 
void affiche_task(struct task* task);

//Ajoute une task dans le tableau des taches multiples
//Pas sûre de la garder, en discussion
//struct task* add_task_multi(struct task* taskPrincipale, struct task* tacheAjout);

//Créé une struct timing
struct timing* timing_new(char * path);

/**
 * Retourne vrai si le timing correspond à l'heure actuelle
 */
bool check_time_test(struct task *t, struct tm *now);

//libère ybe commande
void free_command(command *cmd);

// libère une tâche
void free_task(struct task *t);

#endif