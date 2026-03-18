#include "../../include/task.h"
#include "../../include/request.h"
#include <time.h>
#include <stddef.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <endian.h>

struct task* task_new(uint64_t id, timing* t, command* c){
    struct task* task = calloc(1, sizeof(struct task));
    if (!task) {
        perror("malloc");
        return NULL;
    }
    task->taskID = id;
    task->time = t;
    task->cmd = c;
    return task;
}

bool check_time_test(struct task *t, struct tm *now) {
    if (!t || t->time == NULL) {
        return false;
    }
    int minute = now->tm_min;
    int hour = now->tm_hour;
    int day = now->tm_wday;
    uint64_t m = t->time->minutes;
    uint32_t h = t->time->hours;
    uint8_t d = t->time->days;
    bool doit_exec =
        (m & (1ULL << minute)) &&
        (h & (1U   << hour)) &&
        (d & (1U   << day));
    return doit_exec;
}

void affiche_task(struct task* t){
    if (!t) return;
    printf("Task ID : %lu\n", t->taskID);
    if (t->time) {
        printf("Timing: minutes=%lu heures=%u jours=%u\n", t->time->minutes, t->time->hours, t->time->days);
    }
    if (t->cmd) {
        printf("Command type: %u\n", t->cmd->TYPE);
        if (t->cmd->TYPE == 0) {  // SI
            printf("ARGC: %u\n", t->cmd->commands.SI.arguments.ARGC);
            for (uint32_t i = 0; i < t->cmd->commands.SI.arguments.ARGC; ++i) {
                string *s = &t->cmd->commands.SI.arguments.ARGV[i];
                printf("ARGV[%u]: %.*s\n", i, s->LENGTH, s->DATA);
            }
        } else {
            printf("NBRCMDS: %u\n", t->cmd->commands.combinaison_cmd.NBRCMDS);
        }
    }
}

//Créé une struct timing
struct timing* timing_new(char * path){
    struct timing *time = calloc(1, sizeof(struct timing));
    if (!time)
    {
        return NULL ;
    }
    
    int fd = open(path, O_RDONLY);
    if(fd<0){
        perror("Problème dans l'ouverture du fichier timing");
        return NULL;
    }

    // pour éviter les problèmes avec le read, on lit chaque valeur 
    ssize_t nread = read(fd, &time->minutes, sizeof(time->minutes));
    if (nread!= sizeof(time->minutes))
    {
        goto pblmread ;
    }
    time->minutes = be64toh(time->minutes);  // conversion en big-endian

    nread = read(fd, &time->hours, sizeof(time->hours));
    if (nread != sizeof(time->hours))
    {
        goto pblmread;
    } 
    time->hours = be32toh(time->hours);

    nread = read(fd, &time->days, sizeof(time->days));
    if (nread != sizeof(time->days))
    {
        goto pblmread;
    } 

    close(fd) ;
    return time;

    pblmread:
        close(fd) ;
        free(time);
        perror("Problème dans le read");
        return NULL ;

}

// méthodes pour le free_task

//libère les arguments
static void free_arguments(arguments *args) {
    for (uint32_t i = 0; i < args->ARGC; ++i) {
        free(args->ARGV[i].DATA);
    }
    free(args->ARGV);
}

// libère les commandes
void free_command(command *cmd) {
    if (!cmd) return;
    if (cmd->TYPE == SI_OCTET) {
        free_arguments(&cmd->commands.SI.arguments);
    } else if (cmd->TYPE == SQ_OCTET) {
        for (uint32_t i = 0; i<cmd->commands.combinaison_cmd.NBRCMDS; ++i) {

            free_command(cmd->commands.combinaison_cmd.CMD[i]);
        }
        free(cmd->commands.combinaison_cmd.CMD);
    }
    free(cmd);
}

void free_task(struct task *t) {
    if (!t) return;
    free(t->time);
    free_command(t->cmd);
    free(t);
}