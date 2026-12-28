/* SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef DA_SPEAKERS_H
#define DA_SPEAKERS_H

#include <aaudio/AAudio.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/inotify.h>
#include <unistd.h>

#include "da_layout.h"

/* Android 12L is the first that takes speaker positions here, and the first with a spatializer to give them to. */
static inline void da_ask_for_speakers(AAudioStreamBuilder *builder, uint32_t speakers) {
    if (speakers != DA_STEREO) {
        if (__builtin_available(android 32, *)) {
            AAudioStreamBuilder_setChannelMask(builder, speakers);
            return;
        }
    }
    AAudioStreamBuilder_setChannelCount(builder, 2);
}

static inline uint32_t da_speakers_of(AAudioStream *aq) {
    if (AAudioStream_getChannelCount(aq) > 2) {
        if (__builtin_available(android 32, *)) return AAudioStream_getChannelMask(aq);
    }
    return DA_STEREO;
}

/* A stream Android would not open with other speakers is asked for again after this long. */
#define DA_LAYOUT_RETRY_NS 2000000000ull

/* Readable when the app may have written the file at `path` again. It is replaced whole, so its folder is watched.
 * -1 without a path, or when Android allows no more watches. */
static inline int da_watch_speakers(const char *path) {
    const char *name = path ? strrchr(path, '/') : NULL;
    char folder[512];
    int fd;

    if (!name || name == path || (size_t) (name - path) >= sizeof(folder)) return -1;
    memcpy(folder, path, (size_t) (name - path));
    folder[name - path] = 0;
    fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (fd >= 0 && inotify_add_watch(fd, folder, IN_CLOSE_WRITE | IN_MOVED_TO | IN_DELETE) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static inline void da_clear_watch(int fd) {
    char events[4096];

    while (read(fd, events, sizeof(events)) > 0) { }
}

/* The speakers Android renders on the current route, as the app last wrote them. */
static inline uint32_t da_read_speakers(const char *path) {
    FILE *file = path ? fopen(path, "r") : NULL;
    unsigned int speakers = 0;

    if (!file) return DA_STEREO;
    if (fscanf(file, "%u", &speakers) != 1) speakers = 0;
    fclose(file);
    return da_layout_or_stereo(speakers);
}

#endif
