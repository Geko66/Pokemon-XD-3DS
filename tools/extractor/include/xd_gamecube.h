/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_GAMECUBE_H
#define XD_EXTRACTOR_GAMECUBE_H

#include "xd_disc.h"
#include "xd_fst.h"

#define XD_GC_NOMINAL_SIZE UINT64_C(0x57058000)
#define XD_GC_TITLE_BYTES 0x3e0u

typedef enum XdGcCode {
    XD_GC_OK = 0,
    XD_GC_INVALID_ARGUMENT,
    XD_GC_BAD_STATE,
    XD_GC_UNRECOGNIZED,
    XD_GC_UNSUPPORTED,
    XD_GC_MALFORMED,
    XD_GC_AMBIGUOUS_LAYOUT,
    XD_GC_MISSING_METADATA,
    XD_GC_OUT_OF_RANGE,
    XD_GC_LIMIT_EXCEEDED,
    XD_GC_OUT_OF_MEMORY,
    XD_GC_DISC_ERROR
} XdGcCode;

typedef struct XdGcResult {
    XdGcCode code;
    XdDiscResult disc_error;     /* Meaningful only for XD_GC_DISC_ERROR. */
} XdGcResult;

typedef enum XdGcRegion {
    XD_GC_REGION_UNKNOWN,
    XD_GC_REGION_EUROPE,
    XD_GC_REGION_USA,
    XD_GC_REGION_JAPAN
} XdGcRegion;

typedef enum XdGcEdition {
    XD_GC_UNKNOWN_ID,
    XD_GC_UNSUPPORTED_REVISION,
    XD_GC_RECOGNIZED_EDITION
} XdGcEdition;

typedef struct XdGcHeader {
    unsigned char disc_id[6];   /* Game code followed by the two maker bytes. */
    uint8_t disc_number;
    uint8_t revision;
    uint32_t wii_magic;
    uint32_t gamecube_magic;
    unsigned char title[XD_GC_TITLE_BYTES];
    size_t title_length;       /* Before first zero, or the full field length. */
    bool title_terminated;
    uint32_t dol_offset;
    uint32_t fst_offset;
    uint32_t fst_size;
    uint32_t fst_max_size;
    XdGcRegion region;
    XdGcEdition edition;
} XdGcHeader;

typedef struct XdGcRange {
    uint64_t offset;
    uint64_t size;
} XdGcRange;

typedef struct XdGcInfo {
    XdGcHeader header;
    XdDiscInfo disc;           /* Physical/logical sizes, map and NKit separately. */
    uint64_t nominal_size;
    uint64_t requested_ciso_size;   /* Unspecified for explicit ISO. */
    uint32_t bi2_region_code;
    XdGcRegion bi2_region;
    bool bi2_matches_id;       /* True only when both regions are recognized and agree. */
    XdGcRange boot;
    XdGcRange bi2;
    XdGcRange apploader;
    XdGcRange dol;             /* Bounding extent, including any section gaps. */
    XdGcRange fst;
    XdGcRange names;
    XdFstCounts counts;
} XdGcInfo;

struct XdGcState;
typedef struct XdGcImage {
    struct XdGcState *state;
} XdGcImage;

#define XD_GC_IMAGE_INIT { NULL }

/* Header-only recognition over a caller-owned view. Entire boot header must
 * be stored. Success identifies GameCube magic and raw fields, independently
 * of the conventional size policy and full structural validation.
 */
XdGcResult xd_gc_read_header(XdDisc *disc, XdGcHeader *out);

/* Initialize fresh storage, or use XD_GC_IMAGE_INIT. An image owns its disc
 * view, must not be copied, and requires serialized calls per instance.
 * Distinct images can be used in parallel. Close before fork or reopening.
 */
void xd_gc_init(XdGcImage *image);
void xd_gc_close(XdGcImage *image);

/* Open the full conventional profile and validate all metadata. NULL limits
 * use XD_FST_LIMITS_DEFAULT. Explicit limits must be positive and at or below
 * the defaults. A failed open of a closed image leaves it closed.
 * Valid structure does not verify game compatibility, authenticity or payloads.
 */
XdGcResult xd_gc_open(XdGcImage *image, const XdSourcePath *path, XdSourceProfile profile,
                      XdDiscFormat format, const XdFstLimits *limits);

/* Forward stability requirements to the disc. Other queries revalidate with
 * require_stable=false. Outputs stay intact on failure. Entries are in FST
 * pre-order from index zero. Borrowed names remain readable until close, but
 * are historical bytes after a later source change, not fresh evidence.
 */
XdGcResult xd_gc_check(XdGcImage *image, bool require_stable);
XdGcResult xd_gc_info(XdGcImage *image, XdGcInfo *out);
XdGcResult xd_gc_entry(XdGcImage *image, uint32_t index, XdFstEntry *out);

#endif
