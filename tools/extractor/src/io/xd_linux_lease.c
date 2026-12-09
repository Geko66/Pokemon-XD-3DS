/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_linux_lease.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <sys/signalfd.h>
#include <unistd.h>

struct XdLinuxLease {
    int fd;
    pthread_t thread;
    pthread_mutex_t startup_mutex;
    pthread_cond_t startup_condition;
    bool started;
    bool acquired;
    atomic_bool stopping;
    atomic_bool broken;
};

static int open_break_notifier(int fd)
{
    sigset_t signals;
    if (sigemptyset(&signals) == -1 || sigaddset(&signals, SIGIO) == -1 ||
        pthread_sigmask(SIG_BLOCK, &signals, NULL) != 0) {
        return -1;
    }
    int notifier = signalfd(-1, &signals, SFD_CLOEXEC | SFD_NONBLOCK);
    if (notifier == -1) {
        return -1;
    }
    struct f_owner_ex owner = {.type = F_OWNER_TID, .pid = gettid()};
    struct f_owner_ex confirmed;
    /* Use the default SIGIO, directed only to this worker. No process-wide
     * handler or queued signal with a process-directed fallback is installed.
     */
    if (fcntl(fd, F_SETOWN_EX, &owner) == -1 || fcntl(fd, F_GETOWN_EX, &confirmed) == -1 ||
        confirmed.type != owner.type || confirmed.pid != owner.pid ||
        fcntl(fd, F_GETSIG) != 0 || fcntl(fd, F_SETLEASE, F_RDLCK) == -1) {
        (void)close(notifier);
        return -1;
    }
    return notifier;
}

static void *monitor_lease(void *arg)
{
    XdLinuxLease *lease = arg;
    int notifier = open_break_notifier(lease->fd);
    (void)pthread_mutex_lock(&lease->startup_mutex);
    lease->acquired = notifier != -1;
    lease->started = true;
    (void)pthread_cond_signal(&lease->startup_condition);
    (void)pthread_mutex_unlock(&lease->startup_mutex);
    if (notifier == -1) {
        return NULL;
    }

    struct pollfd event = {.fd = notifier, .events = POLLIN};
    while (!atomic_load(&lease->stopping)) {
        /* The timeout bounds shutdown and checks for loss independently of
         * notification delivery. It is not the kernel's lease-break timeout.
         */
        int status = poll(&event, 1, 50);
        if (status == -1 && errno == EINTR) {
            continue;
        }
        if (status != 0 || fcntl(lease->fd, F_GETLEASE) != F_RDLCK) {
            atomic_store(&lease->broken, true);
            break;
        }
    }

    (void)fcntl(lease->fd, F_SETLEASE, F_UNLCK);
    (void)close(notifier);
    return NULL;
}

bool xd_linux_lease_start(int fd, XdLinuxLease **out)
{
    XdLinuxLease *lease = calloc(1, sizeof(*lease));
    if (lease == NULL) {
        return false;
    }
    lease->fd = fd;
    atomic_init(&lease->broken, false);
    atomic_init(&lease->stopping, false);
    if (pthread_mutex_init(&lease->startup_mutex, NULL) != 0) {
        free(lease);
        return false;
    }
    if (pthread_cond_init(&lease->startup_condition, NULL) != 0) {
        (void)pthread_mutex_destroy(&lease->startup_mutex);
        free(lease);
        return false;
    }
    (void)pthread_mutex_lock(&lease->startup_mutex);
    int status = pthread_create(&lease->thread, NULL, monitor_lease, lease);
    if (status == 0) {
        while (!lease->started) {
            (void)pthread_cond_wait(&lease->startup_condition, &lease->startup_mutex);
        }
    }
    (void)pthread_mutex_unlock(&lease->startup_mutex);
    bool acquired = lease->acquired;
    (void)pthread_cond_destroy(&lease->startup_condition);
    (void)pthread_mutex_destroy(&lease->startup_mutex);
    if (!acquired) {
        if (status == 0) {
            (void)pthread_join(lease->thread, NULL);
        }
        free(lease);
        return false;
    }
    *out = lease;
    return true;
}

bool xd_linux_lease_intact(const XdLinuxLease *lease)
{
    return !atomic_load(&lease->broken) && fcntl(lease->fd, F_GETLEASE) == F_RDLCK &&
           !atomic_load(&lease->broken);
}

void xd_linux_lease_stop(XdLinuxLease *lease)
{
    if (lease != NULL) {
        atomic_store(&lease->stopping, true);
        (void)pthread_join(lease->thread, NULL);
        free(lease);
    }
}
