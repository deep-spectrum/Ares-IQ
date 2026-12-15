/**
 * @file posix_utils.c
 *
 * @brief
 *
 * @date 12/15/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#define _GNU_SRC

#include <ares-iq/signal-hound/posix_utils.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#define WRITE_OPEN_FLAGS (O_WRONLY | O_CREAT | O_TRUNC)
#define WRITE_DIRECT_OPEN_FLAGS (WRITE_OPEN_FLAGS | O_DIRECT)
#define WRITE_PERMS (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH)

int open_fd(const char *file, bool direct) {
    if (direct) {
        return open(file, WRITE_DIRECT_OPEN_FLAGS, WRITE_PERMS);
    }

    return open(file, WRITE_OPEN_FLAGS, WRITE_PERMS);
}

int close_fd(int fd) { return close(fd); }
