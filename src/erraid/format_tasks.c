#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <inttypes.h>
#include "../../include/format_tasks.h"
#include "../../include/task.h"
#include "../../include/request.h"
#include "../../include/reply.h"
#include "../../include/readWriteExact.h"

static void format_timing_mask(char *out, uint64_t mask, int maxbits) {
    out[0] = '\0';
    if (mask == 0) {
        strcpy(out, "-");
        return;
    }

    uint64_t fullmask = (maxbits == 64) ? (uint64_t)-1 : ((1ULL << maxbits) - 1);

    if (mask == fullmask) {
        strcpy(out, "*");
        return;
    }
    bool first= true;
    char temp[32];
    int start = -1;

    for (int i = 0; i <= maxbits; ++i) {
        bool bit_set = (i < maxbits) ? ((mask >> i) & 1) : false;
        if (bit_set && start == -1) {
            start = i;  // pour les trucs du genre "du mardi au jeudi"
        }
        if ((!bit_set || i == maxbits) && start != -1) {
            if (!first) strcat(out, ",");
            if (i - 1 == start) {
                snprintf(temp, sizeof(temp), "%d", start);
            } else {
                snprintf(temp, sizeof(temp), "%d-%d", start, i - 1);
            }
            strcat(out, temp);
            first = false;
            start = -1;
        }
    }
}

void format_timing(const timing *t, char *out) {
    char minbuf[128];
    char hourbuf[64];
    char daybuf[64];
    format_timing_mask(minbuf, t->minutes, 60);
    format_timing_mask(hourbuf, t->hours, 24);
    format_timing_mask(daybuf, t->days, 7);
    snprintf(out, 256, "%s %s %s", minbuf, hourbuf, daybuf);
} 

static void format_command(const command *c, char *out, size_t maxlen, int parentheses) {
    if (!c || !out) return;
    out[0] = '\0';
    if (c->TYPE == SI_OCTET) {
        for (uint32_t i = 0; i < c->commands.SI.arguments.ARGC; ++i) {
            string *arg = &c->commands.SI.arguments.ARGV[i];
            if (i > 0) strncat(out, " ", maxlen - strlen(out) - 1);
            strncat(out, (char*)arg->DATA, maxlen - strlen(out) - 1);
        }
        return;
    } else if (c->TYPE == SQ_OCTET || c->TYPE == PL_OCTET) {
        if (parentheses) strncat(out, "(", maxlen - strlen(out) - 1);
        const char *sep = (c->TYPE == SQ_OCTET) ? " ; " : " | ";
        uint32_t n = c->commands.combinaison_cmd.NBRCMDS;
        for (uint32_t i = 0; i < n ; ++i) {
            command *sub = c->commands.combinaison_cmd.CMD[i];
            int sub_is_cb = (sub->TYPE == SQ_OCTET || sub->TYPE == PL_OCTET);
            char temp[2048];
            format_command(sub, temp, sizeof(temp), sub_is_cb);
            if (i > 0) strncat(out, sep, maxlen - strlen(out) - 1);
            strncat(out, temp, maxlen - strlen(out) - 1);
        }
        if (parentheses) strncat(out, ")", maxlen - strlen(out) - 1);
        return;
    } else if (c->TYPE == IF_OCTET) {
        if (!c->commands.combinaison_cmd.CMD) return;
        uint32_t limit = (c->commands.combinaison_cmd.NBRCMDS < 2) ? c->commands.combinaison_cmd.NBRCMDS : 2;
        // pour le IF ... THEN ...
        for (uint32_t i = 0; i < limit; ++i) {
            command *sub = c->commands.combinaison_cmd.CMD[i];
            if (!sub) continue;

            int sub_is_cb = (sub->TYPE == SQ_OCTET || sub->TYPE == PL_OCTET);
            char temp[2048]; 
            const char *sep = (i == 0) ? "if " : " then ";
            strncat(out, sep, maxlen - strlen(out) - 1);
            format_command(sub, temp, sizeof(temp), sub_is_cb);
            strncat(out, temp, maxlen - strlen(out) - 1);
        }
        // pour le ELSE
        if (c->commands.combinaison_cmd.NBRCMDS == 3) {
            command *cmd3 = c->commands.combinaison_cmd.CMD[2];
            if (cmd3) { 
                strncat(out, " else ", maxlen - strlen(out) - 1);
                int sub_is_cb = (cmd3->TYPE == SQ_OCTET || cmd3->TYPE == PL_OCTET);
                char temp[2048];
                format_command(cmd3, temp, sizeof(temp), sub_is_cb);
                strncat(out, temp, maxlen - strlen(out) - 1);
            }
        }
    }
}

void format_task_line(struct task *t, char *out, size_t maxlen) {
    if (!t || !out) return;
    char timingbuf[256];
    char cmdbuf[4096];
    format_timing(t->time, timingbuf);
    format_command(t->cmd, cmdbuf, sizeof(cmdbuf), 0);
    snprintf(out, maxlen, "%"PRIu64 ": %s %s", t->taskID, timingbuf, cmdbuf);
}

// méthode pour faire une copie profonde des arguments d'une commande
static arguments copy_arguments(const arguments *src) {
    arguments args;
    args.ARGC = src->ARGC;
    args.ARGV = malloc(sizeof(string) * src->ARGC);
    for (uint32_t i = 0; i < src->ARGC; ++i) {
        args.ARGV[i].LENGTH = src->ARGV[i].LENGTH;
        args.ARGV[i].DATA = malloc(src->ARGV[i].LENGTH + 1); 
        memcpy(args.ARGV[i].DATA, src->ARGV[i].DATA, src->ARGV[i].LENGTH);
        ((char*)args.ARGV[i].DATA)[src->ARGV[i].LENGTH] = '\0';
    }
    return args;
}

// Méthode pour faire une copie profonde des commandes d'une tâche
static command *copy_command(const command *src) {
    command *commande = malloc(sizeof(command));
    commande->TYPE = src->TYPE;
    if (src->TYPE == SI_OCTET) {
        commande->commands.SI.arguments = copy_arguments(&src->commands.SI.arguments);
    } else if (src->TYPE == SQ_OCTET || src->TYPE == PL_OCTET || src->TYPE == IF_OCTET) {
        uint32_t n = src->commands.combinaison_cmd.NBRCMDS;
        commande->commands.combinaison_cmd.NBRCMDS = n;
        commande->commands.combinaison_cmd.CMD = malloc(sizeof(command*) * n);
        for (uint32_t i = 0; i < n; ++i) {
            commande->commands.combinaison_cmd.CMD[i] = copy_command(src->commands.combinaison_cmd.CMD[i]);
        }
    }
    return commande;
}

// Copie profonde d'une task
struct task *copy_task(const struct task *src) {
    struct task *task = malloc(sizeof(struct task));
    task->taskID = src->taskID;
    task->time = malloc(sizeof(timing));
    task->time->minutes = src->time->minutes;
    task->time->hours = src->time->hours;
    task->time->days = src->time->days;
    task->cmd = copy_command(src->cmd);
    return task;
}

int write_command(int fd, const command *cmd) {
    int total = 0, n;
    uint16_t type_be = htobe16(cmd->TYPE);
    n = write_exact(fd, &type_be, sizeof(uint16_t));
    if (n <= 0) return -1;
    total += n;

    if (cmd->TYPE == SI_OCTET) {
        uint32_t argc_be = htobe32(cmd->commands.SI.arguments.ARGC);
        n = write_exact(fd, &argc_be, sizeof(uint32_t));
        if (n <= 0) return -1;
        total += n;
        for (uint32_t i = 0; i < cmd->commands.SI.arguments.ARGC; ++i) {
            string *s = &cmd->commands.SI.arguments.ARGV[i];
            uint32_t len_be = htobe32(s->LENGTH);
            n = write_exact(fd, &len_be, sizeof(uint32_t));
            if (n <= 0) return -1;
            total += n;
            n = write_exact(fd, s->DATA, s->LENGTH);
            if (n <= 0) return -1;
            total += n;
        }
    }
    if (cmd->TYPE == SQ_OCTET || cmd->TYPE == PL_OCTET || cmd->TYPE == IF_OCTET) {
        uint32_t nbcmds_be = htobe32(cmd->commands.combinaison_cmd.NBRCMDS);
        n = write_exact(fd, &nbcmds_be, sizeof(uint32_t));
        if (n <= 0) return -1;
        total += n;

        for (uint32_t i = 0; i < cmd->commands.combinaison_cmd.NBRCMDS; ++i) {
            int sub_n = write_command(fd, cmd->commands.combinaison_cmd.CMD[i]);
            if (sub_n < 0) return -1;
            total += sub_n;
        }
    }

    return total;
}

// méthode permettant de lire une commande (à partir de ce qu'on a écrit avec write_reply)
static int read_command(int fd, command **out) {
    int n, total = 0;
    *out =NULL;
    command *cmd = calloc(1, sizeof(command));
    if (!cmd) return -1;
    uint16_t type_be;
    n = read_exact(fd, &type_be, sizeof(uint16_t));
    if (n <= 0) goto error;
    total += n;
    cmd->TYPE = be16toh(type_be);
    if (cmd->TYPE == SI_OCTET) {
        uint32_t argc_be;
        n = read_exact(fd, &argc_be, sizeof(uint32_t));
        if (n <= 0) goto error;
        total += n;
        uint32_t argc = be32toh(argc_be);

        // test
        if (argc > 1000) goto error;

        cmd->commands.SI.arguments.ARGC = argc;
        cmd->commands.SI.arguments.ARGV = calloc(argc, sizeof(string));
        if (!cmd->commands.SI.arguments.ARGV) goto error;

        for(uint32_t i = 0; i < argc; ++i) {
            uint32_t len_be;
            if (read_exact(fd, &len_be, sizeof(uint32_t)) <= 0) goto error;
            uint32_t len = be32toh(len_be);
            cmd->commands.SI.arguments.ARGV[i].DATA = malloc(len + 1);
            if (!cmd->commands.SI.arguments.ARGV[i].DATA) goto error;
            if (read_exact(fd, cmd->commands.SI.arguments.ARGV[i].DATA, len) <= 0) {
                goto error;
            }
            ((char*)cmd->commands.SI.arguments.ARGV[i].DATA)[len] = '\0';
            cmd->commands.SI.arguments.ARGV[i].LENGTH = len;
        }
    } else if (cmd->TYPE == SQ_OCTET || cmd->TYPE == PL_OCTET || cmd->TYPE == IF_OCTET) {
        uint32_t nbcmds_be;
        n = read_exact(fd, &nbcmds_be, sizeof(uint32_t));
        if (n <= 0) goto error;
        total += n;
        uint32_t nbcmds = be32toh(nbcmds_be);
        cmd->commands.combinaison_cmd.NBRCMDS = nbcmds;
        cmd->commands.combinaison_cmd.CMD = malloc(sizeof(command*) * nbcmds);
        if (!cmd->commands.combinaison_cmd.CMD) goto error;
        for(uint32_t i = 0; i < nbcmds; ++i) {
            n = read_command(fd, &cmd->commands.combinaison_cmd.CMD[i]);
            if (n <0) goto error;
            total += n;
        }
    }
    *out = cmd;
    return total;
    
    error:
        free_command(cmd);
        return -1;
}

// méthode pour lire une task dans read_reply
struct task *read_task(int fd, int *bytes) {
    int n, total = 0;
    struct task *t = malloc(sizeof(struct task));
    if (!t) return NULL;
    uint64_t id_be;
    n = read_exact(fd, &id_be, sizeof(uint64_t));
    if (n <= 0) goto error;
    total += n;
    t->taskID = be64toh(id_be);

    t->time = malloc(sizeof(timing));
    if (!t->time) goto error;
    uint64_t min_be;
    n = read_exact(fd, &min_be, sizeof(uint64_t));
    if (n <= 0) goto error;
    total +=n;
    t->time->minutes = be64toh(min_be);
    uint32_t hours_be;
    n = read_exact(fd, &hours_be, sizeof(uint32_t));
    if (n <=0) goto error;
    total += n;
    t->time->hours = be32toh(hours_be);
    n = read_exact(fd, &t->time->days, sizeof(uint8_t));
    if (n<=0) goto error;
    total +=n;
    
    n = read_command(fd, &t->cmd);
    if (n <0 ) goto error;
    total += n;

    *bytes = total;
    return t;

    error:
        free_task(t);
        return NULL;
}