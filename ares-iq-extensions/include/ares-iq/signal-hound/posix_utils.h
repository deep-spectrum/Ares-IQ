/**
 * @file posix_utils.h
 *
 * @brief
 *
 * @date 12/15/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_POSIX_UTILS_H
#define ARES_POSIX_UTILS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

int open_fd(const char *file, bool direct);
int close_fd(int fd);

#ifdef __cplusplus
}
#endif

#endif // ARES_POSIX_UTILS_H
