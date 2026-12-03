#include "avatar_user.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int avatar_file_valid(const char *path) {
    struct stat st;
    if (!path || !path[0]) return 0;
    if (stat(path, &st) != 0) return 0;
    if (!S_ISREG(st.st_mode)) return 0;
    return st.st_size > 0;
}

static void avatar_ensure_parent_dir(const char *dst_path) {
    char buf[512];
    char *slash;
    if (!dst_path || !dst_path[0]) return;
    snprintf(buf, sizeof(buf), "%s", dst_path);
    slash = strrchr(buf, '/');
    if (slash && slash != buf) {
        *slash = '\0';
        (void)mkdir(buf, 0777);
    }
}

static int avatar_copy_atomic(const char *src, const char *dst) {
    FILE *in = NULL;
    FILE *out = NULL;
    char tmp[540];
    unsigned char chunk[16384];
    size_t n;
    int ok = 0;

    if (!avatar_file_valid(src) || !dst || !dst[0]) return 0;

    avatar_ensure_parent_dir(dst);
    snprintf(tmp, sizeof(tmp), "%s.tmp", dst);

    in = fopen(src, "rb");
    if (!in) return 0;

    out = fopen(tmp, "wb");
    if (!out) {
        fclose(in);
        return 0;
    }

    ok = 1;
    while ((n = fread(chunk, 1, sizeof(chunk), in)) > 0) {
        if (fwrite(chunk, 1, n, out) != n) {
            ok = 0;
            break;
        }
    }

    if (ferror(in)) ok = 0;
    if (fflush(out) != 0) ok = 0;
    if (ok) {
        int fd = fileno(out);
        if (fd >= 0 && fsync(fd) != 0) ok = 0;
    }

    fclose(in);
    if (fclose(out) != 0) ok = 0;

    if (!ok) {
        (void)unlink(tmp);
        return 0;
    }

    if (rename(tmp, dst) != 0) {
        (void)unlink(tmp);
        return 0;
    }

    (void)chmod(dst, 0666);
    return 1;
}

int psmtp_avatar_find_source(char *out_path, size_t out_cap) {
    static const char *const candidates[] = {
        "/data/AVATARS/user_avatar.png",
        "/data/AVATARS/avatar.png",
        "/data/psmtp/avatars/user_avatar.png",
        "/data/psmtp/avatars/avatar.png",
        "/mnt/usb0/AVATARS/user_avatar.png",
        "/mnt/usb0/AVATARS/avatar.png",
        NULL
    };
    size_t i;

    if (!out_path || out_cap == 0) return 0;
    out_path[0] = '\0';

    for (i = 0; candidates[i] != NULL; ++i) {
        if (avatar_file_valid(candidates[i])) {
            snprintf(out_path, out_cap, "%s", candidates[i]);
            return 1;
        }
    }
    return 0;
}

int psmtp_avatar_install_user(const char *source_path, char *status_out, size_t status_cap) {
    static const char *const targets[] = {
        "/data/AVATARS/active_user.png",
        "/data/psmtp/avatars/active_user.png",
        NULL
    };
    size_t i;
    int copied = 0;

    if (status_out && status_cap > 0) status_out[0] = '\0';

    if (!avatar_file_valid(source_path)) {
        if (status_out && status_cap > 0) {
            snprintf(status_out, status_cap, "Avatar source not found or empty: %s",
                     source_path ? source_path : "(null)");
        }
        return -1;
    }

    for (i = 0; targets[i] != NULL; ++i) {
        if (avatar_copy_atomic(source_path, targets[i])) {
            copied++;
        }
    }

    if (copied <= 0) {
        if (status_out && status_cap > 0) {
            snprintf(status_out, status_cap, "Failed to install avatar (errno=%d). Check /data permissions.", errno);
        }
        return -2;
    }

    if (status_out && status_cap > 0) {
        snprintf(status_out, status_cap, "User avatar installed from %s.", source_path);
    }
    return 0;
}

int psmtp_avatar_quick_install(char *status_out, size_t status_cap) {
    char src[512];
    if (!psmtp_avatar_find_source(src, sizeof(src))) {
        if (status_out && status_cap > 0) {
            snprintf(status_out, status_cap, "No avatar PNG found in /data/AVATARS/ or /data/psmtp/avatars/.");
        }
        return -1;
    }
    return psmtp_avatar_install_user(src, status_out, status_cap);
}
