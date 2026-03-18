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
#include "../../include/readWriteExact.h"

arguments argForCreate(int argc, char *argv[], int optind){
    arguments *arg = malloc(sizeof(arguments));
    arg->ARGC = 0;
    arg->ARGV = malloc(sizeof(string*));
    while (optind < argc && argv[optind][0] != '-') {
        string s = init_string(argv[optind]);
        arg->ARGV = realloc(arg->ARGV, sizeof(string)*(arg->ARGC + 1));
        arg->ARGV[arg->ARGC] = s; // copie
        arg->ARGC++;
        optind++;
    }
    return *arg;
}

int write_argument(int fd, request req){
    int n;
    int total = 0;
    uint32_t argc_be = htobe32(req.OPTION.cr.ARGUMENTS.ARGC);
    n = write_exact(fd, &argc_be, sizeof(uint32_t));
    if (n <= 0) return -1;
        total += n;
        for (uint32_t i = 0; i < req.OPTION.cr.ARGUMENTS.ARGC; ++i) {
            string *s = &req.OPTION.cr.ARGUMENTS.ARGV[i];
            uint32_t len_be = htobe32(s->LENGTH);
            n = write_exact(fd, &len_be, sizeof(uint32_t));
            if (n <= 0) return -1;
            total += n;
            n = write_exact(fd, s->DATA, s->LENGTH);
            if (n <= 0) return -1;
            total += n;
        }
    return total;
}

int read_argument(int fd, request *req){
    int n;
    int total = 0;
    uint32_t argc_be;
    n = read_exact(fd, &argc_be, sizeof(uint32_t));
    if (n <= 0) return -1;
    total += n;
    uint32_t argc = be32toh(argc_be);

        // test
    if (argc > 1000) return -1;

    req->OPTION.cr.ARGUMENTS.ARGC = argc;
    req->OPTION.cr.ARGUMENTS.ARGV = calloc(argc, sizeof(string));
    if (!req->OPTION.cr.ARGUMENTS.ARGV) return -1;
    for(uint32_t i = 0; i < argc; ++i) {
        uint32_t len_be;
        n = read_exact(fd, &len_be, sizeof(uint32_t));
        if (n <= 0) return -1;
        total += n;
        uint32_t len = be32toh(len_be);
            
            req->OPTION.cr.ARGUMENTS.ARGV[i].LENGTH = len;
            req->OPTION.cr.ARGUMENTS.ARGV[i].DATA = malloc(len);
            if (!req->OPTION.cr.ARGUMENTS.ARGV[i].DATA) return -1;

            n = read_exact(fd, req->OPTION.cr.ARGUMENTS.ARGV[i].DATA, len);
            if (n <= 0) return -1;
            total += n;
        }
}