#!/usr/bin/env bash
# Send one command to a running QEMU monitor listening on a local TCP port.
set -euo pipefail
if [ "$#" -ne 2 ]; then
    echo "usage: $0 <monitor-port> <command>" >&2
    exit 2
fi
printf '%s\n' "$2" | nc 127.0.0.1 "$1"
