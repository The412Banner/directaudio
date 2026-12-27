/* SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef DA_LAYOUT_H
#define DA_LAYOUT_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* A layout is a speaker mask. WAVEFORMATEXTENSIBLE and AAudio give these positions the same bits, and
 * both interleave in ascending bit order, so one number describes a stream from the game to Android. */
#define DA_FL  0x00001u
#define DA_FR  0x00002u
#define DA_FC  0x00004u
#define DA_LFE 0x00008u
#define DA_BL  0x00010u
#define DA_BR  0x00020u
#define DA_FLC 0x00040u
#define DA_FRC 0x00080u
#define DA_BC  0x00100u
#define DA_SL  0x00200u
#define DA_SR  0x00400u
#define DA_TC  0x00800u
#define DA_TFL 0x01000u
#define DA_TFC 0x02000u
#define DA_TFR 0x04000u
#define DA_TBL 0x08000u
#define DA_TBC 0x10000u
#define DA_TBR 0x20000u

#define DA_STEREO       (DA_FL | DA_FR)
#define DA_POSITIONS    0x3ffffu
#define DA_MAX_CHANNELS 18

#define DA_MINUS_3DB 0.7071f
#define DA_KNEE      0.75f

/* Loud enough to be a speaker feed and not dither or a denormal tail: -60 dBFS. */
#define DA_AUDIBLE 0.001f

static inline int da_channels(uint32_t mask) {
    return __builtin_popcount(mask & DA_POSITIONS);
}

/* Every layout carried here has a left and a right to fold down to. */
static inline uint32_t da_layout_or_stereo(uint32_t mask) {
    return (mask & DA_STEREO) == DA_STEREO && !(mask & ~DA_POSITIONS) ? mask : DA_STEREO;
}

static inline int da_channel_of(uint32_t mask, uint32_t position) {
    return __builtin_popcount(mask & (position - 1));
}

struct da_remix {
    uint32_t from, to;
    int from_channels, to_channels, count;
    struct { uint8_t from, to; float gain; } term[DA_MAX_CHANNELS * 4];
};

/* Where a position goes when the target lacks it: whole to `beside`, else 3 dB down to `a` and `b`. A bass
 * channel has no entry: ITU-R BS.775 leaves it out of a fold. */
static const struct { uint32_t position, beside, a, b; } da_fallback[] = {
    { DA_FC,  0,     DA_FL, DA_FR },
    { DA_BL,  DA_SL, DA_FL, 0 },
    { DA_BR,  DA_SR, DA_FR, 0 },
    { DA_FLC, 0,     DA_FL, 0 },
    { DA_FRC, 0,     DA_FR, 0 },
    { DA_BC,  0,     DA_BL, DA_BR },
    { DA_SL,  DA_BL, DA_FL, 0 },
    { DA_SR,  DA_BR, DA_FR, 0 },
    { DA_TC,  0,     DA_FL, DA_FR },
    { DA_TFL, 0,     DA_FL, 0 },
    { DA_TFC, 0,     DA_FC, 0 },
    { DA_TFR, 0,     DA_FR, 0 },
    { DA_TBL, 0,     DA_BL, 0 },
    { DA_TBC, 0,     DA_BC, 0 },
    { DA_TBR, 0,     DA_BR, 0 },
};

static inline void da_remix_place(struct da_remix *m, int channel, uint32_t position, float gain) {
    size_t i;

    if (m->to & position) {
        m->term[m->count].from = (uint8_t) channel;
        m->term[m->count].to = (uint8_t) da_channel_of(m->to, position);
        m->term[m->count++].gain = gain;
        return;
    }
    for (i = 0; i < sizeof(da_fallback) / sizeof(da_fallback[0]); i++) {
        if (da_fallback[i].position != position) continue;
        if (m->to & da_fallback[i].beside) {
            da_remix_place(m, channel, da_fallback[i].beside, gain);
            return;
        }
        da_remix_place(m, channel, da_fallback[i].a, gain * DA_MINUS_3DB);
        if (da_fallback[i].b) da_remix_place(m, channel, da_fallback[i].b, gain * DA_MINUS_3DB);
        return;
    }
}

/* A single channel plays from the front pair at full level whatever it is called: that is what a mono game sounds like. */
static inline void da_remix_init(struct da_remix *m, uint32_t from, uint32_t to) {
    uint32_t left;
    int channel = 0;

    memset(m, 0, sizeof(*m));
    m->from = from & DA_POSITIONS;
    m->to = da_layout_or_stereo(to);
    m->from_channels = da_channels(from);
    m->to_channels = da_channels(m->to);
    if (m->from_channels == 1) {
        da_remix_place(m, 0, DA_FL, 1.0f);
        da_remix_place(m, 0, DA_FR, 1.0f);
        return;
    }
    for (left = m->from; left; left &= left - 1)
        da_remix_place(m, channel++, left & -left, 1.0f);
}

static inline void da_remix_add(const struct da_remix *m, const float *in, float *out, uint32_t frames) {
    int t;

    for (t = 0; t < m->count; t++) {
        const float *from = in + m->term[t].from;
        float *to = out + m->term[t].to, gain = m->term[t].gain;
        uint32_t i;

        for (i = 0; i < frames; i++)
            to[(size_t) i * m->to_channels] += gain * from[(size_t) i * m->from_channels];
    }
}

/* Whether anything plays that stereo cannot place. The centre does not count: Steam's own mono sounds arrive there. */
static inline int da_has_surround(const float *samples, uint32_t frames, uint32_t mask) {
    uint32_t left = mask & ~(DA_STEREO | DA_FC) & DA_POSITIONS;
    int channels = da_channels(mask);

    for (; left; left &= left - 1) {
        const float *p = samples + da_channel_of(mask, left & -left);
        uint32_t i;

        for (i = 0; i < frames; i++)
            if (p[(size_t) i * channels] > DA_AUDIBLE || p[(size_t) i * channels] < -DA_AUDIBLE) return 1;
    }
    return 0;
}

/* A soft knee, for the sums that go past full scale: untouched below it, never above 1. */
static inline void da_limit(float *p, uint32_t samples) {
    uint32_t i;

    for (i = 0; i < samples; i++) {
        float x = p[i], a = x < 0.0f ? -x : x;

        if (a > DA_KNEE) {
            float t = (a - DA_KNEE) / (1.0f - DA_KNEE);
            float y = DA_KNEE + (1.0f - DA_KNEE) * (t / (1.0f + t));

            p[i] = x < 0.0f ? -y : y;
        }
    }
}

#endif
