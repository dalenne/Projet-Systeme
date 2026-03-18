#ifndef EXEC_OPTION_TASKS_H
#define EXEC_OPTION_TASKS_H

#include <sys/types.h>
#include <stdint.h>
#include "task.h"
#include "request.h"

void create_task(request, uint64_t);
int create_combined_task(request req, uint64_t new_id);


void removeTask(request* , reply *);
void removeDirRec(char *);



#endif