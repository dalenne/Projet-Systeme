
#include "../../include/exec_option.h"
#include "../../include/format_tasks.h"
#include "../../include/recup_tache.h"
#include "../../include/task.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

char *option_ls(const reply *r) {
    if (!r || r->ANSTYPE != ANSTYPE_OK) {
        return NULL;
    }
    uint32_t n = r->DATA.ls.NBTASKS;
    if (n == 0) {
        return strdup(""); // Retourne une chaîne vide allouée si aucune tâche
    }
    struct task **tasks = r->DATA.ls.tasks;
    // On garde ton estimation large de 5ko par tâche
    size_t bufsize = (size_t)n * 5120 + 1;
    char *out = malloc(bufsize);
    if (!out) return NULL;
    char *current = out; // Pointeur pour savoir où on en est dans 'out'
    size_t remaining = bufsize;
    for (uint32_t i = 0; i < n; ++i) {
        if (!tasks[i]) continue;
        char line[5120]; 
        format_task_line(tasks[i], line, sizeof(line));
        // On écrit directement dans 'out' à la position 'current'
        int written = snprintf(current, remaining, "%s\n", line);
        if (written > 0 && (size_t)written < remaining) {
            current += written;
            remaining -= written;
        }
    }
    return out;
}

void exec_option(reply reply, uint16_t opcode){

    switch (opcode)
    {
    case OPCODE_SO:
    
        if (reply.ANSTYPE == ANSTYPE_OK)
        {
            write(STDOUT_FILENO,reply.DATA.so.answer.OK.OUTPUT.DATA,reply.DATA.so.answer.OK.OUTPUT.LENGTH) ;
        } else if (reply.ANSTYPE == ANSTYPE_ERR){
            if (reply.DATA.so.answer.ERR.ERRCODE == ERRCODE_NF)
            {
                write(STDERR_FILENO,"La tâche n'a pas été trouvé\n",32) ;
            } else if (reply.DATA.so.answer.ERR.ERRCODE == ERRCODE_NR) {
                write(STDERR_FILENO,"La tâche n'a jamais été exécuté\n",37) ;
            }
        }

        break;
    case OPCODE_SE :
        if (reply.ANSTYPE == ANSTYPE_OK)
        {
            
            write(STDOUT_FILENO,reply.DATA.se.answer.OK.OUTPUT.DATA,reply.DATA.se.answer.OK.OUTPUT.LENGTH) ;
        } else if (reply.ANSTYPE == ANSTYPE_ERR){
            if (reply.DATA.se.answer.ERR.ERRCODE == ERRCODE_NF)
            {
                write(STDERR_FILENO,"La tâche n'a pas été trouvé\n",32) ;
            } else if (reply.DATA.se.answer.ERR.ERRCODE == ERRCODE_NR) {
                write(STDERR_FILENO,"La tâche n'a jamais été exécuté\n",37) ;
            }
        }
        break ;
        case OPCODE_TX:
            if(reply.ANSTYPE == ANSTYPE_ERR){
                write(STDERR_FILENO,"La tâche n'a pas été trouvé\n",32) ;
            }
            else if(reply.ANSTYPE == ANSTYPE_OK){
                for(size_t i = 0; i< reply.DATA.tx.answer.OK.NBRUNS; ++i){
                    int64_t time = reply.DATA.tx.answer.OK.RUNS[i]->time;
                    uint16_t exitcode = reply.DATA.tx.answer.OK.RUNS[i]->exitcode;;

                    //char buffer[512];
                    time_t t = (time_t) time;

                    struct tm *tm = localtime(&t);
                    if(tm==NULL){
                        perror("localtime ");
                        return;
                    }
                    char buffer[256];
                    int len = snprintf(buffer, sizeof(buffer),"%04d-%02d-%02d %02d:%02d:%02d %d\n",tm->tm_year + 1900,tm->tm_mon + 1,tm->tm_mday,tm->tm_hour,tm->tm_min,tm->tm_sec,exitcode);
                    write(STDOUT_FILENO, &buffer, len );
                }
            } 
            break;
        case OPCODE_LS:
            if (reply.ANSTYPE == ANSTYPE_OK) {  // normalement ça peut être que ça
                char *result = option_ls(&reply);
                if (result) {
                    write(STDOUT_FILENO, result, strlen(result));
                    free(result);
                }

                
            }
            break;
            case OPCODE_CR:
                if (reply.ANSTYPE == ANSTYPE_OK) {  // pas d'autres possibilités mais au cas où
                    char buffer[256];
                    int longueur = snprintf(buffer, sizeof(buffer),"%lu\n",reply.DATA.cr.TASKID);
                    write(STDOUT_FILENO, &(buffer), longueur);
                }
                break;
            case OPCODE_RM:
                if(reply.ANSTYPE == ANSTYPE_ERR){
                   
                    write(STDOUT_FILENO,"La tâche n'a pas été trouvé\n",32);
                }
        case OPCODE_CB:
            if (reply.ANSTYPE == ANSTYPE_OK) {
                char buffer[256];
                int longueur = snprintf(buffer, sizeof(buffer), "%lu\n", reply.DATA.cb.ANSWER.OK.TASKID);
                write(STDOUT_FILENO, buffer, longueur);
            } else if (reply.ANSTYPE = ANSTYPE_ERR) {
                if (reply.DATA.cb.ANSWER.ERR.ERRCODE == ERRCODE_NF) {
                    write(STDERR_FILENO, "Une ou plusieurs tâches n'ont pas été trouvées pour la combinaison\n", 69);
                } else {
                    write(STDERR_FILENO, "Erreur lors de la création de la tâche combinée\n", 49);
                }
            }
            break;
        default: 
            break;
        }
    }
