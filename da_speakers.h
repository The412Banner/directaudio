/* SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef DA_SPEAKERS_H
#define DA_SPEAKERS_H

#include <aaudio/AAudio.h>
#include <stdint.h>
#include <stdio.h>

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
