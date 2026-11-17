#!/bin/bash

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

make -C src

exec ./src/washing_machine -c "$SCRIPT_DIR/config/default.conf" "$@"