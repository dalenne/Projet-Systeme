#ifndef FORMAT_TASKS_H
#define FORMAT_TASKS_H
#include "task.h"
#include "reply.h"

// fichier pour tout ce qui concerne l'option ls

// méthode pour afficher sur la sortie standard la liste de tâches
void format_task_line(struct task *t, char *out, size_t maxlen);
// méthode pour le write_reply : écrit une commande dans le bon format
int write_command(int fd, const command *cmd);
struct task *copy_task(const struct task *src);
//méthode pour le read_reply : reconstruit une tâche à partir de ce qu'il y a écrit dans le tube
struct task *read_task(int fd, int *bytes);

#endif