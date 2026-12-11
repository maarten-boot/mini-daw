#!/usr/bin/env bash
# Install, run and remove mini-daw's .deb in Debian 13, Ubuntu 24.04 and
# Ubuntu 26.04 containers (T-PKG-06). The steps inside are the CI job
# deb-install's (.github/workflows/build.yml): keep the two the same.
#
#   tools/deb/install_test.sh <folder with mini-daw_*_amd64.deb> [image ...]
#
# Without images: the three of build.yml (pinned by digest). Needs podman.
set -euo pipefail

if [ "${1:-}" != "--inside" ]; then
    [ $# -ge 1 ] || { echo "usage: $0 <deb-folder> [image ...]" >&2; exit 2; }
    dir="$(realpath "$1")"; shift
    script="$(realpath "$0")"
    images=("$@")
    if [ ${#images[@]} -eq 0 ]; then
        images=(
            "docker.io/library/debian:13@sha256:3cda3ca472ce45507a5109c6a3907093e24d9ae67d55954c9a07a45665dafba2"
            "docker.io/library/ubuntu:24.04@sha256:168a88cc61bdd95c8f871e3903d4e0a525e340c2b28a70dadd6d1503ecc7c391"
            "docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd"
        )
    fi
    failed=0
    for image in "${images[@]}"; do
        log="$(mktemp)"
        if podman run --rm -v "$dir":/deb:ro,Z -v "$script":/t.sh:ro,Z \
               -v /etc/ssl/certs/ca-certificates.crt:/host-ca.crt:ro \
               "$image" bash /t.sh --inside >"$log" 2>&1; then
            echo "pass  ${image%%@*}  $(grep -m1 'Result:' "$log")"
        else
            echo "FAIL  ${image%%@*}  (log: $log)"; failed=1; continue
        fi
        rm -f "$log"
    done
    exit $failed
fi

# --- inside the container (the deb-install job's steps) ------------------------
export DEBIAN_FRONTEND=noninteractive
cp /host-ca.crt /etc/ssl/certs/ca-certificates.crt 2>/dev/null || true
cd /deb
apt-get update -qq
# Without Recommends, as on a minimal system: the declared
# dependencies alone must bring GLX, which GLFW opens itself.
apt-get install -y --no-install-recommends ./mini-daw_*_amd64.deb
ldconfig -p | grep -q 'libGLX.so.0 '
mini-daw --version
mini-daw --list-devices
# Open the window on a virtual display; a script quits it.
apt-get install -y --no-install-recommends desktop-file-utils xvfb xauth
mkdir -p /tmp/t
printf 'echo window open\nquit\n' > /tmp/t/open.txt
HOME=/tmp/t xvfb-run -a mini-daw --config /tmp/t/config.ini \
  --script /tmp/t/open.txt --script-report /tmp/t/report.txt
grep -F '0 failed' /tmp/t/report.txt
desktop-file-validate /usr/share/applications/mini-daw.desktop
test -f /usr/share/icons/hicolor/256x256/apps/mini-daw.png
# (Ubuntu images leave out man pages: check the package list instead)
dpkg -L mini-daw | grep -x /usr/share/man/man1/mini-daw.1.gz
apt-get remove -y mini-daw
test ! -e /usr/bin/mini-daw
