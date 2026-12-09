/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_SOURCE_H
#define XD_EXTRACTOR_SOURCE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
typedef wchar_t XdSourcePath;
#else
typedef char XdSourcePath;
#endif

#define XD_SOURCE_WINDOW_MAX (1024u * 1024u)

typedef enum XdSourceResult {
    XD_SOURCE_OK = 0,
    XD_SOURCE_INVALID_ARGUMENT,
    XD_SOURCE_BAD_STATE,
    XD_SOURCE_NOT_FOUND,
    XD_SOURCE_ACCESS_DENIED,
    XD_SOURCE_UNSUPPORTED,
    XD_SOURCE_OUT_OF_MEMORY,
    XD_SOURCE_OUT_OF_RANGE,
    XD_SOURCE_LIMIT_EXCEEDED,
    XD_SOURCE_OVERFLOW,
    XD_SOURCE_TRUNCATED,
    XD_SOURCE_READ_IO,
    XD_SOURCE_CHANGED,
    XD_SOURCE_UNSTABLE
} XdSourceResult;

typedef enum XdSourceProfile {
    XD_SOURCE_DIAGNOSTIC,
    XD_SOURCE_REQUIRE_STABLE,
    XD_SOURCE_TRY_READ_LEASE
} XdSourceProfile;

typedef enum XdSourceAssurance {
    XD_SOURCE_UNVERIFIED,
    XD_SOURCE_WINDOWS_SHARED_READ_ONLY,
    XD_SOURCE_READ_LEASE_CANDIDATE
} XdSourceAssurance;

typedef struct XdSourceIdentity {
    uint64_t volume;
    unsigned char file[16];
} XdSourceIdentity;

typedef struct XdSourceInfo {
    uint64_t size;
    XdSourceIdentity identity;
    XdSourceAssurance assurance;
} XdSourceInfo;

struct XdSourceState;
typedef struct XdFileSource {
    struct XdSourceState *state;
} XdFileSource;

#define XD_FILE_SOURCE_INIT { NULL }

/* Initialize fresh storage or use XD_FILE_SOURCE_INIT. A source owns its
 * native resources, must not be copied, and must be closed before reopening.
 * Calls on one instance must be serialized. Instances can be used in parallel.
 * Do not fork a process with a live source. Native paths must be absolute.
 */
void xd_source_init(XdFileSource *source);
XdSourceResult xd_source_open(XdFileSource *source, const XdSourcePath *path,
                              XdSourceProfile profile);
/* Safe after a failed open and on repeated calls. NULL is accepted. */
void xd_source_close(XdFileSource *source);

/* Revalidate the open object, path and active protection before copying the
 * initial metadata. A detected loss or change is terminal, as with check.
 * out remains intact on failure. Success describes the session at this
 * check and does not guarantee future stability.
 */
XdSourceResult xd_source_info(const XdFileSource *source, XdSourceInfo *out);
/* Revalidate the open object and path. require_stable excludes diagnostics
 * and the candidate lease. A detected change or lost guarantee invalidates
 * the session irreversibly and releases native protection.
 */
XdSourceResult xd_source_check(XdFileSource *source, bool require_stable);

/* Both reads require the entire requested range to fit the initial size.
 * A zero-length range through EOF succeeds without I/O and permits NULL
 * dest. Positive transfers require disjoint writable storage of at least
 * length bytes and are limited to XD_SOURCE_WINDOW_MAX.
 *
 * read_some reports the bytes from one successful native transfer, which
 * can be short. Its destination may change on failure. transferred must
 * be non-NULL and disjoint from dest and source, and changes only on success.
 * read_exact stages the requested window and leaves dest intact on failure.
 */
XdSourceResult xd_source_read_some(XdFileSource *source, uint64_t offset,
                                   uint64_t length, void *dest, size_t capacity,
                                   size_t *transferred);
XdSourceResult xd_source_read_exact(XdFileSource *source, uint64_t offset,
                                    uint64_t length, void *dest, size_t capacity);

#endif
