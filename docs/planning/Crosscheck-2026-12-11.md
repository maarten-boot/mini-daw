# Crosscheck #31 — 2026-12-11 (after P36a and P37, before release 1.3.0)

Scope: everything since crosscheck #29 (commit `0c3e9d4`, release 1.2.0): P36a (1.2.1 / 1.2.2, Connections first after an update) and P37 (the Debian package). Spec v0.85, Plan, Tests, README, CHANGELOG, CLAUDE.md, and the code at `ff795ef`.

How it was done:
- Claude checked Spec ↔ Plan ↔ Tests ↔ docs.
- An independent reviewer (a subagent given the code and the requirements, not Claude's conclusions) read `git diff 0c3e9d4 HEAD` without `docs/planning`. It also built and packaged the code in the scratchpad and ran `desktop-file-validate`, `lintian` and `groff -ww` on the man page.
- Claude checked CC1 against the CI package of run 48847233591.

The last CI run, 48847233591, is all green (macOS on a re-run).

| Area | Verdict |
|------|---------|
| P36a config logic | ✅ Connections is moved once and `connections_first = done` is always written; a save before the tabs start already holds the marker; an empty or invalid order and a config without `[tabs]` are left alone; the marker is matched in any case; the tests cover it |
| Package contents | ✅ only component `minidaw`; program stripped, no RPATH; no conffiles or maintainer scripts (so removal leaves the home folder alone by construction); the menu entry is valid and `StartupWMClass` = the X11 class |
| Man page | ✅ options, exit codes, files and VST3 folders match `main.cpp` / `plugin_scan.cpp`; `groff -ww` clean |
| Dependencies | ✅ on the CI build (Ubuntu 24.04): `libgl1`, which brings `libglx0`.<br>⚠️ GLX is loaded with dlopen and is not declared itself **CC1** |
| Versions | ⚠️ an rc tag gives a package with version `1.3.0` **CC2** |
| Building the package | ⚠️ directory modes follow the umask **CC3**; not reproducible by default, and LICENSE is not a configure dependency **CC5** |
| CI | ✅ `release` needs `deb-install` (in `needs` and in `if`); artifact names and paths; `set -e` paths; actions pinned by SHA.<br>⚠️ `deb-install` does not open a window **CC1** |
| Pin check | ⚠️ the forms `container: <image>` and a quoted `image:` are not handled **CC4** |
| X11 / Wayland | ⚠️ no Wayland app ID for the day GLFW's Wayland support is turned on **CC6** |
| Docs | ⚠️ the README's Known limits say nothing about updates of the `.deb` **CC7**; CLAUDE.md does not mention the package **CC8**; the Plan P37 row still says "CI to do" **CC9** |

## Findings

| # | Severity | Finding | Suggested fix |
|---|----------|---------|---------------|
| CC1 | medium | GLFW opens `libGLX.so.0` / `libGL.so.1` with dlopen, which `dpkg-shlibdeps` cannot see. On Ubuntu 24.04, `libOpenGL.so.0` is mapped to `libgl1`, which brings `libglx0` (the CI `.deb` is fine). Built on a newer host (Ubuntu 26.04: `libopengl0`), the package would not declare GLX. Then `apt install --no-install-recommends` on a minimal system gives a program that fails at `glfwCreateWindow`. `deb-install` runs only `--version` / `--list-devices`, so it would not notice. | `CPACK_DEBIAN_PACKAGE_DEPENDS "libglx0"` (merged with shlibdeps). `deb-install`: open the window under Xvfb with a script that quits (`--script`). |
| CC2 | medium | `v1.3.0-rc1` makes a `.deb` with control Version `1.3.0`; only its file name has `-rc1`. When 1.3.0 itself is installed over that rc, apt says it is already the newest version and keeps the rc. | `MINIDAW_DEB_VERSION` (default: the CMake version). CI sets `1.3.0~rc1` for an rc tag, which sorts below `1.3.0`; the Debian changelog uses it too. |
| CC3 | low | Directory modes in the `.deb` follow the umask: with umask 002 (common on desktops) lintian gives `non-standard-dir-perm`, so the README's `cpack -G DEB` fails lintian locally. CI uses 022. | `CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS` 0755. |
| CC4 | low | `check_licenses.py` misses the single-line `container: <image>` form. A quoted `image: "…@sha256:…"` fails although it is pinned. | Also check `container: <value>`; strip quotes. |
| CC5 | low | The man page date and the Debian changelog date are the configure time, so two builds of one commit differ. Editing LICENSE does not refresh `copyright` without a reconfigure. | CI: `SOURCE_DATE_EPOCH` = the commit time (CMake's `string(TIMESTAMP)` uses it). `CMAKE_CONFIGURE_DEPENDS` on LICENSE. |
| CC6 | low | With GLFW's Wayland backend turned on (P12), the window would need `GLFW_WAYLAND_APP_ID` to match the menu entry. Today X11 only. | Set `GLFW_WAYLAND_APP_ID` "mini-daw" too (no effect until then). |
| CC7 | low | README Known limits: the `.deb` does not come from an APT repository, so there are no automatic updates. | One line in Known limits. |
| CC8 | low | CLAUDE.md (notes for Claude sessions) says nothing about `cmake/LinuxPackage.cmake`, `res/linux/`, `cpack -G DEB`, the umask or the container test. | Add to Layout and Build. |
| CC9 | low | Plan P37 state: "CI run and T-PKG-07 on a desktop to do". The CI run is done. | Update the state; T-PKG-07 stays with the user. |

Checked and not taken over: removal keeping the home folder is not tested in CI (the package has no maintainer scripts and touches nothing in the home folder, so it holds by construction; T-PKG-07 step 6 checks it by hand); `-h` accepted but not in the man page (`--help` is); the image digests cannot be checked offline (run 48847233591 pulled all three).

## Actions

User 2026-12-11: "yes fix CC1–CC9, then commit". All nine fixed (Plan P37a); checked in an `ubuntu:24.04` container (build, tests, lintian with umask 002, rc version, refusal, same files) and with the `deb-install` commands in Debian 13 / Ubuntu 24.04 / 26.04 containers, window included (Tests.md results of 2026-12-11).
