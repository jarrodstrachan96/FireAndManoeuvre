#!/bin/bash
# GeneralsX @feature Jarrod Strachan 26/12/2026 Puts the source code, without its history, into a checkout of the public repository
#
# export_source.sh FOLDER
#
#   FOLDER   a checkout of the public repository. Everything in it but README.md and .git is replaced by what was last
#            committed here. Committing and pushing it stays with whoever calls this.
#
# The public repository builds the Windows version, as GitHub's machines cost nothing there.
set -euo pipefail

[ $# -eq 1 ] && [ -d "$1/.git" ] || { sed -n '4,10p' "$0"; exit 2; }
TO=$(cd "$1" && pwd)
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
[ "$TO" != "$ROOT" ] || { echo "that is the source itself"; exit 2; }
case $(git -C "$TO" remote get-url origin) in *[/:]jarrodstrachan96/FireAndManoeuvre | *[/:]jarrodstrachan96/FireAndManoeuvre.git) ;; *) echo "not the public repository: $TO"; exit 2 ;; esac
[ -z "$(git -C "$TO" status --porcelain)" ] || { echo "there are changes in $TO that are not committed"; exit 1; }
WORK=$(mktemp -d)

# What stays here: working notes, settings of our tools, and the pages and workflows of the project we come from
LEAVE=(.agents .devin .vscode .coderabbit.yaml .github references docs/WORKLOG docs/WORKDIR docs/HOWTO docs/KNOWN_ISSUES
	AGENTS.md AI_POLICY.md CONTRIBUTING.md SECURITY.md TESTING.md README.md stlport.diff GeneralsMD/Code/CompatLib/Includecho)
KEEP=(.github/workflows/build-windows.yml .github/workflows/test-graphics-linux.yml .github/workflows/test-graphics-windows.yml
	.github/workflows/test-package-windows.yml .github/workflows/test-updater.yml)
git -C "$ROOT" archive HEAD -- . "${LEAVE[@]/#/:(exclude)}" ':(exclude,glob)**/*.orig' ':(exclude,glob)**/*.bak*' | tar -x -C "$WORK"
git -C "$ROOT" archive HEAD -- "${KEEP[@]}" | tar -x -C "$WORK"

bad=0
report() { # what, files
	[ -z "$2" ] || { echo "$1:"; echo "$2" | head -20; bad=1; }
}
# Nothing private
for private in "$(git config --global user.email || true)" "$HOME/"; do
	case $private in '' | / | *users.noreply.github.com) continue ;; esac
	report "these hold something private" "$(cd "$WORK" && grep -rlF -- "$private" . || true)"
done
report "these look like they hold a key" "$(cd "$WORK" && grep -rlE 'gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,}|sk-[A-Za-z0-9_-]{30,}|AKIA[0-9A-Z]{16}|-----BEGIN [A-Z ]*PRIVATE KEY' . || true)"
# Nothing of the original game's data
report "these may be the original game's data" "$(cd "$WORK" && find . -type f \( -iname '*.big' -o -iname '*.map' -o -iname '*.csf' -o -iname '*.bik' -o -iname '*.vp6' -o -iname '*.mp3' -o -iname '*.dds' \))"
report "more than light in FXListGeneralsX.ini" "$(sed 's/;.*//' "$WORK/assets/generalsx-big/Data/INI/FXListGeneralsX.ini" |
	grep -vE '^\s*(FXList \S+|LightPulse|End|(Color|Radius|IncreaseTime|DecreaseTime) = .*)?\s*$' || true)"
[ $bad = 0 ] || { echo "nothing was changed in $TO"; exit 1; }

cp "$TO/README.md" "$WORK/README.md"
git -C "$TO" rm -r -q --cached .
rsync -a --delete --exclude=/.git "$WORK/" "$TO/"
git -C "$TO" add -A -f
git -C "$TO" diff --cached --shortstat
echo "source of $(git -C "$ROOT" rev-parse --short HEAD), ready to be committed in $TO"
