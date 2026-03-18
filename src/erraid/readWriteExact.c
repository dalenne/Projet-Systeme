#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include "../../include/readWriteExact.h"



ssize_t read_exact(int fd, void *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = read(fd, (char*)buf + total, len - total);
        if (n > 0) {
            total += n;
        } else if (n == 0) {
            // EOF
            break;
        } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0; // rien à lire pour le moment
        } else {
            return -1; // erreur
        }
    }
    return total;
}

ssize_t write_exact(int fd, void *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, (char*)buf + total, len - total);
        if (n > 0) {
            total += n;
        } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
            continue; // FIFO pleine → réessayer
        } else {
            return -1; // erreur
        }
    }
    return total;
}