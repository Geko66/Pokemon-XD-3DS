/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_LZSS_FSYS_H
#define XD_EXTRACTOR_LZSS_FSYS_H

#include "xd_fsys.h"
#include "xd_lzss.h"

typedef enum XdLzssFsysCode {
    XD_LZSS_FSYS_OK = 0,
    XD_LZSS_FSYS_INVALID_ARGUMENT,
    XD_LZSS_FSYS_VIEW_ERROR,
    XD_LZSS_FSYS_NOT_LZSS,
    XD_LZSS_FSYS_NOT_STORED,
    XD_LZSS_FSYS_DISC_ERROR,
    XD_LZSS_FSYS_DECODE_ERROR
} XdLzssFsysCode;

typedef struct XdLzssFsysResult {
    XdLzssFsysCode code;
    /* Nested results describe attempted stages, including on final check failure.
     * Only the outer status determines whether output can be accepted.
     */
    XdLzssResult decode;
    XdFsysResult fsys_error;
    XdDiscResult disc_error;
} XdLzssFsysResult;

/* The FSYS view belongs to the exact disc object passed when opening it.
 * Pass that same object to every dependent operation. Keep it open and
 * associated with the same source throughout the lifetime of the view and
 * dependent operations. Do not substitute another disc object or close and
 * reopen the borrowed object on a different source while views depend on it.
 * A matching member header does not prove source identity. The implementation
 * does not guarantee detection of every violation of this precondition.
 * Serialize calls and do not fork while the handles are open. Sink calls
 * must observe the same borrowing and output rules as xd_lzss_decode_to.
 *
 * Only fully stored LZSS members are supported. require_stable is forwarded
 * to the underlying source checks. Without this requirement, successful
 * decoding of a diagnostic source does not confer stability.
 */
XdLzssFsysResult xd_lzss_decode_member(XdFsys *fsys, XdDisc *disc, uint32_t index,
                                     bool require_stable, XdLzssSink sink,
                                     XdLzssLimits limits);

#endif
