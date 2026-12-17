#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#
# Checks the repository's tracked files for things that must never be committed (CONTRIBUTING.md):
# game files, keys, personal paths and addresses, large files; and that every source file says what
# its license is. Run it before pushing (make audit); CI runs it on every pull request. Exits
# non-zero on a finding.
set -eu
cd "$(git rev-parse --show-toplevel)"
LIST="$(mktemp)"
trap 'rm -f "$LIST"' EXIT
git ls-files > "$LIST"

fail=0
check() { if [ -n "$2" ]; then echo "AUDIT FAIL: $1"; echo "$2" | head -10; fail=1; else echo "ok: $1"; fi; }
# (this script names the things it looks for, so it is not searched itself; nor is src/lzma/, the LZMA SDK as
# published, whose comments name Windows SDK versions that look like addresses)
grep_files() { grep -v -e '^tools/audit\.sh$' -e '^src/lzma/' "$LIST" | tr '\n' '\0' | xargs -0 grep -nIE "$@" 2>/dev/null || true; }

# (tests/archives/: archive_test's zips and 7zs of four made-up files, no game's)
check "no game or archive file types" "$(grep -v '^tests/archives/' "$LIST" | grep -iE '\.(smc|sfc|nes|gb|gbc|gba|n64|z64|gen|bin|cue|iso|chd|gdi|wad|dol|rel|nds|3ds|xbe|xiso|zip|7z|rar|key|sav|srm|state|eep|rom)$' || true)"
# (and launcher/flags.png, the country flags from flag-icons: THIRD_PARTY_NOTICES.md)
check "no pictures but those of the menu and the launcher themselves, and the flags" "$(grep -iE '\.(png|jpe?g|gif|bmp|ppm|webp)$' "$LIST" | grep -vE '^docs/(menu|menu-page|menu-tabs|menu-crt|launcher)\.png$' | grep -vx 'launcher/flags\.png' || true)"
# (the published checksums of the libraries the launcher's build downloads are not keys, nor the commits a library is
# pinned at in its GitHub archive's address, one with no release: stb)
check "no key-like hex strings (32 digits or more)" "$(grep_files '\b[0-9a-fA-F]{32,}\b' | grep -vE 'URL_HASH SHA256=[0-9a-f]{64}$' | grep -vE 'https://(github\.com/[^/ ]+/[^/ ]+/archive/[0-9a-f]{40}\.tar\.gz|codeload\.github\.com/[^/ ]+/[^/ ]+/tar\.gz/[0-9a-f]{40})$' || true)"
check "no home folder paths" "$(grep_files -e '/Users/' -e '/home/[a-z]' -e 'C:\\\\Users' || true)"
check "no private session links or private network addresses" "$(grep_files -e 'claude\.ai/code/session' -e '\b192\.168\.[0-9]+\.[0-9]+' -e '\b10\.[0-9]+\.[0-9]+\.[0-9]+\b' || true)"
check "no file over 256 KB" "$(tr '\n' '\0' < "$LIST" | xargs -0 find 2>/dev/null -prune -type f -size +256k || true)"
# (GPL-3.0-or-later: the files that are another project's, as that project licenses them; THIRD_PARTY_NOTICES.md)
# (src/lzma/: the LZMA SDK's files, public domain, as published: THIRD_PARTY_NOTICES.md)
check "every source file has a license line" "$(grep -E '\.(h|c|cpp|sh|cmake)$|CMakeLists\.txt$' "$LIST" | grep -v '^src/lzma/' | tr '\n' '\0' | xargs -0 grep -LE 'SPDX-License-Identifier: GPL-3\.0-(only|or-later)' 2>/dev/null || true)"
check "files of another project's are only the ones the notices list" "$(grep_files -l 'SPDX-License-Identifier: GPL-3.0-or-later' | grep -vE '^launcher/src/(ui\.cpp|ui\.h|embedded\.h)$' || true)"
[ "$fail" = 0 ] || { echo "audit failed"; exit 1; }
echo "audit passed ($(wc -l < "$LIST" | tr -d ' ') files)"
