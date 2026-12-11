# Conversation 2026-12-12

## Debian package tools (after P37)

Run 48893989182 (47cab03, T-PKG-07 result): all green.

User: "move them to tools and commit" (the container scripts kept in the scratchpad). Now `tools/deb/build_in_container.sh <out-dir> [--checks]` (Ubuntu 24.04 image pinned as in CI; tests, cpack, lintian with umask 002; `--checks`: rc version, refused version, same doc files) and `tools/deb/install_test.sh <deb-folder> [image …]` (Debian 13 / Ubuntu 24.04 / 26.04, the deb-install job's steps). Version read from `CMakeLists.txt`, `SOURCE_DATE_EPOCH` from the commit. CLAUDE.md points to them.

Tested: `install_test.sh dist/linux` pass on all three; `build_in_container.sh --checks`: 288/288, lintian clean, `1.3.0~rc1`, 99.0.0 refused, same doc files. First round printed "NOT REFUSED" although configure refused: under `pipefail` the failing cmake failed the `| grep` pipeline; fixed (configure's result checked first). The rebuilt `.deb` differs from the release one only in archive time stamps (the doc files are the same).
