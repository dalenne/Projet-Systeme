#ifndef RECUP_TACHE_H
#define RECUP_TACHE_H

#include <sys/types.h>
#include "task.h"

arguments recupArgv(int fd);
struct task **parcoursTasks(const char *tasks_path);
struct task *sousTasks(char *path, char *name);
uint16_t getType(char *path);
void free_all_tasks(struct task **tasks);

#endif