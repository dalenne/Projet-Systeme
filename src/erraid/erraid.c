#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <errno.h>
#include <fcntl.h>
#include "../../include/recup_tache.h"
#include "../../include/format_tasks.h"
#include "../../include/exec_option_tasks.h"
#include "../../include/exec_task.h"
#include "../../include/task.h"
#include "../../include/request.h"
#include "../../include/reply.h"
#include "../../include/global.h"
#include <limits.h>
#include <string.h>
#include <signal.h>
#include <bits/getopt_core.h>
#include <linux/limits.h>
#include <dirent.h>




void arret_erraid(int sig) {
    (void)sig;
    continuer_erraid = 0;
}

void pipeChanged(int sig){
    (void)sig;
    isPipePathChanged =1;
}

int isForeground = 0;
void demonize(pid_t pid){
    if (setsid() < 0) {
        perror("setsid");
        exit(-1);
    }

    pid = fork() ;
    if (pid < 0){
        perror("fork") ;
        exit(-1) ;
    } 
    else if (pid > 0 ){
        exit(0) ;
    }
}

int verif_pipespath() {
    int fd = open("pathrequest.txt", O_RDONLY | __O_CLOEXEC);
    if (fd < 0) {
        return 0;
    }

    char buff[512];
    ssize_t n = read(fd, buff, sizeof(buff) - 1);
    close(fd);

    if (n <= 0) {
        return 0;
    }
    buff[n] = '\0';
    buff[strcspn(buff, "\n")] = '\0';   // enlève un éventuel \n

    fd = open("pathreply.txt", O_RDONLY | __O_CLOEXEC);
    if (fd < 0) {
        return 0;
    }

    char buff2[512];
    n = read(fd, buff2, sizeof(buff2) - 1);
    close(fd);

    if (n <= 0) {
        return 0;
    }
    buff2[n] = '\0';
    buff2[strcspn(buff2, "\n")] = '\0';

    if (strcmp(buff, REQUEST_PATH) != 0 || strcmp(buff2, REPLY_PATH) != 0) {
        snprintf(REQUEST_PATH, PATH_MAX, "%s", buff);
        snprintf(REPLY_PATH, PATH_MAX, "%s", buff2);
        return 1;
    }
    return 0;
}


void createPipes(){
    struct stat status;
    if(mkfifo(REQUEST_PATH, 0622) == -1  && errno != EEXIST) {
        perror("[erraid] mkfifo");
        exit(1);
    }

    if(chmod(REQUEST_PATH, 0622)==-1){
        perror("[erraid] chmod");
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
     if(mkfifo(REPLY_PATH, 0622) == -1  && errno != EEXIST) {
        perror("[erraid] mkfifo reply");
        exit(1);
    }

    if(chmod(REPLY_PATH, 0622)==-1){
        perror("[erraid] chmod reply");
        exit(1);
    }

    // vérif
    struct stat status1;
    if (stat(REPLY_PATH, &status1) == -1) {
        perror("stat");
        exit(1);
    }
    if (S_ISFIFO(status1.st_mode) == 0)  {
        exit(1);
    }
}

void recupRequestPath(){
    int fd = open("pathrequest.txt", O_WRONLY | O_CREAT | O_TRUNC, 0622);
        if (fd < 0) {
            perror("open paths.txt");
            exit(1);
        }
        write(fd, REQUEST_PATH, strlen(REQUEST_PATH));
        close(fd);
}

void recupReplyPath(){
    int fd = open("pathreply.txt", O_WRONLY | O_CREAT | O_TRUNC, 0622);
        if (fd < 0) {
            perror("open paths.txt");
            exit(1);
        }
        write(fd, REPLY_PATH, strlen(REPLY_PATH));
        close(fd);
}


// communication par tube côté démon
void run_pipes() {
    
    erraidPid = getpid();
    int fdErraidtxt= open("erraid.txt",O_TRUNC|O_CREAT, 0666 );
    write(fdErraidtxt, &erraidPid, sizeof(pid_t));
    // les tubes + la taille de la request
    int fd_req, fd_rep;
    ssize_t nb_lus;
    request buff; // la request que erraid va recevoir
            
    // pr la communication (code du cours)
    // on ouvre le tube de request (qui normalement a été rempli)
    
    fd_req = open(REQUEST_PATH, O_RDONLY | __O_CLOEXEC);
    if (fd_req < 0) {
        if (errno == ENXIO) {
            // Aucun écrivain → tu peux appeler ta fonction
            verif_pipespath();

            // puis réessayer
            fd_req = open(REQUEST_PATH, O_RDONLY | __O_CLOEXEC);
            if (fd_req < 0) {
                perror("[erraid] open fd_req");
                exit(1);
            }
        } else {
            perror("[erraid] open fd_req");
            exit(1);
        }
    }

    while (continuer_erraid) {
        if(isPipePathChanged){
            close(fd_req);
            unlink(REQUEST_PATH);
            unlink(REPLY_PATH);

        }
        errno = 0;
        nb_lus = read_request(&buff, fd_req);

        if (nb_lus == 0) {
            // Pas de donnée, attendre un peu
            usleep(1000);
            continue;
        }

        if (nb_lus < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK ) {
                // FIFO vide temporairement -> continuer
                continue;
            }
            else{perror("[erraid] read_request");
            close(fd_req);
            exit(1);}
        }

        fd_rep = open(REPLY_PATH, O_WRONLY); // bloquant : attend que le client ouvre
        if (fd_rep < 0) {
            if (verif_pipespath()>0)
            {
                fd_rep = open(REPLY_PATH, O_RDONLY);
            }
            perror("[erraid] open fd_rep");
            continue;
        }

        // Préparer la réponse
        reply rep = reply_new(buff);
        if (write_reply(rep, fd_rep, buff.OPCODE) < 0) {
            perror("[erraid] write_reply");
        }

        close(fd_rep);
    }
    exit(0);
}

void run_task() {
    time_t t = time(NULL);
    struct tm *now = localtime(&t);

    int last_minute = now->tm_min;

    while(continuer_erraid) {
        t = time(NULL);
        now = localtime(&t);

        int current_min = now->tm_min;
        if (current_min != last_minute) {
            struct task **tasks = parcoursTasks(path_tasks);
            for (int i  = 0; tasks[i] != NULL; ++i) {
                struct task *task = tasks[i];
                if (check_time_test(task, now)) {
                    execute_task(task, path_tasks);
                }
            }

            free_all_tasks(tasks);
            last_minute = current_min;
        }
    }
}

// méthode pour les problèmes avec les .nfs
void cleanup_trash(const char *base_path) {
    DIR *dir = opendir(base_path);
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir))) {
        // On cherche les dossiers qui commencent par .trash_
        if (strncmp(entry->d_name, ".trash_", 7) == 0) {
            char path[512];
            snprintf(path, sizeof(path), "%s/%s", base_path, entry->d_name);
            removeDirRec(path); 
        }
    }
    closedir(dir);
}

int main(int argc, char *argv[]) {
    struct sigaction arret;
    memset(&arret, 0, sizeof(struct sigaction));
    arret.sa_handler = arret_erraid;
    sigaction(SIGTERM, &arret, NULL);

    struct sigaction ignChild;
    memset(&ignChild, 0, sizeof(struct sigaction));
    ignChild.sa_handler = SIG_IGN;
    sigaction(SIGCHLD, &ignChild, NULL );
    struct sigaction pipeChange;
    memset(&pipeChange, 0, sizeof(struct sigaction));
    pipeChange.sa_handler = pipeChanged;
    sigaction(SIGUSR1, &pipeChange, NULL);
    init_globalpath() ;
    /*if (REQUEST_PATH[0]== '\0')
    {*/
        
        // pour le -r de erraid
        int opt;
        while ((opt = getopt(argc, argv,"R:P:F")) != -1) {
            switch(opt){
                case 'R':
                    update_arborescence(optarg) ;
                    break ;
                case 'P' :
                    update_pipespath(optarg) ;
                    break ;
                case 'F':
                    isForeground = 1;
                    break;
            }
        }

        if (mkdir(path_pipes, 0755) == -1 && errno != EEXIST) {
            perror("mkdir pipes_dir"); // Si ça affiche encore "Permission denied", regarde le printf juste avant
            exit(EXIT_FAILURE);
        }

        printf("%s\n",REQUEST_PATH) ;
        printf("%s\n",REPLY_PATH) ;

        int fd = open("pathpipes.txt", O_WRONLY | O_CREAT | O_TRUNC | __O_CLOEXEC, 0622);
        if (fd < 0) {
            perror("open paths.txt");
            exit(1);
        }
        write(fd, path_pipes, strlen(path_pipes));

        fd = open("pathrequest.txt", O_WRONLY | O_CREAT | O_TRUNC| __O_CLOEXEC, 0622);
        if (fd < 0) {
            perror("open paths.txt");
            exit(1);
        }
        write(fd, REQUEST_PATH, strlen(REQUEST_PATH));

        close(fd) ;

        fd = open("pathreply.txt", O_WRONLY | O_CREAT | O_TRUNC| __O_CLOEXEC, 0622);
        if (fd < 0) {
            perror("open paths.txt");
            exit(1);
        }
        write(fd, REPLY_PATH, strlen(REPLY_PATH));

        close(fd);
        printf("%s\n",REQUEST_PATH) ;
        printf("%s\n",REPLY_PATH) ;
    // }

    createPipes();
    
    struct stat status;
    if(mkfifo(REQUEST_PATH, 0622) == -1  && errno != EEXIST) {
        if (verif_pipespath()>0)
        {
            mkfifo(REQUEST_PATH, 0622) ;
        }
        
        perror("[erraid] mkfifo");
        exit(1);
    }

    if(chmod(REQUEST_PATH, 0622)==-1){
        perror("[erraid] chmod");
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

    pid_t pid = fork();
    if  (pid < 0){
        perror("fork") ;
        exit(-1) ;
    }
    else if (pid > 0 ){
        exit(0) ;
    }

    // démonisation de erraid si on veut exécuter en arrière plan
    if (!isForeground) {
        demonize(pid) ;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork"); 
        exit(1); 
    }

    if(pid==0){
        run_pipes() ;
    } else{
        run_task() ;
    }

    wait(NULL); 
    unlink(REQUEST_PATH);
    rmdir(path_pipes);
    exit(0);
    return 0;
}

