#!/usr/bin/env bash
# Build mini-daw's .deb as CI does: in an Ubuntu 24.04 container (P37), so it
# installs on Debian 13 and Ubuntu 24.04 / 26.04. Runs the tests, cpack and
# lintian (with umask 002, to catch folder modes). With --checks also the
# P37a checks: an rc package version, a refused version, and the same doc
# files from a second configure.
#
#   tools/deb/build_in_container.sh <out-dir> [--checks]
#
# Needs podman. The source tree is mounted read-only; the build stays in the
# container; the .deb is copied to <out-dir>. The host's CA bundle is mounted
# too (networks that inspect HTTPS, see CLAUDE.md).
set -euo pipefail

IMAGE="docker.io/library/ubuntu:24.04@sha256:168a88cc61bdd95c8f871e3903d4e0a525e340c2b28a70dadd6d1503ecc7c391"  # 24.04, as in build.yml

if [ "${1:-}" != "--inside" ]; then
    [ $# -ge 1 ] || { echo "usage: $0 <out-dir> [--checks]" >&2; exit 2; }
    out="$(realpath -m "$1")"; mkdir -p "$out"
    src="$(cd "$(dirname "$0")/../.." && pwd)"
    exec podman run --rm -v "$src":/src:ro,Z -v "$out":/out:Z \
        -v /etc/ssl/certs/ca-certificates.crt:/host-ca.crt:ro \
        -e CHECKS="${2:-}" "$IMAGE" bash /src/tools/deb/build_in_container.sh --inside
fi

# --- inside the container ------------------------------------------------------
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends build-essential cmake git ca-certificates ninja-build \
    libasound2-dev libpulse-dev xorg-dev libgl-dev python3 dpkg-dev file lintian xvfb libxml2-utils >/dev/null 2>&1
cp /host-ca.crt /etc/ssl/certs/ca-certificates.crt
SOURCE_DATE_EPOCH="$(git -c safe.directory=/src -C /src log -1 --format=%ct)"
export SOURCE_DATE_EPOCH
umask 002
version="$(sed -n 's/^ *VERSION \([0-9.]*\)$/\1/p' /src/CMakeLists.txt | head -1)"
deb="mini-daw_${version}_amd64.deb"

cmake -S /src -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release >/build-cfg.log
cmake --build /build >/build.log 2>&1 || { tail -40 /build.log; exit 1; }
(cd /build && xvfb-run -a ctest --timeout 300 2>&1 | grep "tests passed\|Failed\|\*\*\*")
cd /build
echo "== package $deb (umask 002)"
cpack -G DEB >/dev/null
dpkg-deb -f "$deb" Version Depends
dpkg-deb -c "$deb" | awk '$1 ~ /^d/ && $1 != "drwxr-xr-x" {print "BAD FOLDER MODE", $0; bad=1} END {exit bad}'
lintian --fail-on error,warning "$deb" >/lintian.txt 2>&1 || { grep -v "root privileges" /lintian.txt; exit 1; }
echo "lintian: clean"
cp "$deb" /out/

[ "${CHECKS:-}" = "--checks" ] || exit 0
set +e
echo "== rc version"
cmake -S /src -B /build -DMINIDAW_DEB_VERSION="${version}~rc1" >/dev/null && cmake --build /build >/dev/null && cpack -G DEB >/dev/null
rc="mini-daw_${version}~rc1_amd64.deb"
dpkg-deb -f "$rc" Version
dpkg-deb --fsys-tarfile "$rc" | tar -xO ./usr/share/doc/mini-daw/changelog.gz | zcat | head -1
dpkg --compare-versions "${version}~rc1" lt "$version" && echo "rc sorts below the release"
echo "== a version that does not fit"
if cmake -S /src -B /build -DMINIDAW_DEB_VERSION=99.0.0 >/refused.log 2>&1; then
    echo "NOT REFUSED"
else
    grep -m1 "does not fit" /refused.log || echo "refused, but not for the version: see the log"
fi
echo "== the same doc files from a second configure"
cmake -S /src -B /build -DMINIDAW_DEB_VERSION= >/dev/null && cmake --build /build >/dev/null
cmake -S /src -B /build2 -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build /build2 --target minidaw_linux_docs >/dev/null
for f in mini-daw.1.gz changelog.gz CHANGELOG.md.gz copyright; do
    cmp /build/linux-package/$f /build2/linux-package/$f && echo "same $f"
done
