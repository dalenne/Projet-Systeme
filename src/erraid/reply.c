#include "../../include/reply.h"
#include "../../include/request.h"
#include "../../include/task.h"
#include "../../include/recup_tache.h"
#include "../../include/recupTimeExitCode.h"
#include "../../include/replyTimeExitcode.h"
#include "../../include/exec_option_tasks.h"
#include "../../include/run.h"
#include <fcntl.h>
#include <dirent.h>
#include <stddef.h>
#include <unistd.h>
#include <stdio.h>
#include <endian.h>
#include <stdlib.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include <errno.h>
#include "../../include/readWriteExact.h"
#include "../../include/global.h"
#include "../../include/format_tasks.h"
#include <signal.h>

reply reply_new(request request){
    
    reply answer ;
    memset(&answer, 0, sizeof(answer));
    // en fonction de si on peut faire la tâche on donne les valeurs a answer
    uint64_t taskIdbe;
    switch (request.OPCODE)
    {
        case OPCODE_LS :
            char path[256] ; // chemin de la task
            snprintf(path,sizeof(path),"%s/",path_tasks) ;
            
            struct task** tasks = parcoursTasks(path_tasks);
            answer.ANSTYPE = ANSTYPE_OK;
            uint32_t task_count = 0;
            while (tasks[task_count] != NULL) 
            {
                task_count++;
            }
            if (task_count == 0) {
                answer.ANSTYPE = ANSTYPE_OK;
                answer.DATA.ls.NBTASKS = 0;
                answer.DATA.ls.tasks = NULL;
                free(tasks);
                return answer;
            }
            answer.DATA.ls.NBTASKS = task_count;
            answer.DATA.ls.tasks = malloc(sizeof(struct task*) * (task_count + 1));  // +1 pour que ça soit null-terminé
            for (uint32_t i = 0; i < task_count; ++i) {
                answer.DATA.ls.tasks[i] = copy_task(tasks[i]);
            }
            answer.DATA.ls.tasks[task_count] = NULL;  // null-terminé
            // nettoyage
            for (uint32_t i= 0; i < task_count; ++i) {
                free_task(tasks[i]);
            
            }
            free(tasks);
            break;

        case OPCODE_CR :
            answer.ANSTYPE =  ANSTYPE_OK;
            struct task ** Tabtasks = parcoursTasks(path_tasks);
            answer.DATA.cr.TASKID = nbTachesCrees;
            create_task(request, (answer.DATA.cr.TASKID));
            break; 
        case OPCODE_CB :
            answer.ANSTYPE = ANSTYPE_OK;
            parcoursTasks(path_tasks);
            answer.DATA.cb.ANSWER.OK.TASKID = nbTachesCrees;
            if (create_combined_task(request, answer.DATA.cb.ANSWER.OK.TASKID) != 0) {
                answer.ANSTYPE = ANSTYPE_ERR;
                answer.DATA.cb.ANSWER.ERR.ERRCODE = ERRCODE_NF;
            }
            nbTachesCrees++;
            break;
        case OPCODE_RM :
            removeTask(&request, &answer);
            break;
        case OPCODE_TX :
            ansTimeExitCode(&answer,request.OPTION.so.TASKID);
            return answer;
        
            break;
        case OPCODE_SO :
            {
                char path[256] ; // chemin de la task
                taskIdbe = be64toh(request.OPTION.so.TASKID);
                snprintf(path,sizeof(path),"%s/%lu/",path_tasks, taskIdbe) ;
                DIR * dir = opendir(path);
                if (dir == NULL) // task qui n'a pas été trouvé
                {
                    answer.ANSTYPE = ANSTYPE_ERR ;
                    answer.DATA.so.answer.ERR.ERRCODE = ERRCODE_NF ;
                    return answer ;
                }
                closedir(dir) ;
                char path_so[PATH_MAX_LEN];
                snprintf(path_so, sizeof(path_so), "%s/stdout",path);
                int fd = open(path_so, O_RDONLY) ;
                if (fd == -1) // s'il n'existe pas alors jamais exécuter
                {
                    answer.ANSTYPE = ANSTYPE_ERR ;
                    answer.DATA.so.answer.ERR.ERRCODE = ERRCODE_NR ;
                    return answer ;
                }
                // si tout va bien remplir le string du answer
                char buffer[1024];
                ssize_t n = read(fd, buffer, sizeof(buffer));

                string str;
                str.LENGTH = (n > 0) ? n : 0;
                str.DATA = malloc(str.LENGTH);
                if (str.DATA && n > 0) {
                    memcpy(str.DATA, buffer, n);
                }

                answer.DATA.so.answer.OK.OUTPUT = str;
                answer.ANSTYPE = ANSTYPE_OK ;
                
                close(fd) ;
                break ;
            }
        case OPCODE_SE:
            {
                char path[256] ;
                taskIdbe = be64toh(request.OPTION.se.TASKID);
                snprintf(path,sizeof(path),"%s/%lu",path_tasks,taskIdbe) ;
                DIR * dir = opendir(path);
                if (dir == NULL)
                {
                    answer.ANSTYPE = ANSTYPE_ERR ;
                    answer.DATA.se.answer.ERR.ERRCODE = ERRCODE_NF ;
                    return answer ;
                }
                char path_se[PATH_MAX_LEN];
                snprintf(path_se, sizeof(path_se), "%s/stderr",path, request.OPTION.se.TASKID);
                int fd = open(path_se, O_RDONLY) ;
                if (fd == -1)
                {
                    answer.ANSTYPE = ANSTYPE_ERR ;
                    answer.DATA.se.answer.ERR.ERRCODE = ERRCODE_NR ;
                    return answer ;
                }

                char buffer[1024] ;
                ssize_t n = read(fd, buffer, sizeof(buffer));

                string str;
                str.LENGTH = (n > 0) ? n : 0;
                str.DATA = malloc(str.LENGTH);
                if (str.DATA && n > 0) {
                    memcpy(str.DATA, buffer, n);
                }

                answer.DATA.se.answer.OK.OUTPUT = str;
                answer.ANSTYPE = ANSTYPE_OK ;

                close(fd) ;
                break;
            }
        case OPCODE_TM :
            answer.ANSTYPE = ANSTYPE_OK;
            kill(-erraid_gpid, SIGTERM);
            break;

        default:
            answer.ANSTYPE = 0 ; 
            break;
    }
    return answer ;
}

ssize_t write_reply(reply reply, int fd, uint16_t opcode){
    ssize_t total = 0 ;
    ssize_t n ;
    uint16_t htobe16ans = htobe16(reply.ANSTYPE);
    n = write_exact(fd, &htobe16ans, sizeof(uint16_t)) ;
    if (n<=0)
    {
        return -1;
    }
    total = total + n ;

    if (reply.ANSTYPE == ANSTYPE_OK)
    { 
        switch (opcode)
        {
        case OPCODE_SO:
        {
            // pr write le length
            uint32_t len =reply.DATA.so.answer.OK.OUTPUT.LENGTH;
            uint32_t len_be = htobe32(len);

            n = write_exact(fd, &len_be, sizeof(uint32_t));
            if (n<=0)
            {
                return -1;
            }
            total = total + n;

            // pr write le data du string
            n = write_exact(fd, reply.DATA.so.answer.OK.OUTPUT.DATA,len);
            if (n<0)
            {
                return -1;
            }
            total += n;

            break;
        }
        case OPCODE_SE :
        {
            uint32_t len = reply.DATA.se.answer.OK.OUTPUT.LENGTH;
            uint32_t len_be = htobe32(len);

            n = write_exact(fd, &len_be, sizeof(uint32_t));
            if (n<0)
            {
                return -1;
            }
            total = total + n;

            n = write_exact(fd, reply.DATA.se.answer.OK.OUTPUT.DATA,len);
            if (n<0)
            {
                return -1;
            }
            total += n;
            break ;
        }
        case OPCODE_TX:
        {
            uint32_t nbRuns = reply.DATA.tx.answer.OK.NBRUNS;
            uint32_t nbRuns_be = htobe32(reply.DATA.tx.answer.OK.NBRUNS);
            ssize_t r = write_exact(fd, &nbRuns_be, sizeof(uint32_t));
            struct run ** runs = reply.DATA.tx.answer.OK.RUNS;
            for(uint32_t i = 0; runs[i]!=NULL;++i){
                int64_t time = (runs[i])->time;
                ssize_t nwrite = write_exact(fd, &(time), sizeof(int64_t));
                if(nwrite<0){
                    perror("[write_reply] write time ");
                    return -1;
                }
                total+=nwrite;
                nwrite = write_exact(fd, &((runs[i])->exitcode), sizeof(uint16_t));
                if(nwrite<0){
                    perror("[write_reply] write exitcode ");
                    return -1;
                }
                total+=nwrite;
            }
            break;
        }
        case OPCODE_LS:
        {
            uint32_t nbtasks = reply.DATA.ls.NBTASKS; // pas htobe32
            uint32_t nbtasks_be = htobe32(nbtasks);
            n = write_exact(fd, &nbtasks_be, sizeof(uint32_t));
            if (n <= 0) {
                return -1;
            }
            total += n;
            for (uint32_t i = 0; i < nbtasks; ++i) {
                struct task *t = reply.DATA.ls.tasks[i];
                uint64_t taskID_be = htobe64(t->taskID);
                n = write_exact(fd, &taskID_be, sizeof(uint64_t));
                if (n <= 0) {
                    return -1;
                }
                total += n;

                // timing
                uint8_t days = t->time->days;
                uint64_t minutes_be = htobe64(t->time->minutes);
                n= write_exact(fd, &minutes_be, sizeof(uint64_t));
                if (n <= 0) {
                    return -1;
                }
                total += n;
                uint32_t hours_be = htobe32(t->time->hours);
                n= write_exact(fd, &hours_be, sizeof(uint32_t));
                if (n <= 0) {
                    return -1;
                }
                total += n;
                n = write_exact(fd, &days, sizeof(uint8_t));
                if (n <= 0) {
                    return -1;
                }
                total += n;

                //command
                n = write_command(fd, t->cmd);
                if (n < 0) return -1;
                total += n;
            }
            break;
        }
        case OPCODE_TM:
            break;
        case OPCODE_CR:
            uint64_t taskIDBe = htobe64(reply.DATA.cr.TASKID);
            n = write_exact(fd, &taskIDBe, sizeof(taskIDBe));
            if(n<sizeof(taskIDBe)){
                return -1;
            }
            total+=n;
            break;
        case OPCODE_RM:
            break;
        case OPCODE_CB:
            uint64_t taskID_be = htobe64(reply.DATA.cb.ANSWER.OK.TASKID);
            n = write_exact(fd, &taskID_be, sizeof(uint64_t));
            if (n <0) return -1;
            total += n;
            break;
        default:
            break;
        }
    } else if (reply.ANSTYPE == ANSTYPE_ERR) {
        uint16_t htobe16err;
        switch (opcode)
        {
        case OPCODE_SO:
            htobe16err = htobe16(reply.DATA.so.answer.ERR.ERRCODE);
            n = write_exact(fd, &htobe16err, sizeof(uint16_t)) ;
            if (n<=0)
            {
                return -1;
            }
            total = total + n ;
            break;
        case OPCODE_SE :
            htobe16err = htobe16(reply.DATA.se.answer.ERR.ERRCODE);
            n = write_exact(fd, &htobe16err, sizeof(uint16_t)) ;
            if (n<=0)
            {
                return -1;
            }
            total = total + n ;
            break ;
        case OPCODE_TX:
            htobe16err = htobe16(reply.DATA.tx.answer.ERR.ERRCODE);
            n = write_exact(fd, &htobe16err, sizeof(uint16_t)) ;
            if (n<=0)
            {
                return -1;
            }
            total = total + n ;
            break ;
        case OPCODE_RM:
            htobe16err = htobe16(reply.DATA.rm.ERRCODE);
            n = write_exact(fd, &htobe16err, sizeof(uint16_t)) ;
            if (n<=0)
            {
                return -1;
            }
            total = total + n ;
            break ;
        case OPCODE_CB:
            uint16_t err_be = htobe16(reply.DATA.cb.ANSWER.ERR.ERRCODE);
            n = write_exact(fd, &err_be, sizeof(uint16_t));
            if (n<0) return -1;
            total += n;
            break;
        default:
            break;
        }
    } else {
        write(STDERR_FILENO,"ANSTYPE = O \n",13) ;
    }
    
    return total ;
}

ssize_t read_reply(reply * reply, int fd, uint16_t opcode){
    ssize_t total = 0;
    ssize_t n ;
    uint16_t anstype;

    n = read_exact(fd, &anstype, sizeof(uint16_t));
    reply->ANSTYPE = be16toh(anstype);
    if (n == -1 || n ==0) {
        if(errno == EAGAIN || n==0 ||errno == EWOULDBLOCK) {
            return 0;} // rien à lire pour le moment
        return -1;
    }
    if (n!= sizeof(uint16_t))
    {
        return -1 ;
    }
    total = total + n ;

    if (reply->ANSTYPE == ANSTYPE_OK)
    {
        switch (opcode)
        {
        case OPCODE_SO:
        {
            // lire la longueur
            uint32_t len;
            n = read_exact(fd, &len, sizeof(uint32_t)); 
            len = be32toh(len);
            if(errno == EAGAIN){
                return 0;
            }
            if (n<0)
            {
                return -1;
            }
            reply->DATA.so.answer.OK.OUTPUT.LENGTH = len;
            total = total + n;

            // lire les données
            reply->DATA.so.answer.OK.OUTPUT.DATA = malloc(len);
           
            n = read_exact(fd, reply->DATA.so.answer.OK.OUTPUT.DATA, len);
            
            if(errno == EAGAIN){
                return 0;
            }

            if (n<0)
            {
                return -1;
            }
            total += n;
            break;
        }
        case OPCODE_SE :
        {
            uint32_t len;

            n = read_exact(fd, &len, sizeof(uint32_t)); 
            len = be32toh(len);
            if(errno == EAGAIN){
                return 0;
            }

            if (n<0)
            {
                return -1;
            }
            reply->DATA.se.answer.OK.OUTPUT.LENGTH = len;
            total = total + n;

            reply->DATA.se.answer.OK.OUTPUT.DATA = malloc(len);
            n = read_exact(fd, reply->DATA.se.answer.OK.OUTPUT.DATA, len);
            if(errno == EAGAIN){
                return 0;
            }

            if (n<0)
            {
                return -1;
            }
            total += n;
            break;
        }
        case OPCODE_TX:
        {
            int rep = replyTimeExitcode(fd, reply);
            if(rep<0){
                return -1;
            }
            total+=rep;
            break;
        }
        case OPCODE_LS:
        {
            uint32_t nbtasks_be;
            n = read_exact(fd, &nbtasks_be, sizeof(uint32_t));
            if (n <= 0 ) return -1;
            uint32_t nbtasks = be32toh(nbtasks_be);
            reply->DATA.ls.NBTASKS = nbtasks;

            reply->DATA.ls.tasks = malloc(sizeof(struct task*) * nbtasks);
            for (uint32_t i = 0; i < nbtasks; ++i) {
                int bytes;
                reply->DATA.ls.tasks[i] = read_task(fd, &bytes);
                if (!reply->DATA.ls.tasks[i]) return -1;
            }
            
            break;
        }
        case OPCODE_CR:
            uint64_t taskIDBe;
            n = read_exact(fd, &taskIDBe, sizeof(uint64_t));
            if(n<sizeof(uint64_t)){
                return -1;
            }
            total+=n;
            reply->DATA.cr.TASKID = be64toh(taskIDBe);
        case OPCODE_TM:
            break;
        case OPCODE_RM:
            break;
        case OPCODE_CB:
            uint64_t taskID_be;
            n = read_exact(fd, &taskID_be, sizeof(uint64_t));
            if (n < 0) return -1;
            total += n;
            reply->DATA.cb.ANSWER.OK.TASKID = be64toh(taskID_be);
            break;
        default:
            break;
        }
    } else if (reply->ANSTYPE == ANSTYPE_ERR) {
        switch (opcode)
        {
        case OPCODE_SO:
            n = read_exact(fd, &reply->DATA.so.answer.ERR.ERRCODE, sizeof(uint16_t)) ;
            if(errno == EAGAIN){
                return 0;
            }
            
            if (n<0)
            {
                return -1;
            }
            total = total + n ;
            break;
        case OPCODE_SE :
            n = read_exact(fd, &reply->DATA.se.answer.ERR.ERRCODE, sizeof(uint16_t)) ;
            if(errno == EAGAIN){
                return 0;
            }
            if (n<0)
            {
                return -1;
            }
            total = total + n ;
            break;
        case OPCODE_TX:
        {
            int rep = replyTimeExitcode(fd, reply);
            if(rep<0){
                return -1;
            }
            total+=rep;
            break;
        }
        case OPCODE_RM:
            n = read_exact(fd, &reply->DATA.rm.ERRCODE, sizeof(uint16_t)) ;
            if(errno == EAGAIN){
                return 0;
            }
            if (n<0)
            {
                return -1;
            }
            total = total + n ;
            break;
        case OPCODE_CB:
            uint16_t err_be;
            n = read_exact(fd, &err_be, sizeof(uint16_t));
            if (n<0) return -1;
            total += n;
            reply->DATA.cb.ANSWER.ERR.ERRCODE = be16toh(err_be);
            break;
        default:
            break;
        }
    } else {
        write(STDERR_FILENO,"ANSTYPE = O \n",13) ;
    }
    
    return total ;
}

void freestring(reply reply, uint16_t opcode){
    switch (opcode)
    {
    case OPCODE_SO:
        if (reply.ANSTYPE == ANSTYPE_OK && reply.DATA.so.answer.OK.OUTPUT.DATA != NULL)
        {
            free(reply.DATA.so.answer.OK.OUTPUT.DATA);
        }
        break;

    case OPCODE_SE:
        if (reply.ANSTYPE == ANSTYPE_OK && reply.DATA.se.answer.OK.OUTPUT.DATA != NULL)
        {
            free(reply.DATA.se.answer.OK.OUTPUT.DATA);
        }
        break;
    case OPCODE_TX:
    {
        if (reply.ANSTYPE == ANSTYPE_OK && reply.DATA.tx.answer.OK.RUNS != NULL)
        {
            for(size_t i = 0; reply.DATA.tx.answer.OK.RUNS[i]!=NULL;++i ){
                free(reply.DATA.tx.answer.OK.RUNS[i]);
            }
            free(reply.DATA.tx.answer.OK.RUNS);
        }
    }
    default:
        break;
    }
}