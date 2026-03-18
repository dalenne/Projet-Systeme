#ifndef REQUEST_H
#define REQUEST_H

#include <stdint.h>
#include <unistd.h>

#define SI_OCTET 0x5349
#define SQ_OCTET 0x5351
#define PL_OCTET 0x504c
#define IF_OCTET 0x4946

#define OPCODE_LS 0x4c53 // LIST
#define OPCODE_CR 0x4352 // CREATE
#define OPCODE_CB 0x4342 // COMBINE
#define OPCODE_RM 0x524d // REMOVE
#define OPCODE_TX 0x5458 // TIMES EXITCODES
#define OPCODE_SO 0x534f // STDOUT
#define OPCODE_SE 0x5345 // STDERR
#define OPCODE_TM 0x4b49 // TERMINATE

typedef struct string {
    uint32_t LENGTH ; // la longueur du string
    uint8_t *DATA ; // chaque "char"
} string ;

typedef struct timing {
    uint64_t minutes;
    uint32_t hours;
    uint8_t days; 
}timing ;

// type pr stocker les arguments de la commande
typedef struct arguments {
    uint32_t ARGC ; // nbr d'arguments
    string * ARGV; // "tableau" de string
} arguments ;

typedef struct combinaison_cmd // pour une combinaison de commandes
{
    uint32_t NBRCMDS ; // nbr de cmd 
    struct command ** CMD ; // "tableau" des commandes
}combinaison_cmd;

// type pr stocker la commande
typedef struct command {
    uint16_t TYPE ;
    union commands 
    {
        struct SI // pour une commande simple
        {
            arguments arguments ;
        } SI;
        struct combinaison_cmd combinaison_cmd;
        
    }commands;
    
} command ;

// pour avoir les bonnes données selon le "type" de requête
typedef struct request {
    uint16_t OPCODE ; // pr savoir quelle opération est demandée au serveur
    union option
    {
        /* struct // pr LIST ou TERMINATE
        // {
            
        // } ls, tm; */
        struct cr // pr CREATE
        {
            timing TIMING ;
            arguments ARGUMENTS;
        }cr;
        struct cb // pr COMBINE
        {
            timing TIMING ;
            uint16_t TYPE ; // type de combinaison
            uint32_t NBTASKS ; // nbr de tâches à combiner
            uint64_t * TASKID ; // id des tâches à combiner
        }cb;
        struct 
        {
            uint64_t TASKID ; // id des tâches 
        }rm, tx, so, se;
    }OPTION;
} request ;
string init_string(char * c);
request init_request(int argc, char *argv[]);
ssize_t write_request(request request, int fd) ;
ssize_t read_request(request * request, int fd) ;

#endif
