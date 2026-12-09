/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#ifndef XD_EXTRACTOR_LINUX_LEASE_H
#define XD_EXTRACTOR_LINUX_LEASE_H

#include <stdbool.h>

typedef struct XdLinuxLease XdLinuxLease;

/* Borrow fd until stop. The caller serializes control operations. */
bool xd_linux_lease_start(int fd, XdLinuxLease **out);
bool xd_linux_lease_intact(const XdLinuxLease *lease);
void xd_linux_lease_stop(XdLinuxLease *lease);

#endif
