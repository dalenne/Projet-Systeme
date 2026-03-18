#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../../include/request.h"
#include "../../include/format_tasks.h"
#include "../../include/create.h"
#include <unistd.h>
#include <inttypes.h>
#include <errno.h>
#include "../../include/readWriteExact.h"

ssize_t write_request(request request, int fd){
    // printf("12. j'ai lancé write_request \n") ;
    ssize_t total = 0 ;
    ssize_t n ;
    // printf("  12.1.1 la valeur de l'opcode qui est en param : %" PRIu16" \n",request.OPCODE) ;
    // printf("  12.1.2 la valeur de l'opcode qu'on veut (pr dada) : %" PRIu16" \n",OPCODE_SO) ;
    uint16_t opcode = request.OPCODE;
    uint16_t opcode_be = htobe16(opcode);


    n = write_exact(fd, &opcode_be, sizeof(uint16_t));
    //n = write_exact(fd, &request.OPCODE, sizeof(uint16_t)) ;
    if (n<=0)
    {
        return -1;
    }
    total = total + n ;
    // printf(" 12.2 la valeur de n : %ld, si c'est pas 2 chelou \n",n) ;
    uint64_t taskIdbe;
    switch (request.OPCODE)
    {
    case OPCODE_LS:
        //printf("debug: je suis dans opcode ls de write_request\n");
        break;
    case OPCODE_TM:
        break;
    case OPCODE_SO :
        // printf(" 12.3 je rentre dans l'option -o pr write \n") ;
        // printf("  12.3.1 valeur de taskid : %ld \n",request.OPTION.so.TASKID);
        taskIdbe = htobe64(request.OPTION.so.TASKID);
        n = write_exact(fd, &taskIdbe, sizeof(uint64_t)) ;
        
        if (n<0)
        {
            return -1;
        }
        total = total + n ;
        // printf("  12.3.2 la valeur de n : %ld, si c'est pas 8 chelou \n",n) ;
        break;
    case OPCODE_SE :
        // printf("  12.3.1 valeur de taskid : %ld \n",request.OPTION.so.TASKID);
        taskIdbe = (htobe64(request.OPTION.se.TASKID));
        n = write_exact(fd, &taskIdbe, sizeof(uint64_t)) ;
        if (n<=0)
        {
            return -1;
        }
        total = total + n ;
        break ;
    case OPCODE_TX:
        taskIdbe = (htobe64(request.OPTION.tx.TASKID));
        n = write_exact(fd, &taskIdbe, sizeof(uint64_t)) ;
        if(errno == EAGAIN || n==0){
            return 0;
        }
        if(n<0){
            return -1;
        }
        total = total + n ;
        break ;
    case OPCODE_CR:
        //Recupération du code dans init_reply et adapté
        uint8_t isMin, isHours, isDays;
        uint8_t days = request.OPTION.cr.TIMING.days;
        uint64_t minutes = request.OPTION.cr.TIMING.minutes;
        uint64_t minutes_be = htobe64(minutes);
        n= write_exact(fd, &minutes_be, sizeof(uint64_t));
        if (n <= 0) {
            return -1;
        }
        total+=n;
        uint32_t hours = request.OPTION.cr.TIMING.hours;
        uint32_t hours_be = htobe32(hours);
        n= write_exact(fd, &hours_be, sizeof(uint32_t));
        if (n <= 0) {
            return -1;
        }
        total += n;
        n = write_exact(fd, &days, sizeof(uint8_t));
        if (n <= 0) {
            return -1;
        }
        n = write_argument(fd, request);
        break;
    case OPCODE_RM:
        taskIdbe = (htobe64(request.OPTION.rm.TASKID));
        n = write_exact(fd, &taskIdbe, sizeof(uint64_t)) ;
        if(errno == EAGAIN || n==0){
            return 0;
        }
        if(n<0){
            return -1;
        }
        total = total + n ;
        break ;
    case OPCODE_CB:
        uint64_t m_be = htobe64(request.OPTION.cb.TIMING.minutes);
        uint32_t h_be = htobe32(request.OPTION.cb.TIMING.hours);
        n = write_exact(fd, &m_be, sizeof(uint64_t));
        if (n <0) return -1;
        total+=n;
        n = write_exact(fd, &h_be, sizeof(uint32_t));
        if (n < 0) return -1;
        total += n;
        n = write_exact(fd, &request.OPTION.cb.TIMING.days, sizeof(uint8_t));
        if (n < 0) return -1;
        total += n;

        uint16_t type_be = htobe16(request.OPTION.cb.TYPE);
        n = write_exact(fd, &type_be, sizeof(uint16_t));
        if (n < 0) return -1;
        total += n;

        uint32_t nbtasks_be = htobe32(request.OPTION.cb.NBTASKS);
        n = write_exact(fd, &nbtasks_be, sizeof(uint32_t));
        if (n < 0) return -1;
        total += n;

        for (int i = 0; i < request.OPTION.cb.NBTASKS; ++i) {
            taskIdbe = (htobe64(request.OPTION.cb.TASKID[i]));
            n = write_exact(fd, &taskIdbe, sizeof(uint64_t));
            if (n < 0) {
                return -1;
            }
            total +=n;
        }
        break;
    default:
        return -1 ;
    }
    //printf(" 12.4 j'ai write %ld octets\n",total) ;
    return total ;
}

ssize_t read_request(request * request, int fd){
    // printf("13. j'ai lancé read_request (j'attends que ça finisse de write)\n") ;
    ssize_t total = 0;
    ssize_t n ;
    uint16_t opcode;
    n= read_exact(fd, &opcode, sizeof(opcode));
    request->OPCODE = be16toh(opcode);

    //n = read_exact(fd, request, sizeof(uint16_t));
    if (n == 0) {
        //printf("cc 0\n");
    return 0;
    }
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        //printf("cc erreur 0\n");
        return 0;
    
    }
    if(n<0){
        //char * c = "cc erreur lecture\n";
        //write(STDOUT_FILENO,c, sizeof(c) );
        return -1;
    }

    // printf("  13.1.1 la valeur de l'opcode qui a été read: %" PRIu16" \n",request->OPCODE) ;
    //printf("  13.1.2 la valeur de l'opcode qu'on veut (pr dada): %" PRIu16" \n",OPCODE_SO) ;
    // printf("  13.1.3 la valeur de n : %ld, si c'est pas 2 chelou \n",n) ;
    total = total + n ;
    switch (request->OPCODE)
    {
    case OPCODE_SO:
        // printf(" 13.2 je rentre dans l'option -o pr read \n") ;
        n = read_exact(fd, &request->OPTION.so.TASKID, sizeof(uint64_t)) ;
        if (n == 0) {
            return 0;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return 0;
        }

        if (n!= sizeof(uint64_t))
        {
            return -1 ;
        }
        total = total + n ;
        // printf("  13.2.1 valeur de taskid : %ld \n",request->OPTION.so.TASKID);
        // printf("  13.2.2 la valeur de n : %ld, si c'est pas 8 chelou \n",n) ;
        break;
    case OPCODE_SE :
        n = read_exact(fd, &request->OPTION.se.TASKID, sizeof(uint64_t)) ;
        if (n == 0) {
            return 0;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return 0;
        }

        
        if (n!= sizeof(uint64_t))
        {
            //printf("cc -1\n");
            return -1 ;
        }
        total = total + n ;
        break ;

    case OPCODE_TX:
        n = read_exact(fd, &request->OPTION.tx.TASKID, sizeof(uint64_t)) ;
        if (n == 0) {
            return 0;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return 0;
        }
        total = total + n ;
        break ;
        
    case OPCODE_LS:
        break;
    
    case OPCODE_TM:
        break;
    case OPCODE_CR:
        timing * t = malloc(sizeof(timing));
        request->OPTION.cr.TIMING = *t;
        if (&(request->OPTION.cr.TIMING) == NULL) return -1;

        uint64_t min_be;
        n = read_exact(fd, &min_be, sizeof(uint64_t));
        if (n <= 0) return -1;
        total +=n;
        request->OPTION.cr.TIMING.minutes = be64toh(min_be);

        uint32_t hours_be;
        n = read_exact(fd, &hours_be, sizeof(uint32_t));
        if (n <=0) return -1;
        total += n;
        request->OPTION.cr.TIMING.hours = be32toh(hours_be);
    
        n = read_exact(fd, &request->OPTION.cr.TIMING.days, sizeof(uint8_t));
        if (n<=0) return -1;
        total +=n;
    
        n = read_argument(fd, request);
        if (n <0 ) return -1;
        total += n;
        break;
    case OPCODE_RM:
        uint64_t beTaskId;
        n = read_exact(fd, &beTaskId, sizeof(uint64_t)) ;
        request->OPTION.rm.TASKID = be64toh(beTaskId);
        if (n == 0) {
            return 0;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return 0;
        }
        total = total + n ;
        break ;
    case OPCODE_CB:
        uint64_t m_be; uint32_t h_be;
        n = read_exact(fd, &m_be, sizeof(uint64_t));
        if (n < 0) return -1;
        total += n;
        request->OPTION.cb.TIMING.minutes = be64toh(m_be);
        n = read_exact(fd, &h_be, sizeof(uint32_t));
        if (n<0) return -1;
        total += n;
        request->OPTION.cb.TIMING.hours = be32toh(h_be);
        n = read_exact(fd, &request->OPTION.cb.TIMING.days, sizeof(uint8_t));
        if (n < 0) return -1;
        total +=n;

        uint16_t t_be;
        n = read_exact(fd, &t_be, sizeof(uint16_t));
        if (n <0) return -1;
        total += n;
        request->OPTION.cb.TYPE = be16toh(t_be);

        uint32_t nbr_be;
        n = read_exact(fd, &nbr_be, sizeof(uint32_t));
        if (n<0) return -1;
        total += n;
        request->OPTION.cb.NBTASKS = be32toh(nbr_be);

        request->OPTION.cb.TASKID = malloc(sizeof(uint64_t) * request->OPTION.cb.NBTASKS);
        if (!request->OPTION.cb.TASKID) return -1;
        for (int i =0; i < request->OPTION.cb.NBTASKS; ++i) {
            uint64_t id_be;
            n = read_exact(fd, &id_be, sizeof(uint64_t));
            if (n<0) return -1;
            total += n;
            request->OPTION.cb.TASKID[i] = be64toh(id_be);
        }
        break;

    default:
        return -1 ;
    }
    //printf(" 13.3  %ld octets\n",total) ;
    return total ;
}
//On prend un mot déjà parsé, donc pas d'espace dans c
string init_string(char* c){
    string str;
    if (!c) {
        str.LENGTH = 0;
        str.DATA = NULL;
        return str;
    }
    str.LENGTH = strlen(c);
    str.DATA = malloc(str.LENGTH + 1); // +1 pour '\0'
    if (!str.DATA) {
        str.LENGTH = 0;
        return str;
    }
    memcpy(str.DATA, c, str.LENGTH + 1);
    return str;
}
