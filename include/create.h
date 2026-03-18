#ifndef CREATE_H
#define CREATE_H

#include <stdint.h>
#include "request.h"

arguments argForCreate(int argc, char *argv[], int optind);
int write_argument(int, request);
int read_argument(int, request*);


#endif