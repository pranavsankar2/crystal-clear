#!/bin/bash

EXECUTABLE_PATH="${EXECUTABLE_PATH:-$(find build -type f -name projects_ray -perm -u+x -print -quit)}"

if [ -z "$EXECUTABLE_PATH" ]; then
  echo "Error: build the project first so that projects_ray exists under build/."
  exit 1
fi

GROUP="${1:-}"

for INI_FILE in configs/${GROUP}*/*.ini configs/${GROUP}*.ini; do
  [ -f "$INI_FILE" ] || continue
  echo "Running $INI_FILE"
  "$EXECUTABLE_PATH" "$INI_FILE" | grep -v "^Finished reading"
done
