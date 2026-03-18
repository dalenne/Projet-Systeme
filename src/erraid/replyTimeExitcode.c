#include "../../include/run.h"
#include "../../include/recupTimeExitCode.h"
#include "../../include/readWriteExact.h"
#include "../../include/reply.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <endian.h>
#include <unistd.h>
#include <string.h>
#include <time.h>



char* comprendreRep(uint16_t rep){
    char* reponse = malloc(3);
reponse[0] = rep >> 8;
reponse[1] = rep & 0xFF;
reponse[2] = '\0';

    return reponse;
}

int replyTimeExitcode(int fd, reply *rep){
    ssize_t tot = 0;
    ssize_t nread;
    switch (rep->ANSTYPE){
        case ANSTYPE_ERR:
            nread = read_exact(fd, &(rep->DATA.tx.answer.ERR.ERRCODE), sizeof(uint16_t));
            if(nread<0){
                return -1;
            }
            return tot+nread;
        case ANSTYPE_OK:
            nread = read_exact(fd, &(rep->DATA.tx.answer.OK.NBRUNS), sizeof(uint32_t));
            rep->DATA.tx.answer.OK.NBRUNS = be32toh(rep->DATA.tx.answer.OK.NBRUNS);

            if(nread<0){
                return -1;
            }
            tot+=nread;
            struct run ** runs = calloc((1+rep->DATA.tx.answer.OK.NBRUNS),sizeof(struct run*));
            
            for(size_t i = 0; i<rep->DATA.tx.answer.OK.NBRUNS;++i){
                int64_t time;
                uint16_t exitcode;
                nread = read_exact(fd, &time, sizeof(int64_t));
                if(nread<0){
                    return -1;
                }
                tot+=nread;
                nread = read_exact(fd, &exitcode, sizeof(uint16_t));
                tot+=nread;
                time = be64toh(time);
                exitcode = be16toh(exitcode);
                struct run *r = new_run(time, exitcode);
                runs[i] = r;
            }
            runs[rep->DATA.tx.answer.OK.NBRUNS] = NULL;
            rep->DATA.tx.answer.OK.RUNS = runs;
            return tot;
        default:
            break;
    }
}

