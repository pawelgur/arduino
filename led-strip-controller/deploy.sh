#!/usr/bin/env bash
set -euo pipefail

if [[ ${1:-} == --help || ${1:-} == -h ]]; then
    echo 'Usage: ./deploy.sh [serial-port]'
    echo 'Build and upload to the Uno. PlatformIO detects the port by default.'
    exit 0
fi
if (( $# > 1 )); then
    echo 'Usage: ./deploy.sh [serial-port]' >&2
    exit 2
fi

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

pio_executable=$(command -v pio) || pio_executable="$HOME/.platformio/penv/bin/pio"
if [[ ! -x "$pio_executable" ]]; then
    echo 'PlatformIO Core is missing. See SETUP-CODEX.md in the workspace.' >&2
    exit 127
fi

upload_args=(run -e uno -t upload)
if (( $# == 1 )); then
    upload_args+=(--upload-port "$1")
fi
exec "$pio_executable" "${upload_args[@]}"
