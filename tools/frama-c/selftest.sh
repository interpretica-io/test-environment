#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (C) 2026 Interpretica. All rights reserved.
#
# Check the mocks themselves: correct tests have to be proved without
# contradictions, in wrong ones exactly the expected goal has to fail, in
# dead_* a verdict cannot be reached.
# Arguments are passed to run.sh, "-i <include dir>" is mandatory.

FC_DIR="$(cd "$(dirname "$0")" && pwd)"
JOBS="${JOBS:-3}"

check() {
    local file="$1"
    local name
    local out
    local expected
    local failed

    name="$(basename "$file" .c)"
    shift
    ! grep -q 'assert objective' "$file" || set -- -v "$@"
    ! grep -q '^ \* Contents of constants' "$file" ||
        set -- -t -f main,te_fc_literal "$@"
    case "$name" in
        good_*)
            if ! out="$("$FC_DIR/run.sh" "$@" "$file" 2>&1)"; then
                echo "$out"
                echo "FAIL $name: not proved"
                return 1
            fi
            if ! out="$(WP_TIMEOUT=5 "$FC_DIR/run.sh" -s "$@" "$file" \
                        2>&1)"; then
                echo "$out"
                echo "FAIL $name: contradiction"
                return 1
            fi
            ;;
        bad_*)
            expected="$(sed -n 's/^ \* Expected failure: //p' "$file")"
            out="$("$FC_DIR/run.sh" "$@" "$file" 2>&1)"
            failed="$(grep -E '^\[wp\] \[(Timeout|Unknown|Stepout|Failure)\]' \
                      <<<"$out")"
            if [[ "$(grep -c . <<<"$failed")" != 1 ||
                  "$failed" != *"$expected"* ]]; then
                echo "$out"
                echo "FAIL $name: expected only $expected to fail"
                return 1
            fi
            ;;
        dead_*)
            if WP_TIMEOUT=5 "$FC_DIR/run.sh" -s "$@" "$file" \
                    >/dev/null 2>&1; then
                echo "FAIL $name: a verdict out of reach is not found"
                return 1
            fi
            ;;
    esac
    echo "PASS $name"
}

export -f check
export FC_DIR
printf '%s\0' "$FC_DIR"/tests/*.c |
    xargs -0 -P "$JOBS" -I '{}' bash -c 'check "$@"' _ '{}' "$@"
