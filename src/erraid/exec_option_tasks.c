#include "../../include/request.h"
#include "../../include/recup_tache.h"
#include "../../include/global.h"
#include "../../include/reply.h"
#include "../../include/exec_option_tasks.h"
#include <linux/limits.h>
#include <stdio.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h> 
#include <unistd.h> 
#include <string.h>
#include <stdlib.h>


void create_task(request req, uint64_t taskID){
    int fdTime =-1, fdType=-1, fdArgv=-1;

    char dirName[PATH_MAX_LEN];
    snprintf(dirName, sizeof(dirName), "%s/%lu", path_tasks, taskID);
    //tt le monde peut consulter le dir
    if(mkdir(dirName,0777)<0){
        perror("mkdir dirName ");
        goto error;
    }

    //Création du fichier time et écriture du contenu
    char timePath[PATH_MAX_LEN];
    snprintf(timePath, sizeof(timePath), "%s/timing", dirName);
    fdTime = open(timePath, O_CREAT|O_WRONLY, 0666);
    if(fdTime<0){
        perror("create time ");
        goto error;
    }
    uint64_t minutesBe = htobe64(req.OPTION.cr.TIMING.minutes);
    ssize_t nwrite = write(fdTime,&minutesBe, sizeof(minutesBe) );
    if(nwrite<sizeof(minutesBe)){
        perror("write minutes ");
        goto error;
    }
    uint32_t hoursBe = htobe32(req.OPTION.cr.TIMING.hours);
    nwrite = write(fdTime,&hoursBe, sizeof(hoursBe) );
    if(nwrite<sizeof(hoursBe)){
        perror("write hours ");
        goto error;
    }
    nwrite = write(fdTime,&req.OPTION.cr.TIMING.days, sizeof(req.OPTION.cr.TIMING.days) );
    if(nwrite<sizeof(req.OPTION.cr.TIMING.days)){
        perror("write days ");
        goto error;
    }
    close(fdTime);

    //Création du dossier cmd
    char cmdPath[PATH_MAX_LEN];
    snprintf(cmdPath, sizeof(cmdPath), "%s/cmd", dirName);
    if(mkdir(cmdPath,0777)<0){
        perror("mkdir cmd ");
        goto error;
    }

    //Création du fichier type et écriture du contenu
    char typePath[PATH_MAX_LEN];
    snprintf(typePath, sizeof(typePath), "%s/type", cmdPath);
    fdType = open(typePath, O_CREAT|O_WRONLY, 0666);
    if(fdType<0){
        perror("open type ");
        goto error;
    }
    uint16_t SIbe = (htobe16(SI_OCTET));
    nwrite = write(fdType, &SIbe, sizeof(SIbe));
    if(nwrite<sizeof(SIbe)){
        perror("write type");
        goto error;
    }
    close(fdType);

    //Création du fichier argv et écriture du contenu
    char argvPath[PATH_MAX_LEN];
    snprintf(argvPath, sizeof(argvPath), "%s/argv", cmdPath);

    fdArgv = open(argvPath, O_CREAT|O_WRONLY, 0666);
    if(fdArgv<0){
        perror("open argv ");
        goto error;
    }

    //Ecriture de argc dans argv
    uint32_t argcBe = htobe32(req.OPTION.cr.ARGUMENTS.ARGC);
    nwrite = write(fdArgv, &argcBe, sizeof(argcBe));
    if(nwrite<sizeof(argcBe)){
        perror("write argc ");
        goto error;
    }
    //Ecriture de DATA de argv
    for(size_t i = 0; i<req.OPTION.cr.ARGUMENTS.ARGC; ++i){
        uint32_t len = req.OPTION.cr.ARGUMENTS.ARGV[i].LENGTH;
        uint32_t lenBe = htobe32(len);
        nwrite = write(fdArgv, &lenBe, sizeof(lenBe));
        if(nwrite<sizeof(lenBe)){
            perror("write len argv");
            goto error;
        }
        for(size_t j = 0; j < len; ++j){
            nwrite = write(fdArgv, &(req.OPTION.cr.ARGUMENTS.ARGV[i].DATA[j]), sizeof(req.OPTION.cr.ARGUMENTS.ARGV[i].DATA[j]));
            if(nwrite< sizeof(req.OPTION.cr.ARGUMENTS.ARGV[i].DATA[j])){
                perror("write lettre");
                goto error;
            }

        }
    }
    close(fdArgv);
    return;

    error:
        if(fdTime >= 0) close(fdTime);
        if(fdType >= 0) close(fdType);
        if(fdArgv >= 0) close(fdArgv);
        return;
}



void removeTask(request *req, reply *rep){
    int  fdType=-1, fdArgv=-1;
    char dirName[PATH_MAX_LEN];
    uint64_t taskID = req->OPTION.rm.TASKID;
    snprintf(dirName, sizeof(dirName), "%s/%lu", path_tasks, taskID);
    DIR * dirEntry=opendir(dirName);
    if(!dirEntry){
        rep->ANSTYPE = ANSTYPE_ERR;
        rep->DATA.rm.ERRCODE = ERRCODE_NF;
        return;
    }
    struct dirent* entry;
    while((entry=readdir(dirEntry))){
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        struct stat st;
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dirName, entry->d_name);
        if (stat(path, &st) < 0) {
            perror("stat");
            continue;
        }
        //Si ce n'est pas un dossier on peut le supp
        if(!(S_ISDIR(st.st_mode))){
            int isUnlink = unlink(path);
            if(isUnlink<0){
                perror("Unlink ");
                continue;
            }
        }
        else{
            //Alors c'est cmd
            removeDirRec(path);
        }

    }
     closedir(dirEntry);
    //Une fois qu'on a tt supp dans le dossier de la task on peut supp le dossier lui-même
    if(rmdir(dirName)<0){
        perror("rmdir taskID ");
    }
   
    rep->ANSTYPE = ANSTYPE_OK;
    return;
}

void removeDirRec(char * dirPath){
    DIR * dirName = opendir(dirPath);
    if(!dirName){
        perror("[removeDirRec] opendir");
        return;
    }
    struct dirent * entry;
    while((entry = readdir(dirName))){
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        struct stat st;
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dirPath, entry->d_name);
        //Si ce n'est pas un dossier on peut le supp
        if (stat(path, &st) < 0) {
            perror("stat");
            continue;
        }
        if(!(S_ISDIR(st.st_mode))){
            int isUnlink = unlink(path);
            if(isUnlink<0){
                perror("[removeDirRec] Unlink ");
                continue;
            }
        }
        else{
            removeDirRec(path);
        }
    }
    closedir(dirName);
    if(rmdir(dirPath)<0){
        perror("rmdir taskID ");
    }
    
    return;

}

void removeTask_by_ID(uint64_t taskID) {
    char old_path[512], trash_path[512];
    snprintf(old_path, sizeof(old_path), "%s/%lu", path_tasks, taskID);
    snprintf(trash_path, sizeof(trash_path), "%s/.trash_%lu", path_tasks, taskID);
    request req_rm;
    reply rep_rm;
    req_rm.OPTION.rm.TASKID = taskID;
    removeTask(&req_rm, &rep_rm);

    if (access(old_path, F_OK) == 0) {
        rename(old_path, trash_path);
    }
}

int copy_file(const char *src, const char *dest) {
    int src_fd, dest_fd;
    ssize_t n_read;
    char buffer[4096];

    src_fd = open(src, O_RDONLY);
    if (src_fd < 0) return -1;

    dest_fd = open(dest, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (dest_fd < 0) {
        close(src_fd);
        return -1;
    }

    while ((n_read = read(src_fd, buffer, sizeof(buffer))) > 0) {
        if (write(dest_fd, buffer, n_read) != n_read) {
            close(src_fd);
            close(dest_fd);
            return -1;
        }
    }

    close(src_fd);
    close(dest_fd);
    return (n_read < 0) ? -1 : 0;
}

void copy_cmd_recursive(const char *src_cmd_path, const char *dest_cmd_path) {
    char s_type[1024], d_type[1024];
    snprintf(s_type, sizeof(s_type), "%s/type", src_cmd_path);
    snprintf(d_type, sizeof(d_type), "%s/type", dest_cmd_path);
    copy_file(s_type, d_type);

    char s_argv[1024], d_argv[1024];
    snprintf(s_argv, sizeof(s_argv), "%s/argv", src_cmd_path);
    if (access(s_argv, F_OK) == 0) {
        snprintf(d_argv, sizeof(d_argv), "%s/argv", dest_cmd_path);
        copy_file(s_argv, d_argv);
    } else {
        for (int i = 0; ; ++i) {
            char sub_src[1024], sub_dest[1024];
            snprintf(sub_src, sizeof(sub_src), "%s/%d", src_cmd_path, i);
            
            if (access(sub_src, F_OK) != 0) break; // Plus de sous-tâches

            snprintf(sub_dest, sizeof(sub_dest), "%s/%d", dest_cmd_path, i);
            mkdir(sub_dest, 0777);
            copy_cmd_recursive(sub_src, sub_dest);
        }
    }
}

int create_combined_task(request req, uint64_t new_id) {
    char path_task[512], path_cmd_root[512], path_type_root[512];
    snprintf(path_task, sizeof(path_task), "%s/%lu", path_tasks, new_id);
    if (mkdir(path_task, 0777) < 0) return -1;
    snprintf(path_cmd_root, sizeof(path_cmd_root), "%s/cmd", path_task);
    if (mkdir(path_cmd_root, 0777) < 0) return -1;

    snprintf(path_type_root, sizeof(path_type_root), "%s/type", path_cmd_root);
    int fd_type = open(path_type_root, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_type != -1) {
        uint16_t type_be = htobe16(req.OPTION.cb.TYPE);
        write(fd_type, &type_be, sizeof(uint16_t));
        close(fd_type);
    }

    for (uint32_t i = 0; i < req.OPTION.cb.NBTASKS; ++i) {
        char old_cmd_dir[512], new_sub_dir[512];
        uint64_t source_id = req.OPTION.cb.TASKID[i];

        snprintf(old_cmd_dir, sizeof(old_cmd_dir), "%s/%lu/cmd", path_tasks, source_id);
        snprintf(new_sub_dir, sizeof(new_sub_dir), "%s/%u", path_cmd_root, i);
        mkdir(new_sub_dir, 0777);

        // COPIE au lieu de RENAME
        copy_cmd_recursive(old_cmd_dir, new_sub_dir);
        removeTask_by_ID(source_id); 
    }
    char timePath[512];
    snprintf(timePath, sizeof(timePath), "%s/timing", path_task);
    int fdTime = open(timePath, O_CREAT|O_WRONLY, 0666);
    if(fdTime >= 0){
        uint64_t mBe = htobe64(req.OPTION.cb.TIMING.minutes);
        uint32_t hBe = htobe32(req.OPTION.cb.TIMING.hours);
        write(fdTime, &mBe, sizeof(mBe));
        write(fdTime, &hBe, sizeof(hBe));
        write(fdTime, &req.OPTION.cb.TIMING.days, 1);
        close(fdTime);
    }

    return 0;
}