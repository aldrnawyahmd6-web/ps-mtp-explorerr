#ifndef PSMTP_AVATAR_USER_H
#define PSMTP_AVATAR_USER_H

#include <stddef.h>

int psmtp_avatar_find_source(char *out_path, size_t out_cap);
int psmtp_avatar_install_user(const char *source_path, char *status_out, size_t status_cap);
int psmtp_avatar_quick_install(char *status_out, size_t status_cap);

#endif
