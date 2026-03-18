#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <inttypes.h>
#include <dirent.h>
#include <errno.h>
#include <endian.h>
#include "../../include/reply.h"
#include "../../include/run.h"
#include "../../include/erraid.h"
#include "../../include/global.h"


//Fonction qui prend un char de taille 2 (car uint16_t sur 2 octets) et renvoie
//sa version en uint16_t
uint16_t ecrireRep(const char c[2]){
    return (uint16_t)((uint8_t)c[0] << 8 | (uint8_t)c[1]);
}


//renvoie le nombre de taches (donc NBRUNS dans le protocole) si tout va bien et -1 si erreur
int32_t recupTimeExitcode(struct run ***r, uint64_t taskId){
    char path[256];
    snprintf(path, sizeof(path),"%s/%lu",path_tasks, taskId);
    *r = malloc(sizeof(struct run*));
    
    DIR * fd =  opendir(path);

    if(fd==NULL){
        return -1;
    }
    char path_te[256];
    snprintf(path_te, sizeof(path_te), "%s/times-exitcodes", path);
    int fd_times_exitcodes = open(path_te, O_RDONLY);

    int32_t nbRuns = 0;

    if(fd_times_exitcodes<0){
        return (int32_t)0;
    }
    ssize_t nread_time = 0;
    ssize_t nread_exitcode=0;
    do{
        int64_t timebe64;
        uint16_t exitcodebe16;
        nread_time = read(fd_times_exitcodes, &timebe64, sizeof(int64_t));
        nread_exitcode = read(fd_times_exitcodes, &exitcodebe16, sizeof(uint16_t));
        if(nread_time>0 && nread_exitcode>0){

                int64_t time = timebe64;
                uint16_t exitcode = exitcodebe16;
              
                struct run *run = new_run(time, exitcode);
                size_t taille = sizeof(struct run*) * (nbRuns + 1);
                *r = realloc(*r, taille);
                (*r)[nbRuns] = run;
                ++nbRuns;
        }
        else{
            break;
        }

    }while(nread_time>0 && nread_exitcode>0);
    *r = realloc(*r, sizeof(struct run*) * (nbRuns + 1));
    (*r)[nbRuns] = NULL;

    return nbRuns;
} 

//fd : descripteur envoyé par le client pour communiquer (via un tube ? à voir)
// taskId le num d'id de la tache
void ansTimeExitCode(reply *rep, uint64_t taskId){
    uint16_t ansType;
    ssize_t nwrite;
    struct run ** runs;
    uint64_t taskIdbe = be64toh(taskId);
    int32_t nbRs = recupTimeExitcode(&runs, taskIdbe);

    if(nbRs<0){
        //On écrit dans le type reply prévu à cet effet
        (*rep).ANSTYPE = ANSTYPE_ERR;
        (*rep).DATA.tx.answer.ERR.ERRCODE = ERRCODE_NF ;
        return;
    }
    uint32_t nbRuns = (uint32_t)nbRs;
    (*rep).ANSTYPE = ANSTYPE_OK;
    
    (*rep).DATA.tx.answer.OK.NBRUNS = nbRuns;
    (*rep).DATA.tx.answer.OK.RUNS = runs;
    /*for(uint i = 0; runs[i]!=NULL;++i){
        int64_t time = runs[i]->time;
        nwrite = write(fd, &(time), sizeof(int64_t));
        if(nwrite<0){
            perror("write time : ");
            return;
        }
        nwrite = write(fd, &(runs[i]->exitcode), sizeof(uint16_t));
        if(nwrite<0){
            perror("write exitcode : ");
            return;
        }
    }*/

}

