#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <inttypes.h>
#include <errno.h>
#include <endian.h>
#include "../../include/reply.h"
#include "../../include/request.h"
#include "../../include/exec_option.h"
#include "../../include/create.h"
#include "../../include/global.h"
#include <linux/limits.h>
#include <bits/getopt_core.h>
#include <dirent.h>

void open_currentpipespath() {
    if (mkdir(path_pipes, 0755) == -1) {
        if (errno != EEXIST) {
            perror("mkdir pipes_dir");
            exit(EXIT_FAILURE);
        }
    }

    struct stat status;
    if(mkfifo(REQUEST_PATH, 0622) == -1  && errno != EEXIST) {
        perror("[tadmor] mkfifo");
        exit(1);
    }

    if(chmod(REQUEST_PATH, 0622)==-1){
        perror("[tadmor] chmod");
        exit(1);
    }

    // vérif
    if (stat(REQUEST_PATH, &status) == -1) {
        perror("stat");
        exit(1);
    }
    if (S_ISFIFO(status.st_mode) == 0)  {
        exit(1);
    }
}

void pipeUpdated(int sig){
    (void)sig;
    fprintf(stderr, "cc pipeUpdated\n");
    isPipeUpdated=1;
}

void close_currentpipespath() {
    int fd = open("pathrequest.txt", O_RDONLY);
    if (fd < 0) {
        perror("open");
        return;
    }

    char buff[512];
    ssize_t n = read(fd, buff, sizeof(buff));
    close(fd);

    if (n <= 0) {
        perror("read");
        return;
    }

    struct stat st;
    if (stat(buff, &st) == 0 && S_ISFIFO(st.st_mode)) {
        unlink(buff);
    }

    fd = open("pathreply.txt", O_RDONLY);
    if (fd < 0) {
        perror("open");
        return;
    }

    char buf[512];
    n = read(fd, buf, sizeof(buf));
    close(fd);

    if (n <= 0) {
        perror("read");
        return;
    }

    struct stat stt;
    if (stat(buf, &stt) == 0 && S_ISFIFO(stt.st_mode)) {
        unlink(buf);
    }

    fd = open("pathpipes.txt",O_RDONLY | O_CREAT, 0666) ;
    if (fd < 0)
    {
        perror("open");
        return ;
    }

    char bufff[512];
    n = read(fd, bufff, sizeof(bufff) - 1);
    if (n < 0) {
        perror("read");
        close(fd);
        return;
    }
    bufff[n] = '\0';
    bufff[strcspn(bufff, "\n")] = '\0';

    snprintf(path_pipes, sizeof(path_pipes), "%s", bufff);


    DIR *dir = opendir(path_pipes);
    if (!dir) {
        perror("opendir");
        return;
    }

    closedir(dir);

    if (rmdir(path_pipes) == -1) {
        perror("rmdir");
    }

}

int main(int argc, char *argv[])
{
    
    tadmorPid = getpid();
    request buff ; // la requête qu'on veut communiquer
    memset(&buff, 0, sizeof(request));
    int opt;
    //Pour create
    int isC = 0;
    uint64_t minutes=0;
    uint32_t hours=0;
    uint8_t days=0; 
    int no_timing = 0;
    while((opt = getopt(argc, argv,"r:lqo:e:x:cm:H:d:r:spP:in" ))!=-1){
        switch(opt){
            case 'i' :
                buff.OPCODE = OPCODE_CB;
                buff.OPTION.cb.TYPE = IF_OCTET;
                break ;
            case 's' :
                buff.OPCODE = OPCODE_CB;
                buff.OPTION.cb.TYPE = SQ_OCTET;
                break;
            case 'l':
                buff.OPCODE = OPCODE_LS;
                break;
            case 'q':
                buff.OPCODE = OPCODE_TM;
                break;
            case 'o':
                buff.OPCODE = OPCODE_SO;
                buff.OPTION.so.TASKID = strtoull(optarg, NULL, 10);
                break;
            case 'e':
                buff.OPCODE = OPCODE_SE;
                buff.OPTION.se.TASKID = strtoull(optarg, NULL, 10);
                break;
            case 'x':
                buff.OPCODE = OPCODE_TX;
                buff.OPTION.tx.TASKID = strtoull(optarg, NULL, 10);
                break;
            case 'r' :
                buff.OPCODE = OPCODE_RM;
                buff.OPTION.rm.TASKID = strtoull(optarg, NULL, 10);
                break ;
            case 'c':
                isC = 1;
                buff.OPCODE = OPCODE_CR;
                break;
            case 'm':
                    char *s = strdup(optarg); // duplique la chaîne pour strtok
                    char *tok = strtok(s, ",");
                     while (tok != NULL) {
                        unsigned long m = strtoul(tok, NULL, 10);
                        if (m < 60) { // vérifier les bornes
                            minutes |= (uint64_t)1 << m;
                        }
                        tok = strtok(NULL, ",");
                    }
                    free(s);
                break;
            case 'H':
                char *sh = strdup(optarg); // duplique la chaîne pour strtok
                char *tokh = strtok(sh, ",");
                while (tokh != NULL) {
                    unsigned long h = strtoul(tokh, NULL, 10);
                    if (h < 24) {
                    hours |= (uint32_t)1 << h;}
                    tokh = strtok(NULL, ",");                    
                }
                free(sh);
                break;
            case 'd':
                char *sd = strdup(optarg); // duplique la chaîne pour strtok
                char *tokd = strtok(sd, ",");
                while (tokd != NULL) {
                    unsigned long d = strtoul(tokd, NULL, 10);
                    if (d < 7) { // si tu veux que 1..7
                        days |= (uint8_t)1 << d;
                    }
                    tokd = strtok(NULL, ",");
                }
                free(sd);
                break;
            case 'p':
                buff.OPCODE = OPCODE_CB;
                buff.OPTION.cb.TYPE = PL_OCTET;
                break;
            case 'P':
                struct sigaction pipeUpdate;
                kill(erraidPid, SIGUSR1);
                memset(&pipeUpdate, 0, sizeof(struct sigaction));
                pipeUpdate.sa_handler = pipeUpdated;
                sigaction(SIGUSR2, &pipeUpdate, NULL);
                close_currentpipespath() ;
                update_pipespath(optarg);
                int fd = open("pathrequest.txt", O_WRONLY | O_CREAT | O_TRUNC, 0622);
                if (fd < 0) {
                    perror("open paths.txt");
                    exit(1);
                }

                write(fd, REQUEST_PATH, strlen(REQUEST_PATH));

                fd = open("pathreply.txt", O_WRONLY | O_CREAT | O_TRUNC, 0622);
                if (fd < 0) {
                    perror("open paths.txt");
                    exit(1);
                }
                write(fd, REPLY_PATH, strlen(REPLY_PATH));
                open_currentpipespath() ;
                close(fd);
                break ;
            case 'n' :
                no_timing = 1;
                break ;
            default:
                buff.OPCODE = 0; 
                break;
        }
    }
    if(isC){
        timing *time = NULL;
        if (!no_timing)
        {
            time = malloc(sizeof(timing)) ;
            if(minutes){
                time->minutes = minutes;
            }
            else{
                time->minutes = (1ULL << 60) - 1;
            }
            if(hours){
                time->hours = hours;
            }
            else{
                time->hours = (1ULL << 24) - 1;
            }
            if(days){
                time->days = days;
            }
            else{
                time->days = (1ULL << 7) - 1;
            }
            buff.OPTION.cr.TIMING = *time;
        }
        arguments arg = argForCreate(argc, argv, optind);
        buff.OPTION.cr.ARGUMENTS = arg;
    }

    if (buff.OPCODE == OPCODE_CB) {
        timing *time = NULL;

        if (!no_timing)
        {
            time = malloc(sizeof(timing)) ;
            time->minutes = (minutes != 0) ? minutes : ((1ULL << 60) - 1);
            time->hours = (hours != 0) ? hours : ((1ULL << 24) - 1);
            time->days = days ? days : (1ULL << 7) - 1;
            buff.OPTION.cb.TIMING = *time;
        }

        int nb_to_combine = argc - optind;

        if (buff.OPTION.cb.TYPE == IF_OCTET)
        {
            if (nb_to_combine > 1 && nb_to_combine < 4)
            {
                buff.OPTION.cb.NBTASKS = (uint32_t) nb_to_combine ;
                buff.OPTION.cb.TASKID = malloc(sizeof(uint64_t )*nb_to_combine) ;
                for (size_t i = 0; i < nb_to_combine; i++)
                {
                    buff.OPTION.cb.TASKID[i] = strtoull(argv[optind + i],NULL,10) ;
                }
            } else {
                fprintf(stderr, "Erreur : L'option -i nécessite au moins deux ID de tâche et au maximum trois\n");
                exit(1);
            }
            
        }
        
        if (nb_to_combine > 1) {
            buff.OPTION.cb.NBTASKS = (uint32_t) nb_to_combine;
            buff.OPTION.cb.TASKID = malloc(sizeof(uint64_t) * nb_to_combine);
            for (int i = 0; i < nb_to_combine; ++i) {
                buff.OPTION.cb.TASKID[i] = strtoull(argv[optind + i], NULL, 10);
            }
        } else {
            fprintf(stderr, "Erreur : L'option -s nécessite au moins deux ID de tâche\n");
            exit(1);
        }
    }

    if (buff.OPCODE == 0) {
        exit(1);
    }
    /*if (REQUEST_PATH[0]== '\0')
    {*/

        int fd = open("pathrequest.txt", O_RDONLY);
        if (fd < 0) {
            perror("open paths.txt");
            exit(1);
        }
        char buf[512];
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n < 0) {
            perror("read paths.txt");
            close(fd);
            exit(1);
        }
        buf[n] = '\0';
        buf[strcspn(buf, "\n")] = '\0';

        snprintf(REQUEST_PATH, sizeof(REQUEST_PATH), "%s", buf);


        fd = open("pathreply.txt", O_RDONLY);
        if (fd < 0) {
            perror("open paths.txt");
            exit(1);
        }

        char bufff[512];
        n = read(fd, bufff, sizeof(bufff) - 1);
        if (n < 0) {
            perror("read paths.txt");
            close(fd);
            exit(1);
        }
        bufff[n] = '\0';
        bufff[strcspn(bufff, "\n")] = '\0';

        snprintf(REPLY_PATH, sizeof(REPLY_PATH), "%s", bufff);

    
    //}
    // communication par tube (code du cours)
    // les tubes
    int fd_req, fd_rep ;
    ssize_t nb_lus ;
    reply reply ; // la reply qu'on va read
    
    fd_req = open(REQUEST_PATH, O_WRONLY);
    if (fd_req == -1) {
        perror("open req");
        exit(1);
    }

    // création du tube de réponse 
    if (mkfifo(REPLY_PATH, 0622) == -1 && errno != EEXIST) {
        perror("mkfifo reply");
        close(fd_req);
        exit(1);
    }

    // envoi de la requête
    if (write_request(buff,fd_req) == -1 && errno != EEXIST) {
        perror("write");
        close(fd_req);
        exit(1);
    }
    close(fd_req);
    
    // ouverture du tube de réponse (créer du côté erraid)
    fd_rep = open(REPLY_PATH, O_RDONLY);
    if (fd_rep == -1) {
        perror("open rep");
        exit(1);
    }

    // lecture de la réponse 
    while ((nb_lus = read_reply(&reply, fd_rep, buff.OPCODE)) == 0) {
        usleep(1000); // 1 ms
    }

    if ( nb_lus == -1 ) {
        perror("read reply");
        close(fd_rep);
        exit(1);
    }
    
    exec_option(reply, buff.OPCODE) ;

    freestring(reply,buff.OPCODE) ;

    /* fermeture et suppression du tube de réponse  */ 
    close(fd_rep);
    // fermeture du tube de requête 
    unlink(REPLY_PATH);

    exit(0);
    return 0;

}


