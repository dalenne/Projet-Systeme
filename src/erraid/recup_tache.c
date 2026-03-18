#include "../../include/recup_tache.h"
#include "../../include/request.h"
#include "../../include/format_tasks.h"
#include "../../include/global.h"
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <string.h>
#include <endian.h>
#include <stdint.h>
#include <errno.h>


/* pour chaque tâche il faudra récupérer le type de commande, le(s) argument(s), lire timing 
    faire une boucle (infinie ?) récupérer l'heure actuelle et vérifier si ça correspond avec timing
    mettre à jour les fichiers qui en ont besoin après exécution de la commande (times-exitcodes, stdout, stderr) */

/*
    fd : descripteur ouvert dans le fichier argv.
    renvoie un tableau argv tel que argv = "./a.out" (?), argv+1 = nom de la commande,
     ensuite les spécifications et paramètres,puis le dernier élément vaut NULL.
*/
arguments recupArgv(int fd) {
    arguments args = {0};
    args.ARGC = 0;
    args.ARGV = NULL;

    if (fd < 0) {
        perror("fd <0");
        return args;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        perror("fstat");
        close(fd);
        return args;
    }

    off_t taille = st.st_size;
    if (taille < (off_t)sizeof(uint32_t)) {
        perror("pbm dans la taille du fichier");
        close(fd);
        return args;
    }

    char *buf = malloc(taille);
    if (buf==NULL) {
        perror("recupArgv: malloc");
        close(fd);
        return args;
    }

    ssize_t total = 0;
    while (total < taille) {
        ssize_t nread = read(fd, buf + total, taille - total);
        if (nread < 0 && !(errno == EINTR)) {
            perror("recupArgv: read");
            free(buf);
            close(fd);
            return args;
        }
        if (nread == 0) break;
        total += nread;
    }
    if (total != taille) {
        perror("pbm entre le total de byte recup et la taille du fichier");
        // on continue quand même si total >= 4, mais on loggue
    }

    char *temp = buf;
    ssize_t restant = total;

    // lire argc
    if (restant < (ssize_t)sizeof(uint32_t)) {
        perror("pas assez d'octets pour argc");
        free(buf);
        close(fd);
        return args;
    }
    uint32_t argc_temp;
    memcpy(&argc_temp, temp, sizeof(uint32_t));
    uint32_t argc = be32toh(argc_temp);

    temp += 4;
    restant -= 4;

    if (argc == 0) {
        free(buf);
        close(fd);
        return args;
    }

    args.ARGV = malloc(argc * sizeof(string));
    if (!args.ARGV) {
        perror("recupArgv: malloc args.ARGV");
        free(buf);
        close(fd);
        return args;
    }

    for (uint32_t i = 0; i < argc; ++i) {
        if (restant < (ssize_t)sizeof(uint32_t)) {
            perror("pas assez d'octets");
            for (uint32_t j = 0; j < i; ++j) {
                free(args.ARGV[j].DATA);
            }
            free(args.ARGV);
            free(buf);
            close(fd);
            args.ARGC = 0;
            args.ARGV = NULL;
            return args;
        }

        uint32_t long_temp;
        memcpy(&long_temp, temp, sizeof(uint32_t));
        uint32_t longueur = be32toh(long_temp);

        temp += 4;
        restant -= 4;

        if (restant < (ssize_t)longueur) {
            perror("pas assez d'octet");
            for (uint32_t j = 0; j < i; ++j) free(args.ARGV[j].DATA);
            free(args.ARGV);
            free(buf);
            close(fd);
            args.ARGC = 0;
            args.ARGV = NULL;
            return args;
        }

        args.ARGV[i].LENGTH = longueur;
        args.ARGV[i].DATA = malloc(longueur);
        if (!args.ARGV[i].DATA) {
            perror("recupArgv: malloc argv[i].DATA");
            for (uint32_t j = 0; j < i; ++j) free(args.ARGV[j].DATA);
            free(args.ARGV);
            free(buf);
            close(fd);
            args.ARGC = 0;
            args.ARGV = NULL;
            return args;
        }
        memcpy(args.ARGV[i].DATA, temp, longueur);
        temp += longueur;
        restant -= longueur;
    }

    args.ARGC = argc;
    free(buf);
    close(fd);
    return args;
}

// Fonction pour trier les tâches et les sous tâches
struct task **tri_insertion(struct task **tasks) {
     if (!tasks)
     {
         return NULL ;
     }
     for (size_t i = 1; tasks[i] != NULL; i++) {
         struct task *tmp ;
         size_t j = i; 
 
         while (j > 0 && tasks[j-1]->taskID > tasks[j]->taskID){
            tmp = tasks[j] ;
             tasks[j] = tasks[j - 1];
             tasks[j-1] = tmp;
             
             j--;
         }
     }
     return tasks ;
 }

struct task **tri_insertion_decroissant(struct task **tasks) {
    if (!tasks || !tasks[0]) return tasks;

    int nb = 0;
    while (tasks[nb] != NULL) nb++; 
    for (int i = 1; i < nb; i++) {
        struct task *current = tasks[i];
        int j = i - 1;

        // Tri DÉCROISSANT pour avoir l'ID 16 avant l'ID 6
        while (j >= 0 && tasks[j]->taskID < current->taskID) {
            tasks[j + 1] = tasks[j];
            j--;
        }
        tasks[j + 1] = current;
    }
    return tasks;
}


 command** insertCmd(uint64_t** taskIds, uint64_t id, command*** cmd, command *c){
    //printf("Insertion de commande pour  : %lu\n", id);
    if(*taskIds==NULL){
        *taskIds = malloc(sizeof(uint64_t)*2);
        (*taskIds)[0] = id;
        (*taskIds)[1] = 0;  
        if(!*cmd){ 
            *cmd = malloc(sizeof(command));
        }
        (*cmd)[0] = c;
        return *cmd;
    }
    size_t n = 0;
    while ((*taskIds)[n] != 0)
        n++;

    // Agrandissement
    *taskIds = realloc(*taskIds, sizeof(uint64_t) * (n + 2));
    *cmd    = realloc(*cmd,sizeof(command*) * (n + 2));

    (*taskIds)[n] = id;
    (*taskIds)[n+1] = 0;

    (*cmd)[n] = c;

    // Tri par insertion
    for (size_t i = 1; i <= n; ++i) {
        uint64_t key_id = (*taskIds)[i];
        command*  key_cmd = (*cmd)[i];
        size_t j = i;

        while (j > 0 && (*taskIds)[j-1] > key_id) {
            (*taskIds)[j] = (*taskIds)[j-1];
            (*cmd)[j]    = (*cmd)[j-1];
            j--;
        }

        (*taskIds)[j] = key_id;
        (*cmd)[j]    = key_cmd;
    }
    return *cmd;

 }

arguments* build_arguments(char** argv, uint32_t argc) {
    arguments* args = malloc(sizeof(arguments));
    if (!args) return NULL;
    args->ARGC = argc;
    args->ARGV = malloc(sizeof(string) * argc);
    for (uint32_t i = 0; i < argc; ++i) {
        args->ARGV[i].LENGTH = strlen(argv[i]);
        args->ARGV[i].DATA = malloc(args->ARGV[i].LENGTH);
        memcpy(args->ARGV[i].DATA, argv[i], args->ARGV[i].LENGTH);
    }
    return args;
}

command* build_command_combinaisons(const char* cmd_path) {
    char path_type[512];
    snprintf(path_type, sizeof(path_type), "%s/type", cmd_path);
    int fd_type = open(path_type, O_RDONLY);
    if (fd_type < 0) return NULL;

    uint16_t type_be;
    if (read(fd_type, &type_be, sizeof(uint16_t)) != sizeof(uint16_t)) {
        close(fd_type);
        return NULL;
    }
    close(fd_type);
    uint16_t type = be16toh(type_be);

    command* cmd = calloc(1, sizeof(command));
    if (!cmd) return NULL;
    cmd->TYPE = type;

    if (type == SI_OCTET) {
        // Commande simple
        char path_argv[512];
        snprintf(path_argv, sizeof(path_argv), "%s/argv", cmd_path);
        int fd_argv = open(path_argv, O_RDONLY);
        if (fd_argv < 0) { free(cmd); return NULL; }
        cmd->commands.SI.arguments = recupArgv(fd_argv);
        close(fd_argv);
        return cmd;
    }

    // Commande combinaison
    DIR* dir = opendir(cmd_path);
    if (!dir) { free(cmd); return NULL; }

    struct dirent* entry;
    uint32_t nb_subcmds = 0;
    command** subcmds = NULL;

    while ((entry = readdir(dir))) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

        char path_sub[512];
        snprintf(path_sub, sizeof(path_sub), "%s/%s", cmd_path, entry->d_name);

        struct stat st;
        if (stat(path_sub, &st) < 0) continue;
        if (!S_ISDIR(st.st_mode)) continue;

        command* sub = build_command_combinaisons(path_sub);
        if (!sub) continue;

        subcmds = realloc(subcmds, sizeof(command*) * (nb_subcmds + 1));
        subcmds[nb_subcmds++] = sub;
    }
    closedir(dir);

    cmd->commands.combinaison_cmd.NBRCMDS = nb_subcmds;
    cmd->commands.combinaison_cmd.CMD = subcmds;
    return cmd;
}

int filter_numeric(const struct dirent *av, const struct dirent *bv) {
    // On convertit le nom "1", "2" en nombre pour comparer
    return atoi((*av).d_name) - atoi((*bv).d_name);
}

// Fonction de comparaison pour trier "1", "2", "10" dans l'ordre numérique
static int compare_numeric(const struct dirent **a, const struct dirent **b) {
    // On convertit les noms de dossiers ("1", "2", "10") en entiers pour le tri
    int val_a = atoi((*a)->d_name);
    int val_b = atoi((*b)->d_name);
    return val_a - val_b;
}

command* build_command_combinaisons_bis(const char* cmd_path) {
    char path_type[512];
    snprintf(path_type, sizeof(path_type), "%s/type", cmd_path);
    int fd_type = open(path_type, O_RDONLY);
    if (fd_type < 0) return NULL;

    uint16_t type_be;
    if (read(fd_type, &type_be, sizeof(uint16_t)) != sizeof(uint16_t)) {
        close(fd_type);
        return NULL;
    }
    close(fd_type);
    uint16_t type = be16toh(type_be);
    command* cmd = calloc(1, sizeof(command));
    if (!cmd) return NULL;
    cmd->TYPE = type;
    if (type == SI_OCTET) {
        char path_argv[512];
        snprintf(path_argv, sizeof(path_argv), "%s/argv", cmd_path);
        int fd_argv = open(path_argv, O_RDONLY);
        if (fd_argv >= 0) {
            cmd->commands.SI.arguments = recupArgv(fd_argv);
            close(fd_argv);
        }
        return cmd;
    }
    struct dirent **namelist;
    // scandir récupère les fichiers ET les trie via compare_numeric
    int n = scandir(cmd_path, &namelist, NULL, compare_numeric);
    
    if (n < 0) {
        perror("scandir");
        // On ne retourne pas NULL pour ne pas tout casser, on laisse NBRCMDS à 0
    } else {
        uint32_t nb_subcmds = 0;
        // Allocation temporaire du tableau de pointeurs vers les sous-commandes
        command** subcmds = calloc(n, sizeof(command*));
        for (int i = 0; i < n; i++) {
            // On ignore les fichiers cachés, le fichier "type" et le fichier "argv"
            if (namelist[i]->d_name[0] != '.' && 
                strcmp(namelist[i]->d_name, "type") != 0 &&
                strcmp(namelist[i]->d_name, "argv") != 0) {
                char path_sub[512];
                snprintf(path_sub, sizeof(path_sub), "%s/%s", cmd_path, namelist[i]->d_name);
                struct stat st;
                // On ne descend en récursion que si c'est un répertoire
                if (stat(path_sub, &st) == 0 && S_ISDIR(st.st_mode)) {
                    command* sub = build_command_combinaisons_bis(path_sub);
                    if (sub) {
                        subcmds[nb_subcmds] = sub;
                        nb_subcmds++;
                    }
                }
            }
            free(namelist[i]); // Libération de chaque entrée
        }
        free(namelist); // Libération de la liste
        cmd->commands.combinaison_cmd.NBRCMDS = nb_subcmds;
        cmd->commands.combinaison_cmd.CMD = subcmds;
    }
    return cmd;
}

//Fonction pour parcourir le dossier tasks et renvoie l'ensemble des tasks dont 
//il faut vérifier le timing
struct task** parcoursTasks(const char* tasks_path){
    DIR* dir = opendir(tasks_path);
    if (!dir) {
        perror("opendir parcoursTasks");
        return NULL;
    }
    struct task** tasks = NULL;
    int nbTasks = 0;
    struct dirent* entry;

    while ((entry = readdir(dir))) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char path_task[512];
        snprintf(path_task, sizeof(path_task), "%s/%s", tasks_path, entry->d_name);

        // timing
        char path_timing[512];
        snprintf(path_timing, sizeof(path_timing), "%s/timing", path_task);
        timing* t = timing_new(path_timing);
        if (!t) {
            perror("parcoursTasks: timing");
            continue;
        }

        // command
        char path_command[512];
        snprintf(path_command, sizeof(path_command), "%s/cmd", path_task);

        char path_type[512];
        snprintf(path_type, sizeof(path_type), "%s/type", path_command);
        int fd_type = open(path_type, O_RDONLY);
        if (fd_type < 0) {
            free(t);
            continue;
        }
        uint16_t type_be;
        if (read(fd_type, &type_be, sizeof(uint16_t)) != sizeof(uint16_t)) {
            close(fd_type);
            continue;
        }
        close(fd_type);
        uint16_t type = be16toh(type_be);

        command* c = malloc(sizeof(command));
        if (!c) continue;
        c->TYPE = type;

        if (type == SI_OCTET) {
            char path_argv[512];
            snprintf(path_argv, sizeof(path_argv), "%s/argv", path_command);
            int fd_argv = open(path_argv, O_RDONLY);
            if (fd_argv < 0) {
                free(c);
                continue;
            }
            arguments args = recupArgv(fd_argv);
            if (args.ARGC == 0 && args.ARGV == NULL) {
                free(c);
                free(t);
                close(fd_argv);
                continue;
            }
            close(fd_argv);
            c->commands.SI.arguments = args;
        } else {
            c = build_command_combinaisons_bis(path_command);
            if (!c) {
                perror("parcoursTasks: build_command_combinaisons pour toutes les sous commandes");
                free(c);
                free(t);
                continue;
            }
        }
        uint64_t id = strtoull(entry->d_name, NULL, 10);
        struct task* task = task_new(id, t, c);
        
    
        tasks = realloc(tasks, sizeof(struct task*) * (nbTasks + 1));
        tasks[nbTasks++] = task;

    }
    
    closedir(dir);
    tasks = realloc(tasks, sizeof(struct task*) * (nbTasks + 1));
    //printf("coucouuuu\n");
    tasks[nbTasks++] = NULL;
    
    //printf("avant tri insertion\n");
    //tasks = tri_insertion(tasks);
    //printf("apres tri insertion\n");
    tasks = tri_insertion_decroissant(tasks);
    if(tasks[0]!=NULL){
        update_nbTachesCrees(tasks[0]->taskID+1);
    }
    return tasks;
}

void free_timing(struct timing *t) {
    free(t);
}/*
void free_command(struct command *cmd) {
    if (!cmd) {
        return;
    }
    if (cmd->TYPE == SI_OCTET) {
        if (cmd->commands.SI.arguments.ARGV) {
            for (uint32_t i = 0; i < cmd->commands.SI.arguments.ARGC; ++i) {
                if (cmd->commands.SI.arguments.ARGV[i].DATA!=NULL) {
                    //printf("%s", cmd->commands.SI.arguments.ARGV[i].DATA);
                    free(cmd->commands.SI.arguments.ARGV[i].DATA);
                    //cmd->commands.SI.arguments.ARGV[i].DATA = NULL;
                }
            }
            free(cmd->commands.SI.arguments.ARGV);
            //cmd->commands.SI.arguments.ARGV = NULL;
        }
    } else {
        
        if (cmd->commands.combinaison_cmd.CMD) {
            for (uint32_t i = 0;i<cmd->commands.combinaison_cmd.NBRCMDS; ++i) {
                if (cmd->commands.combinaison_cmd.CMD[i]!=NULL){
                    free_command(cmd->commands.combinaison_cmd.CMD[i]);
                }
            }
            free(cmd->commands.combinaison_cmd.CMD);
            //cmd->commands.combinaison_cmd.CMD = NULL;
        }
        
    }
    //cmd = NULL;
    free(cmd);
}
void free_task(struct task *t) {
    if (!t) return;
    if (t->time){
        free_timing(t->time);}
    
    if (t->cmd){
        free_command(t->cmd);
    }
    free(t);
} */
void free_all_tasks(struct task **tasks) {
    if (!tasks) return;
    for (int i =0; tasks[i] != NULL; ++i) {
        free_task(tasks[i]);
    }
    free(tasks);
}