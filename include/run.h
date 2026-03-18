#ifndef RUN_H
#define RUN_H

#include <stdint.h>
#include <stdio.h>

struct run{
    int64_t time;
    uint16_t exitcode;
};


struct run* new_run(int64_t t, uint16_t ex);
#endif