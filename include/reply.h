#ifndef REPLY_H
#define REPLY_H

#include <stdint.h>
#include "request.h"
#include "reply.h"
#include "task.h"
#include "run.h"

#define ANSTYPE_OK 0x4f4b
#define ANSTYPE_ERR 0x4552

#define ERRCODE_NF 0x4e46  // id de tâche qui n'a pas été trouvé
#define ERRCODE_NR 0x4e52 // tâche qui n'a jamais été exécuté

typedef struct task_ls {
    uint64_t TASKID;
    timing TIMING;
    command COMMAND;
} task_ls;

typedef struct reply
{
    uint16_t ANSTYPE ;
    union DATA
    {
        struct 
        {
            uint32_t NBTASKS ;
            struct task **tasks;
        }ls;
        struct 
        {
            uint64_t TASKID ;
        }cr;
        struct 
        {
            union 
            {
                struct
                {
                    uint64_t TASKID ;
                }OK;
                struct
                {
                    uint16_t ERRCODE ; // attention une seule valeur possible
                }ERR;
                
            }ANSWER;
            
        }cb;
        
        struct 
        {
            uint16_t ERRCODE ; // attention une seule valeur possible
        } rm ;

        struct 
        {
            union 
            {
                struct
                {
                    uint32_t NBRUNS ;
                    struct run ** RUNS;
                    // à compléter (+ struct de run)
                } OK ;
                struct 
                {
                    uint16_t ERRCODE; // attention une seule valeur possible
                } ERR;
                
                
            }answer;
        }tx;

        struct 
        {
            union 
            {
                struct 
                {
                    string OUTPUT ;
                }OK;

                struct 
                {
                    uint16_t ERRCODE ;
                }ERR;  
            }answer;
        }so,se;
        
    }DATA;    
}reply;

reply reply_new(request r) ;
struct task merge_commands_to_si(struct task *t);
ssize_t write_reply(reply reply, int fd, uint16_t opcode) ;
ssize_t read_reply(reply * reply, int fd, uint16_t opcode) ;
void freestring(reply reply, uint16_t opcode) ;

#endif 