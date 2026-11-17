#!/bin/bash

# Copyright (c) 2026 Hevake Lee <hevake@126.com>
#
# This file is part of washing_machine.
# Use of this source code is governed by the MIT license,
# see the LICENSE file in the project root for full license text.
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

make -C src

exec ./src/washing_machine -c "$SCRIPT_DIR/config/default.conf" "$@"