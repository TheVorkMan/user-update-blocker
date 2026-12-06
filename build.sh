#!/usr/bin/env bash
# Builds build/user-update-block.bin and build/user-update-unblock.bin.
#
# Paths must be under /user; the payload does not check, the build does.

set -euo pipefail

cd "$(dirname "$0")"

TITLE=""
EXTRA=()

usage()
{
  echo "usage: $0 [--title TITLE_ID] [--path /user/FOLDER]..." >&2
}

while [ $# -gt 0 ]; do
  case "$1" in
    --title)
      [ $# -ge 2 ] || { usage; exit 2; }
      TITLE="$2"
      shift 2
      ;;
    --path)
      [ $# -ge 2 ] || { usage; exit 2; }
      EXTRA+=("$2")
      shift 2
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "error: unknown argument: $1" >&2
      usage
      exit 2
      ;;
  esac
done

if [ -n "$TITLE" ]; then
  case "$TITLE" in
    *[!A-Za-z0-9._-]*)
      echo "error: not a title id: $TITLE" >&2
      exit 2
      ;;
  esac
  paths=("/user/patch/$TITLE")
else
  paths=("/user/patch")
fi

if [ ${#EXTRA[@]} -gt 0 ]; then
  for path in "${EXTRA[@]}"; do
    path="${path%/}"

    case "$path" in
      /user/*) ;;
      *)
        echo "error: not under /user: $path" >&2
        exit 2
        ;;
    esac

    case "$path" in
      *..*|*';'*|*' '*|*$'\t'*)
        echo "error: bad path: $path" >&2
        exit 2
        ;;
    esac

    paths+=("$path")
  done
fi

if [ ${#paths[@]} -gt 8 ]; then
  echo "error: at most 8 targets, the default one included" >&2
  exit 2
fi

joined=$(IFS=';'; echo "${paths[*]}")
if [ ${#joined} -gt 500 ]; then
  echo "error: too many paths for one payload" >&2
  exit 2
fi

command -v make >/dev/null || { echo "error: make is required" >&2; exit 1; }
command -v gcc >/dev/null || { echo "error: gcc is required" >&2; exit 1; }

make clean >/dev/null
make UG_PATHS="$joined"

echo "==> targets: $joined"
echo "==> $(pwd)/build/user-update-block.bin"
echo "==> $(pwd)/build/user-update-unblock.bin"
