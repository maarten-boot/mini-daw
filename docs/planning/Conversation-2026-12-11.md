# Conversation 2026-12-11

## Debian package (P37)

User: "inspect the current project and see if we can also build a debian 13 installable .deb"

Findings: one program with the libraries built in; at run time only libc6, libstdc++6, libgcc-s1, libasound2t64, libpulse0, libopengl0, libx11-6 (all in Debian 13). Settings in `~/.config/mini-daw`, nothing read from next to the program, so `/usr/bin` works without code changes. No install rules, no `.desktop` file yet; the release had only a `tar.gz` for Linux. Proposed P37: CMake install rules + CPack DEB, a CI job that installs the `.deb` in containers, the release adds it.

CI cleanup warning (global rule): 4 releases (1.0.0, 1.1.0, 1.2.0, 1.2.2; 1.2.1 is a tag without a release — first reported wrongly as 5 releases, corrected later the same day) and all 138 CI artifacts older than 14 days. Proposed: keep 1.2.2 and 1.2.0, delete releases 1.0.0 and 1.1.0 (tags kept), and the old artifacts. Not answered yet: nothing deleted.

User: "yes start P37, if a ubu 24 also installs on deb 13 and possibly on ubu 26 then that is my favourite"

So the `.deb` is built in the existing `linux` job on Ubuntu 24.04 (glibc 2.39, `libasound2t64` — the same package names in Debian 13 and Ubuntu 26.04), and a new job `deb-install` installs it in Debian 13, Ubuntu 24.04 and Ubuntu 26.04 containers. Maintainer field: the GitHub no-reply address that is already in the public commits (no other address published).

Written:
- `cmake/LinuxPackage.cmake` (included from the top `CMakeLists.txt` on Linux): install rules in component `minidaw` (program, `res/linux/mini-daw.desktop`, icon in hicolor 256×256, man page from `res/linux/mini-daw.1.in`, `/usr/share/doc/mini-daw/` with copyright, README, THIRD_PARTY, CHANGELOG.md.gz, Debian changelog.gz); CPack DEB: `CPACK_INSTALL_CMAKE_PROJECTS` with only that component (the fetched libraries have install rules of their own), dpkg-shlibdeps, stripped, section sound, Recommends xdg-utils.
- `src/app/main.cpp`: X11 class / instance `mini-daw` on Linux, to match `StartupWMClass` (the default was the title with the version).
- CI: `linux` job installs dpkg-dev, file, lintian; makes the `.deb`, lintian with `--fail-on error,warning`, uploads `mini-daw-linux-deb`. Job `deb-install` (matrix, images pinned by index digest). Release job copies `mini-daw_<v>_amd64.deb` and waits for `deb-install`.
- `tools/check_licenses.py`: `image:` lines must be pinned by `@sha256:`. `tools/release_notes.py`: a row for the `.deb`.
- Version 1.3.0; CHANGELOG 1.3.0 (unreleased); README Installing / Building; Spec v0.85 (SPEC-PKG-04, CI-02, -04, -05); Plan P37; Tests T-PKG-05 to -07.

Verified locally (Ubuntu 24.04 container, as CI): ctest 288/288, `.deb` made; Depends from dpkg-shlibdeps came out as libgl1 (not libopengl0) — exists on all three targets. lintian: first the description repeated its synopsis (E), then a line over 80 characters (W); both fixed (`CPACK_PACKAGE_DESCRIPTION` in short lines), now clean with `--fail-on error,warning`. Installed, run (`--version`, `--list-devices`), validated (desktop file, icon) and removed in Debian 13, Ubuntu 24.04 and Ubuntu 26.04 containers: all pass. Ubuntu's minimised images drop man pages, so the CI job checks the man page with `dpkg -L`; `! test -e` replaced by `test ! -e` (a negated command does not stop a `set -e` script). The packaged program on Xvfb has WM_CLASS "mini-daw". Not committed yet; CI not run yet.

User: "yes commit, and do the cleanup"

Committed P37 as bf28f96 (not pushed). Cleanup: `gh release delete` and the artifact DELETE both refused with HTTP 403 (Claude's token is read-only), nothing deleted. Script for the user: `tmp/cleanup-ci.sh` (releases v1.0.0 and v1.1.0, tags kept; artifacts older than 14 days).

User: "pushed, check the CI run" — run 48847233591 (de0398c): windows, linux, licence, deb-install (debian-13, ubuntu-24.04, ubuntu-26.04) green; macos cancelled because GitHub had no macOS runner (not acquired after 15 min, "capacity constraints"); the run shows failure for that only.

User: "put the .deb in dist with TESTS.txt" — dist/ emptied and filled from run 48847233591: linux/ (`mini-daw_1.3.0_amd64.deb`, `mini-daw`), windows/ (setup, exe, com), TESTS.txt (T-PKG-07 steps, Windows quick check).

User re-ran the macOS job (Claude's token cannot): run 48847233591 attempt 2, macos green; the whole run is now green.

User: "prepare release 1.3.0" — first crosscheck #31 (rule: always before a release) over P36a and P37: `Crosscheck-2026-12-11.md`. Independent reviewer on the code plus Claude on the docs: no high findings; CC1–CC2 medium (GLX not declared when built on a newer host / no window test in deb-install; an rc tag's package has version 1.3.0), CC3–CC9 low. Waiting for the user's choice of fixes.

User: "yes fix CC1–CC9, then commit" (Plan P37a). Meanwhile the user pushed ff795ef: run 48864640343 green apart from macOS, again not started for lack of a GitHub macOS runner (docs-only commit, not re-run). Fixes checked in containers: tests 288/288, `libglx0` in Depends, folders 0755 with umask 002, lintian clean, `1.3.0~rc1` for an rc (refused when it does not fit), the same doc files from a second configure; `deb-install` steps with the window on all three systems. Found while testing: the script report is `<name>.report.txt` without the script's `.txt`, so the CI step passes `--script-report`. User: "ok, commit when the check passes" — committed.

User: "pushed, check the CI run" — run 48871844971 (75d3397, P37a): all green, macOS included; deb-install with the window on all three.

Release 1.3.0 prepared: the crosscheck turned out to be #31, not #30 (#30 was the small one before 1.2.1, in Conversation-2026-11-21.md section 26): renumbered everywhere, the Plan's PX list brought up to date (#28–#31). CHANGELOG `## 1.3.0 — 2026-12-11`, README status 1.3.0 (steps P2–P37a), Spec / Plan. Next: user pushes, CI green, tag `v1.3.0`, check the draft (setup, zip, tar.gz, .deb, .dmg, SHA256SUMS), publish; then dist/ from the release run.

User: "pushed, check the CI run" — run 48880515289 (0a37c85) all green. User: "tagged v1.3.0, check the release run" — release run 48882809415: every job green, macOS too; the release job made the draft (Claude's token cannot see drafts: the user checks and publishes it). dist/ filled from that run: linux/ (`mini-daw_1.3.0_amd64.deb`, `mini-daw`), windows/ (setup, exe, com), TESTS.txt (T-PKG-07, Windows quick check).

The draft was not visible at first: drafts show only when logged in, and the `v1.3.0` tag page shows only source bundles until the draft is published (the job log had the draft URL `…/releases/tag/untagged-b6b311b1f5cfabcab713`). User: "published, check the release" — **1.3.0 published** 2026-12-11 22:10 UTC, Latest, 6 files (setup, zip, tar.gz, .deb, .dmg, SHA256SUMS.txt); the downloaded files match SHA256SUMS.txt; the published `.deb` is byte for byte the one in dist/; the notes have the 1.3.0 section and the `.deb` row. The published `.deb` installed, opened its window and was removed in Debian 13, Ubuntu 24.04 and 26.04 containers. Releases now: 1.3.0, 1.2.2, 1.2.0 (the user deleted 1.0.0 and 1.1.0 earlier).

User deleted release 1.2.0 (cleanup rule): releases now 1.3.0 (Latest) and 1.2.2; all tags kept (v1.0.0 … v1.3.0).

Runs 48887074338 (32dd2c7) and 48887184125 (c032ae6): all green. User: "T-PKG-07 tested on Debian 13 desktop, all OK" — P37 complete.
