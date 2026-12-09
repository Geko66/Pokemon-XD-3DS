#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 XD-3DS contributors

set -euo pipefail
export PATH=/usr/sbin:/usr/bin:/sbin:/bin LC_ALL=C

run() {
    printf '\n$'; printf ' %q' "$@"; printf '\n'
    local status=0
    "$@" || status=$?
    printf 'exit %d\n' "$status"
    return "$status"
}

check_isolation() {
    python3 -c '
import errno
import os
import stat

assert os.geteuid() != 0 and os.geteuid() == os.getuid()
assert os.getegid() != 0 and set(os.getgroups()) <= {os.getegid()}
status = dict(line.rstrip().split(":", 1) for line in open("/proc/self/status") if ":" in line)
for key in ("CapInh", "CapPrm", "CapEff", "CapBnd", "CapAmb"):
    assert int(status[key].strip(), 16) == 0, key
    print(key + ":" + status[key])
assert status["NoNewPrivs"].strip() == "1"
print("NoNewPrivs:" + status["NoNewPrivs"])

assert not set(os.environ).intersection(("WSL_INTEROP", "WSL_DISTRO_NAME", "WSLENV"))
for name in os.listdir("/proc/self/fd"):
    fd = int(name)
    if fd > 2:
        try:
            os.fstat(fd)
        except OSError as exc:
            assert exc.errno == errno.EBADF
        else:
            raise AssertionError(f"descriptor {fd} inherited")
assert os.readlink("/proc/self/fd/0") == "/dev/null"
for fd in (1, 2):
    assert stat.S_ISFIFO(os.fstat(fd).st_mode)
print("Inherited descriptors: stdin /dev/null, stdout/stderr pipes, no other descriptor.")

for prefix in ("", "/proc/self/root", "/proc/1/root"):
    for path in ("/mnt", "/home", "/run/WSL", "/init", "/usr/lib/wsl/drivers"):
        assert not os.path.exists(prefix + path), prefix + path
for line in open("/proc/self/mountinfo"):
    filesystem = line.split(" - ", 1)[1].split()[0]
    assert filesystem not in ("9p", "drvfs"), line
assert {line.split(":")[0].strip() for line in open("/proc/net/dev") if ":" in line} == {"lo"}
assert not os.path.exists("/src/.git")
assert set(os.listdir("/fixtures")) == {"foreign.bin"}
assert os.stat("/work").st_uid == os.geteuid()
print("Windows mounts, Windows interop, host home and host root aliases unavailable.")
'
}

matrix() {
    cd /work
    run id
    [[ $(id -un) = xd3ds-test ]]
    run findmnt -no FSTYPE -T /work
    [[ $(findmnt -no FSTYPE -T /work) = ext4 ]]
    run check_isolation
    export XD_TEST_REQUIRE_LEASE=1 XD_TEST_FOREIGN_SOURCE=/fixtures/foreign.bin
    export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
    export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
    run cmake --version
    run ctest --version
    run gcc -dumpfullversion
    run clang --version
    run make --version

    local compiler mode type sanitizer build any_failure=0
    for compiler in gcc clang; do
        for mode in Debug Release address undefined; do
            type=$mode
            sanitizer=''
            if [[ "$mode" != Debug && "$mode" != Release ]]; then
                type=Debug
                sanitizer=$mode
            fi
            build="/work/$compiler-$mode"
            if run cmake -S /src/tools/extractor -B "$build" -G 'Unix Makefiles' \
                          "-DCMAKE_C_COMPILER=/usr/bin/$compiler" "-DCMAKE_BUILD_TYPE=$type" \
                          "-DXD_EXTRACTOR_SANITIZER=$sanitizer" &&
               run cmake --build "$build" --parallel 4 --verbose &&
               run ctest --test-dir "$build" --output-on-failure --verbose; then
                printf 'MATRIX %s %s PASS\n' "$compiler" "$mode"
            else
                printf 'MATRIX %s %s FAIL\n' "$compiler" "$mode"
                any_failure=1
            fi
        done
    done
    return "$any_failure"
}

enter_namespace() {
    local sandbox=$1 uid=$2 gid=$3 old_mount=$4 old_pid=$5 old_net=$6
    [[ $EUID -eq 0 && "$sandbox" == /home/.xd3ds-io031-test.* ]]
    [[ $(readlink /proc/self/ns/mnt) != "$old_mount" &&
       $(readlink /proc/self/ns/pid) != "$old_pid" &&
       $(readlink /proc/self/ns/net) != "$old_net" ]]
    cd /
    run mount --bind "$sandbox" "$sandbox"
    # A nonrecursive bind includes the Linux toolchain without its submounts.
    run mount --bind /usr "$sandbox/usr"
    run mount -o remount,bind,ro,nosuid,nodev "$sandbox/usr"
    if [[ -d "$sandbox/usr/lib/wsl" ]]; then
        run mount -t tmpfs -o mode=000,ro,nosuid,nodev,noexec,size=64k tmpfs "$sandbox/usr/lib/wsl"
    fi
    run mount -t proc -o nosuid,nodev,noexec proc "$sandbox/proc"
    for device in null zero urandom; do
        run mount --bind "/dev/$device" "$sandbox/dev/$device"
    done

    # Drop every inherited fd other than the verified output pipes before
    # entering the isolated root. Python is only a test launcher dependency.
    exec /usr/bin/python3 - "$sandbox" "$uid" "$gid" <<'PY'
import errno
import os
import stat
import sys

root, uid, gid = sys.argv[1:]
assert all(stat.S_ISFIFO(os.fstat(fd).st_mode) for fd in (1, 2))
for name in os.listdir("/proc/self/fd"):
    fd = int(name)
    if fd > 2:
        try:
            os.close(fd)
        except OSError as error:
            if error.errno != errno.EBADF:
                raise
os.chroot(root)
os.chdir("/")
null = os.open("/dev/null", os.O_RDONLY)
if null != 0:
    os.dup2(null, 0)
    os.close(null)
os.set_inheritable(0, True)
program = "/usr/bin/setpriv"
args = [program, "--reuid=" + uid, "--regid=" + gid, "--clear-groups", "--no-new-privs",
        "--inh-caps=-all", "--ambient-caps=-all", "--bounding-set=-all", "--",
        "/usr/bin/bash", "/verify.sh", "matrix"]
os.execve(program, args, {"PATH": "/usr/bin:/bin", "HOME": "/work", "LC_ALL": "C"})
PY
}

launch() {
    [[ $# -eq 1 && $EUID -eq 0 ]] || {
        printf 'Usage: bash run_linux_isolated.sh ABSOLUTE_REPOSITORY_PATH (as WSL root)\n' >&2
        return 2
    }
    local repo uid gid sandbox rel link
    repo=$(realpath -e -- "$1")
    uid=$(id -u xd3ds-test)
    gid=$(id -g xd3ds-test)
    [[ "$uid" -gt 0 && "$gid" -gt 0 && $(id -G xd3ds-test) = "$gid" ]]
    [[ $(findmnt -no FSTYPE -T /home) = ext4 ]]
    sandbox=$(mktemp -d /home/.xd3ds-io031-test.XXXXXXXX)
    [[ $(realpath -- "$sandbox") == "$sandbox" && "$sandbox" == /home/.xd3ds-io031-test.* ]]
    trap "$(printf 'rm -rf --one-file-system -- %q' "$sandbox")" EXIT
    chmod 0755 "$sandbox"
    install -d -m 0755 "$sandbox"/{usr,proc,dev,etc,fixtures}
    install -d -m 1777 "$sandbox/tmp"
    install -d -m 0700 -o "$uid" -g "$gid" "$sandbox/work"
    for link in bin sbin lib lib64; do
        [[ $(readlink "/$link") == "usr/$link" ]]
        ln -s "usr/$link" "$sandbox/$link"
    done
    for rel in null zero urandom; do
        touch "$sandbox/dev/$rel"
    done
    printf 'root:x:0:0::/:/usr/sbin/nologin\nxd3ds-test:x:%s:%s::/work:/usr/sbin/nologin\n' "$uid" "$gid" > "$sandbox/etc/passwd"
    printf 'root:x:0:\nxd3ds-test:x:%s:\n' "$gid" > "$sandbox/etc/group"
    printf 'passwd: files\ngroup: files\nhosts: files\n' > "$sandbox/etc/nsswitch.conf"
    printf 'synthetic foreign file\n' > "$sandbox/fixtures/foreign.bin"
    chmod 0644 "$sandbox/fixtures/foreign.bin"
    install -m 0644 "$0" "$sandbox/verify.sh"

    cd "$repo"
    for rel in tools/extractor/CMakeLists.txt tools/extractor/include/*.h \
               tools/extractor/src/io/*.[ch] tools/extractor/src/session/*.c \
               tools/extractor/tests/io/CMakeLists.txt tools/extractor/tests/io/*.[ch] \
               source/core/xd_binary_reader.[ch]; do
        [[ -f "$rel" && ! -L "$rel" ]]
        install -D -m 0644 "$rel" "$sandbox/src/$rel"
    done
    cd /
    run unshare --mount --pid --fork --net --propagation private -- \
        /usr/bin/env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin LC_ALL=C \
        /usr/bin/bash "$sandbox/verify.sh" enter "$sandbox" "$uid" "$gid" \
        "$(readlink /proc/self/ns/mnt)" "$(readlink /proc/self/ns/pid)" \
        "$(readlink /proc/self/ns/net)" 2>&1 | cat
}

case "${1:-}" in
    enter) shift; enter_namespace "$@" ;;
    matrix) matrix ;;
    *) launch "$@" ;;
esac
