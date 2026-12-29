#!/bin/bash
# Live 3D pieces for one animal: tools/models.sh animal deer_binary work_dir
set -e;D=$(cd "$(dirname "$0")" && pwd);B=$(realpath "$2");mkdir -p "$3";cd "$3"
[ "$1" = deer ]||export SPECIES=$1
"$B" . mesh >/dev/null;"$B" . parts >/dev/null;"$B" . views >views.txt;python3 "$D/parts.py" . "$1"
