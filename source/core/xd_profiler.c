/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "core/xd_profiler.h"

#include <string.h>

void xd_frame_stats_init(XdFrameStats *stats)
{
    memset(stats, 0, sizeof(*stats));
}

void xd_frame_stats_push(XdFrameStats *stats, uint32_t frame_us)
{
    stats->samples_us[stats->next] = frame_us;
    stats->next = (stats->next + 1u) % XD_FRAME_HISTORY;
    if (stats->count < XD_FRAME_HISTORY) {
        stats->count++;
    }
}

void xd_frame_stats_summarize(const XdFrameStats *stats, XdFrameSummary *out)
{
    memset(out, 0, sizeof(*out));
    if (stats->count == 0) {
        return;
    }

    uint64_t sum = 0;
    uint32_t min_us = UINT32_MAX;
    uint32_t max_us = 0;
    for (uint32_t i = 0; i < stats->count; ++i) {
        uint32_t v = stats->samples_us[i];
        sum += v;
        if (v < min_us) {
            min_us = v;
        }
        if (v > max_us) {
            max_us = v;
        }
    }

    out->samples = stats->count;
    out->min_us = min_us;
    out->max_us = max_us;
    out->avg_us = (uint32_t)(sum / stats->count);
    out->fps = (out->avg_us > 0) ? 1000000.0f / (float)out->avg_us : 0.0f;
}

void xd_prof_init(XdProfiler *prof, uint32_t window_frames)
{
    memset(prof, 0, sizeof(*prof));
    prof->window_frames = (window_frames == 0) ? 1u : window_frames;
}

int xd_prof_register(XdProfiler *prof, const char *name)
{
    if (prof->section_count >= XD_PROF_MAX_SECTIONS) {
        return -1;
    }
    int id = (int)prof->section_count++;
    prof->sections[id].name = name;
    return id;
}

void xd_prof_begin(XdProfiler *prof, int id, uint64_t now_us)
{
    if (id < 0 || (uint32_t)id >= prof->section_count) {
        return;
    }
    prof->sections[id].begin_us = now_us;
}

void xd_prof_end(XdProfiler *prof, int id, uint64_t now_us)
{
    if (id < 0 || (uint32_t)id >= prof->section_count) {
        return;
    }
    XdProfSection *s = &prof->sections[id];
    if (now_us >= s->begin_us) {
        s->frame_us += (uint32_t)(now_us - s->begin_us);
    }
}

void xd_prof_end_frame(XdProfiler *prof)
{
    for (uint32_t i = 0; i < prof->section_count; ++i) {
        XdProfSection *s = &prof->sections[i];
        s->last_us = s->frame_us;
        s->window_sum_us += s->frame_us;
        s->window_frames++;
        s->frame_us = 0;
        if (s->window_frames >= prof->window_frames) {
            s->avg_us = (uint32_t)(s->window_sum_us / s->window_frames);
            s->window_sum_us = 0;
            s->window_frames = 0;
        }
    }
}
