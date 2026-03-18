#include "../../include/run.h"
#include <stdint.h>
#include <stdlib.h>

struct run* new_run(int64_t t, uint16_t ex){
    struct run * r;
    r = malloc(sizeof(struct run));
    r->time = t;
    r->exitcode = ex;
    return r;
}
