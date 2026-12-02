#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "$0")"
project_dir=$(pwd -P)
pizza_revision=8a52f5bf42c0c576b3b3135633343757fd348a99
pizza_url=https://github.com/jetpax/zephyr

unset ZEPHYR_BASE
mkdir -p .cache .tmp
export XDG_CACHE_HOME="$project_dir/.cache"
export PIP_CACHE_DIR="$XDG_CACHE_HOME/pip"
export TMPDIR="$project_dir/.tmp"

if [[ ! -x .venv/bin/python ]]; then
    "${PYTHON:-python3.13}" -m venv .venv
fi
.venv/bin/python -m pip --require-virtualenv install -r requirements.txt

# Fetch the pinned commit directly. west init --mr expects a branch or tag.
if [[ ! -d zephyr/.git ]]; then
    git init zephyr
fi
pizza_head=$(git -C zephyr rev-parse --verify HEAD 2>/dev/null || true)
if [[ -z "$pizza_head" ]]; then
    git -C zephyr fetch --depth 1 "$pizza_url" "$pizza_revision"
    git -C zephyr checkout --detach FETCH_HEAD
elif [[ "$pizza_head" != "$pizza_revision" ]]; then
    printf 'zephyr/ is at %s; expected PiZZa commit %s.\n' "$pizza_head" "$pizza_revision" >&2
    exit 1
fi

if [[ ! -f .west/config ]]; then
    .venv/bin/west init -l zephyr
fi
