#!/bin/sh
# SPDX-License-Identifier: MIT
# Development build only. No installer or deployment steps.
set -eu
cd "$(dirname "$0")"
if [ "$#" -eq 0 ]; then
    : "${ME_CONFIG_HEADER:?Set ME_CONFIG_HEADER to an absolute, reviewed target configuration header}"
fi
exec "${PYTHON:-python3}" tools/build_methanol.py "$@"
