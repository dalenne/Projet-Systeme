#ifndef GLOBAL_H
#define GLOBAL_H
#define PATH_MAX_LEN 512
#include <signal.h>
#include <stdint.h>

extern volatile sig_atomic_t continuer_erraid;
extern volatile sig_atomic_t isPipePathChanged ;
extern volatile sig_atomic_t isPipeUpdated ;
extern volatile sig_atomic_t erraidPid;
extern volatile sig_atomic_t tadmorPid;

extern pid_t erraid_gpid;

extern uint64_t nbTachesCrees;
extern char path_arborescence[512];
extern char path_tasks[512];
extern char path_pipes[512] ;
extern char REQUEST_PATH[512] ;
extern char REPLY_PATH[512] ;


void init_globalpath() ;
void update_arborescence(char * optarg) ;
void update_pipespath(char * optarg) ;
void update_nbTachesCrees(uint64_t nb);
#endif
