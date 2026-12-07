#!/usr/bin/env bash
set -euo pipefail

SCRIPT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
REPO_ROOT="${SCRIPT_ROOT}"
if [[ -d "${PWD}/extern/borealis" ]]; then
    REPO_ROOT="$(cd "${PWD}" && pwd -P)"
fi
PATCH_DIR="${SCRIPT_ROOT}/patches/switch1"

run_git_apply() {
    local abs_target parent_dir
    abs_target="$(cd "$1" && pwd -P)"
    parent_dir="$(dirname "${abs_target}")"
    shift
    # Stop git from climbing to a parent repo when targeting plain non-git exported directories.
    GIT_CEILING_DIRECTORIES="${parent_dir}:${REPO_ROOT}" git -C "${abs_target}" apply "$@"
}

apply_patch() {
    local target_dir="$1"
    local patch_file="$2"
    local name
    name="$(basename "${patch_file}")"

    if [[ ! -d "${target_dir}" ]]; then
        echo "error: target directory not found: ${target_dir}" >&2
        return 1
    fi
    if [[ ! -f "${patch_file}" ]]; then
        echo "error: patch file not found: ${patch_file}" >&2
        return 1
    fi

    if run_git_apply "${target_dir}" --reverse --check "${patch_file}" 2>/dev/null; then
        echo "Already applied: ${name}"
        return 0
    fi

    run_git_apply "${target_dir}" --check "${patch_file}"
    run_git_apply "${target_dir}" "${patch_file}"
    echo "Applied: ${name}"
}

apply_patch "${REPO_ROOT}/extern/borealis" "${PATCH_DIR}/borealis-low-latency.patch"
apply_patch "${REPO_ROOT}/extern/moonlight-common-c" "${PATCH_DIR}/moonlight-common-c-thread-prio.patch"
