/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
/*
 * xd_profiler.h — Lightweight CPU section profiler and frame statistics (CORE).
 *
 * Platform-independent: the caller supplies microsecond timestamps (on 3DS
 * they come from svcGetSystemTick via the platform layer). No allocation:
 * all storage is fixed-size and lives inside the structs.
 *
 * GPU timings are NOT measured here; the graphics backend reports them
 * (citro3d C3D_GetDrawingTime / C3D_GetProcessingTime) through XdGpuStats.
 */
#ifndef XD_CORE_PROFILER_H
#define XD_CORE_PROFILER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define XD_FRAME_HISTORY 120u   /* frames kept for min/avg/max */
#define XD_PROF_MAX_SECTIONS 8u

/* Rolling window of frame durations. */
typedef struct XdFrameStats {
    uint32_t samples_us[XD_FRAME_HISTORY];
    uint32_t count;   /* valid samples, <= XD_FRAME_HISTORY */
    uint32_t next;    /* ring-buffer write index */
} XdFrameStats;

typedef struct XdFrameSummary {
    uint32_t min_us;
    uint32_t max_us;
    uint32_t avg_us;
    uint32_t samples;
    float fps;        /* 1e6 / avg_us; 0 when there are no samples */
} XdFrameSummary;

void xd_frame_stats_init(XdFrameStats *stats);
void xd_frame_stats_push(XdFrameStats *stats, uint32_t frame_us);
void xd_frame_stats_summarize(const XdFrameStats *stats, XdFrameSummary *out);

/* Named CPU sections, accumulated per frame and averaged over a window. */
typedef struct XdProfSection {
    const char *name;      /* static string, not owned */
    uint64_t begin_us;
    uint32_t frame_us;     /* accumulated during the current frame */
    uint32_t last_us;      /* value of the last finished frame */
    uint64_t window_sum_us;
    uint32_t window_frames;
    uint32_t avg_us;       /* average over the last finished window */
} XdProfSection;

typedef struct XdProfiler {
    XdProfSection sections[XD_PROF_MAX_SECTIONS];
    uint32_t section_count;
    uint32_t window_frames; /* frames per averaging window */
} XdProfiler;

void xd_prof_init(XdProfiler *prof, uint32_t window_frames);

/* Registers a section and returns its id, or -1 when the table is full. */
int xd_prof_register(XdProfiler *prof, const char *name);

void xd_prof_begin(XdProfiler *prof, int id, uint64_t now_us);
void xd_prof_end(XdProfiler *prof, int id, uint64_t now_us);

/* Closes the current frame: moves frame_us into last_us and the window. */
void xd_prof_end_frame(XdProfiler *prof);

#ifdef __cplusplus
}
#endif

#endif /* XD_CORE_PROFILER_H */
