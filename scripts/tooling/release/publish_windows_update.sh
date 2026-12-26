#!/bin/bash
# GeneralsX @feature Jarrod Strachan 24/12/2026 Puts a Windows build into the public repository that the updater looks at
#
# publish_windows_update.sh VERSION PACKAGE.zip [--publish]
#
#   VERSION       for example 1.5.1
#   PACKAGE.zip   what the "Build Windows" workflow made
#   --publish     make it the version everybody gets, and keep its symbols in the source repository. Without it, it is a draft
#                 that only the owner of the repository sees.
# FAM_WHATS_NEW=file.md: what is new, for the top of the release's page
# FAM_ALL_FILES=1: this release holds every file itself, so that earlier ones can be taken down. Otherwise it points to them for
#                  what has not changed.
set -euo pipefail

REPO=${FAM_UPDATE_REPO:-jarrodstrachan96/FireAndManoeuvre}
SOURCE_REPO=${FAM_SOURCE_REPO:-jarrodstrachan96/fire-and-manoeuvre} # (private)
LIST=FireAndManoeuvre-files.txt
[ $# -ge 2 ] || { sed -n '3,13p' "$0"; exit 2; }
VERSION=$1
PACKAGE=$2
DRAFT=--draft
[ "${3:-}" = --publish ] && DRAFT=--latest
[[ $VERSION =~ ^[0-9]+(\.[0-9]+){1,3}$ ]] || { echo "not a version: $VERSION"; exit 2; }
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=$(mktemp -d)
gh() { env -u GITHUB_TOKEN -u GH_TOKEN command gh "$@"; }

mkdir "$WORK/game" "$WORK/out" "$WORK/previous"
unzip -q "$PACKAGE" -d "$WORK/game"

# GeneralsX @feature Jarrod Strachan 26/12/2026 What turns the addresses in a crash report into names (see read_crash_report.py)
(cd "$WORK/game" && zip -q -9 "$WORK/symbols.zip" FireAndManoeuvreZH.exe FireAndManoeuvreZH.pdb)
find "$WORK/game" -name '*.pdb' -delete

# Nothing of the original game, and nothing private
if find "$WORK/game" -iname '*.big' ! -name generalsx.big | grep . || find "$WORK/game" -iname '*.w3d' -o -iname '*.ini' -o -iname '*.map' | grep .; then
	echo "these files may not be sent out"
	exit 1
fi
EMAIL=$(git -C "$HERE" config --global user.email || true)
for private in "$EMAIL" "$HOME/"; do
	case $private in '' | / | *users.noreply.github.com) continue ;; esac
	if grep -rlF -- "$private" "$WORK/game"; then
		echo "these files hold something private"
		exit 1
	fi
done

[ -n "${FAM_ALL_FILES:-}" ] || gh release download --repo "$REPO" --pattern "$LIST" --dir "$WORK/previous" 2> /dev/null || echo "(no earlier version: all files are new)"
python3 "$HERE/make_update.py" --package "$WORK/game" --version "$VERSION" --release "v$VERSION" --out "$WORK/out" --previous "$WORK/previous/$LIST"
[ "$(find "$WORK/out" -type f | wc -l)" -le 990 ] || { echo "too many files for one release"; exit 1; }
cp "$WORK/game/PlayFireAndManoeuvre.exe" "$WORK/out/PlayFireAndManoeuvre.exe"
cp "$WORK/out/$LIST" "$WORK/game/" # (a crash report then says which version it is from)
(cd "$WORK/game" && zip -q -r -9 "$WORK/out/FireAndManoeuvre-$VERSION-windows.zip" .)

cat > "$WORK/notes.md" << EOF
**To install:** put \`PlayFireAndManoeuvre.exe\` into the folder of your own Zero Hour installation (the one with \`INIZH.big\` in it) and
start it there. It gets everything else and keeps it up to date.

Without the updater: unpack \`FireAndManoeuvre-$VERSION-windows.zip\` into that folder.

The files with long names are for the updater.
EOF
[ -z "${FAM_WHATS_NEW:-}" ] || { printf '\n' | cat "$FAM_WHATS_NEW" - "$WORK/notes.md" > "$WORK/all.md"; mv "$WORK/all.md" "$WORK/notes.md"; }
gh release create "v$VERSION" --repo "$REPO" --title "Fire & Manoeuvre $VERSION" --notes-file "$WORK/notes.md" "$DRAFT" "$WORK"/out/*
if [ "$DRAFT" = --latest ]; then
	# (a draft: a published one would start the workflows for releases)
	gh release create "symbols-$VERSION" --repo "$SOURCE_REPO" --draft --title "Symbols of $VERSION" \
		--notes "For read_crash_report.py. Not for players." "$WORK/symbols.zip"
fi
echo "(made in $WORK)"
