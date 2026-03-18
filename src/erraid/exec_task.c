#include "../../include/exec_task.h"
// #include "utils_errors.h"
#include <endian.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int execute_command(command *c);
int execute_pipeline(struct combinaison_cmd *cb);
int execute_if(struct combinaison_cmd *cb);

int execute_command_node(command *c) {
    if (c->TYPE == SI_OCTET) {
        arguments *args = &c->commands.SI.arguments;
        char **argv = malloc(sizeof(char*) * (args->ARGC +1));
        for (int i = 0; i < args->ARGC; ++i) {
            argv[i] = strndup(args->ARGV[i].DATA, args->ARGV[i].LENGTH);
        }
        argv[args->ARGC] = NULL;
        execvp(argv[0], argv);
        perror("execvp");
        _exit(1);
    } else if (c->TYPE == SQ_OCTET) {
        int last_code = 0;
        for (int i = 0; i < c->commands.combinaison_cmd.NBRCMDS; ++i) {
            last_code = execute_command(c->commands.combinaison_cmd.CMD[i]);
        }
        return last_code;
    } else if (c->TYPE == PL_OCTET) {
        return execute_pipeline(&c->commands.combinaison_cmd);
    } else if (c->TYPE == IF_OCTET) {
        return execute_if(&c->commands.combinaison_cmd) ;
    }
    return 0;
}

int execute_pipeline(struct combinaison_cmd *cb) {
    int n = cb->NBRCMDS;
    int pipes[n - 1][2];
    pid_t pids[n];

    for (int i =0; i < n - 1; ++i) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe");
            return -1;
        }
    }
    for (int i = 0; i < n; ++i) {
        pids[i] = fork();
        if (pids[i] == 0) {
            if (i > 0) {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }
            if (i < n -1) {
                dup2(pipes[i][1], STDOUT_FILENO);
            }
            for (int j = 0; j < n - 1; ++j) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            _exit(execute_command_node(cb->CMD[i]));
        }
    }
    for (int i = 0; i < n - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
    int last_exit_code = 0;
    for (int i = 0; i < n; ++i) {
        int status;
        waitpid(pids[i], &status, 0);
        if (i == n - 1 && WIFEXITED(status)) last_exit_code = WEXITSTATUS(status);
    }
    return last_exit_code;
}

int execute_command(command *c) {
    pid_t pid = fork();
    if (pid == 0) _exit(execute_command_node(c));
    int status;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

int execute_if(struct combinaison_cmd *cb) {
    int status = execute_command(cb->CMD[0]);

    if (status == 0) {
        return execute_command(cb->CMD[1]);
    }

    if (cb->NBRCMDS == 3) {
        return execute_command(cb->CMD[2]);
    }

    return status;
}

void update_exitcodes(struct task *t, int exitcode, const char* path_task){
    char path_exitcodes[256] ;
    snprintf(path_exitcodes,sizeof(path_exitcodes),"%s/%lu/times-exitcodes", path_task,t->taskID);
    int fd_exitcodes = open(path_exitcodes, O_WRONLY | O_CREAT | O_APPEND, 0666) ;
    if (fd_exitcodes <0)
    {
        perror("open exitcodes") ;
        exit(255) ;
    }
    
    time_t date = time(NULL) ;
    struct tm * time ;

    time = localtime(&date) ;
    int64_t time_be64 = htobe64((int64_t)date);
    uint16_t exit_code_be16 = htobe16((uint16_t)exitcode);

    write(fd_exitcodes, &time_be64, sizeof(time_be64));
    write(fd_exitcodes, &exit_code_be16, sizeof(exit_code_be16));

    close(fd_exitcodes);
}


int execute_task(struct task *task, const char* tasks_path) {
    // ERR_MSG("tasks_path = %s", tasks_path);
    int exit_code ;
    if (!task || !task->cmd /* || !task ->argv[0]*/) {
        char *c = "exec_SI_task : tache invalide\n";
        write(2, c, strlen(c));
        return -1;
    }
    
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        char path_out[256];
        char path_err[256];
        
        snprintf(path_out, sizeof(path_out), "%s/%lu/stdout",tasks_path,task->taskID);
        snprintf(path_err, sizeof(path_err), "%s/%lu/stderr",tasks_path,task->taskID);

        int fd_out = open(path_out, O_WRONLY | O_CREAT | O_TRUNC | __O_CLOEXEC, 0666);
        int fd_err = open(path_err, O_WRONLY | O_CREAT | O_TRUNC | __O_CLOEXEC, 0666);
        if (fd_out < 0 || fd_err < 0) {
            perror("open stdout/stderr");
            _exit(255);
        }

        dup2(fd_out, STDOUT_FILENO);
        dup2(fd_err, STDERR_FILENO);
        close(fd_out);
        close(fd_err);

        int code = execute_command(task->cmd) ;
        _exit(code);
        
    }

    int status;
    waitpid(pid, &status, 0);
    exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    update_exitcodes(task,exit_code,tasks_path) ;

    return exit_code ;
}