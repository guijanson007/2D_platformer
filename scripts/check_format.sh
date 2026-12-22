#!/usr/bin/env bash
# Check (or apply with --fix) clang-format across all project headers and sources.
#
# Usage: scripts/check_format.sh [--fix]
#
# Environment:
#   CLANG_FORMAT  clang-format binary (default: clang-format, e.g. clang-format-18 in CI)
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
clang_format="${CLANG_FORMAT:-clang-format}"
fix=false

if [[ "${1:-}" == "--fix" ]]; then
    fix=true
elif [[ $# -gt 0 ]]; then
    echo "usage: $0 [--fix]" >&2
    exit 2
fi

if ! command -v "$clang_format" >/dev/null 2>&1; then
    echo "error: '$clang_format' not found (set CLANG_FORMAT)" >&2
    exit 2
fi

cd "$repo_root"
mapfile -d '' files < <(find include src tests -type f \( -name '*.h' -o -name '*.hpp' -o -name '*.cpp' \) -print0 | sort -z)

if [[ ${#files[@]} -eq 0 ]]; then
    echo "error: no C++ files found under include/, src/ or tests/" >&2
    exit 2
fi

"$clang_format" --version
if "$fix"; then
    "$clang_format" -i "${files[@]}"
    echo "Formatted ${#files[@]} files."
else
    "$clang_format" --dry-run --Werror "${files[@]}"
    echo "All ${#files[@]} files are properly formatted."
fi
