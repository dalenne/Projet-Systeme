#include "../../include/global.h"
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <sys/types.h> 
#include <errno.h>
#include <sys/stat.h>
#include <string.h>


volatile sig_atomic_t continuer_erraid = 1;
volatile sig_atomic_t isPipePathChanged = 0;
volatile sig_atomic_t isPipeUpdated = 0;
volatile sig_atomic_t erraidPid = 0;
volatile sig_atomic_t tadmorPid=0;
pid_t erraid_gpid = 0;

uint64_t nbTachesCrees = 0;
char path_arborescence[PATH_MAX_LEN] = "";
char path_tasks[PATH_MAX_LEN] = "";
char path_pipes[PATH_MAX_LEN] = "";
char REQUEST_PATH[PATH_MAX_LEN] = "";
char REPLY_PATH[PATH_MAX_LEN] = "";

void init_globalpath() {
    const char *user = getenv("USER");
    if (!user){
        user = "unknown";
    }

    memset(path_arborescence, 0, PATH_MAX_LEN);
    snprintf(path_arborescence, PATH_MAX_LEN, "/tmp/%s/erraid", user);

    char user_dir[PATH_MAX_LEN] ;
    snprintf(user_dir, PATH_MAX_LEN, "/tmp/%s", user);
    if (mkdir(user_dir, 0755) == -1 && errno != EEXIST) { 
        perror("mkdir user_dir"); 
        exit(1); 
    }

    if (mkdir(path_arborescence, 0755) == -1 && errno != EEXIST) { 
        perror("mkdir erraid"); 
        exit(1); 
    }

    snprintf(path_pipes, PATH_MAX_LEN, "%s/pipes", path_arborescence); 
    if (mkdir(path_pipes, 0755) == -1 && errno != EEXIST) { 
        perror("mkdir pipes"); 
        exit(1); 
    }
    snprintf(path_tasks, PATH_MAX_LEN, "%s/tasks", path_arborescence);

    snprintf(REQUEST_PATH, PATH_MAX_LEN,"%s/erraid-request-pipe", path_pipes);
    snprintf(REPLY_PATH, PATH_MAX_LEN,"%s/erraid-reply-pipe", path_pipes);
    if (mkdir(path_tasks, 0755) == -1 && errno != EEXIST) { 
        perror("mkdir tasks/"); 
        exit(1); 
    }
}

void update_arborescence(char *optarg) {
    snprintf(path_arborescence, PATH_MAX_LEN, "%s", optarg);

    // path_pipes = path_arborescence + "/pipes"
    snprintf(path_pipes, PATH_MAX_LEN, "%s/pipes", path_arborescence);
    snprintf(path_tasks, PATH_MAX_LEN, "%s/tasks", path_arborescence);
    snprintf(REQUEST_PATH, PATH_MAX_LEN, "%s/erraid-request-pipe", path_pipes);
    snprintf(REPLY_PATH, PATH_MAX_LEN, "%s/erraid-reply-pipe", path_pipes);
}

void update_pipespath(char * optarg){
    // pr le cas où y'a -P
    snprintf(path_pipes,PATH_MAX_LEN,"%s/pipes/",optarg) ;
    snprintf(REQUEST_PATH, PATH_MAX_LEN, "%serraid-request-pipe", path_pipes); 
    snprintf(REPLY_PATH,PATH_MAX_LEN, "%serraid-reply-pipe",path_pipes);
}


void update_nbTachesCrees(uint64_t nb){
    if(nb>nbTachesCrees){
        nbTachesCrees = nb;
    }
    
}
