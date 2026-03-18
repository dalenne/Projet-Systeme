#ifndef exec_Task_H

#include "./task.h"

/**
 * Exécute une tâche task
 * Retourne -1 si il y a une erreur lors de l'exécution, sinon exécute la tâche correctement
 */
int execute_task(struct task * task, const char * task_path);

#endif