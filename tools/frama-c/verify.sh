#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (C) 2026 Interpretica. All rights reserved.
#
# Prove annotated tests of a test suite with Frama-C, several at a time.

FC_DIR="$(cd "$(dirname "$0")" && pwd)"

usage() {
    cat <<EOF2
Usage: $(basename "$0") -i <include dir> [options] <suite dir> [<path>...]

Prove tests of the suite which have ACSL annotations. Paths are directories
or tests without ".c", relative to the directory of the suite; all tests by
default.

  -i <dir>    headers of an installed TE (inst/default/include)
  -c <flags>  more preprocessor flags
  -j <num>    how many functions to prove at a time, by default as many as
              CPUs allow if each one runs WP_PAR provers
  -l <dir>    directory for logs, verify_logs by default

Every function is proved on its own, those from headers of the suite, too. If
a test says what its verdicts mean, they have to be justified and reachable.
A test which needs "-t" of run.sh says so in a comment of its own:

    /* frama-c: -t */
    /* frama-c: -t <function>... */

Provers may be short of time, above all on a busy computer, so a function with
goals which are not proved is tried again at the end with four times more.

Environment: the same as for run.sh.

Exit status is 0 if everything is proved, 2 if something is not, and 1 if
nothing could be checked.
EOF2
}

fatal() {
    echo "$*" >&2
    exit 1
}

# Prove one function, or check that verdicts can be reached if it is "-".
# Arguments: path of the test, name of the function, flags of run.sh.
run_unit() {
    local name="$1"
    local func="$2"
    local log="$VERIFY_LOGS/$name/$func.log"
    local what="$name: $func"
    local start="$SECONDS"
    local file="$VERIFY_SUITE/$name.c"
    local unit="$*"
    local flags=(-i "$VERIFY_INC"
                 -c "-I$(dirname "$file") -I$VERIFY_SUITE $VERIFY_CPPFLAGS")

    shift 2
    if [[ "$func" == - ]]; then
        log="$VERIFY_LOGS/$name/verdicts.log"
        what="$name: verdicts can be reached"
        # Provers only look for a contradiction
        export WP_TIMEOUT=5
    else
        flags+=(-f "$func")
    fi
    mkdir -p "$(dirname "$log")"
    if "$FC_DIR/run.sh" "$@" "${flags[@]}" "$file" >"$log" 2>&1 </dev/null
    then
        echo "PASS $what ($((SECONDS - start)) s)"
    elif [[ -n "$VERIFY_RETRY" && "$func" != - ]] &&
         grep -qE '^\[wp\] \[(Timeout|Stepout|Unknown)\]' "$log"; then
        echo "LATER $what ($((SECONDS - start)) s)"
        echo "$unit" >>"$VERIFY_RETRY"
    else
        echo "FAIL $what ($((SECONDS - start)) s), see $log"
    fi
}

if [[ "$1" == --unit ]]; then
    shift
    run_unit "$@"
    exit 0
fi

INC=
JOBS=
LOGS=verify_logs
VERIFY_CPPFLAGS=
while getopts "i:c:j:l:h" opt; do
    case "$opt" in
        i) INC="$OPTARG" ;;
        c) VERIFY_CPPFLAGS="$OPTARG" ;;
        j) JOBS="$OPTARG" ;;
        l) LOGS="$OPTARG" ;;
        h) usage; exit 0 ;;
        *) usage >&2; exit 1 ;;
    esac
done
shift $((OPTIND - 1))

[[ -n "$INC" && $# -gt 0 ]] || { usage >&2; exit 1; }
VERIFY_INC="$(cd "$INC" && pwd)" || exit 1
VERIFY_SUITE="$(cd "$1" && pwd)" || exit 1
shift
mkdir -p "$LOGS" && VERIFY_LOGS="$(cd "$LOGS" && pwd)" || exit 1
export VERIFY_INC VERIFY_SUITE VERIFY_LOGS VERIFY_CPPFLAGS

command -v "${FRAMA_C:-frama-c}" >/dev/null ||
    fatal "frama-c is not found, try: eval \$(opam env)"

if [[ -z "$JOBS" ]]; then
    JOBS=$(($(getconf _NPROCESSORS_ONLN) / ${WP_PAR:-4}))
    [[ "$JOBS" -gt 0 ]] || JOBS=1
fi
[[ "$JOBS" =~ ^[1-9][0-9]*$ ]] || fatal "Wrong number of jobs: $JOBS"

# All tests to look at, each one once
list_tests() {
    local path

    [[ $# -gt 0 ]] || set -- .
    for path in "$@"; do
        if [[ -f "$VERIFY_SUITE/$path.c" ]]; then
            echo "./$path.c"
        elif [[ -d "$VERIFY_SUITE/$path" ]]; then
            (cd "$VERIFY_SUITE" && find "./$path" -name '*.c')
        else
            echo "There is neither $path.c nor $path in $VERIFY_SUITE" >&2
            return 1
        fi
    done | sed -E -e ':a' -e 's#/(\./|/)#/#' -e ta \
                  -e 's#^\./##' -e 's#\.c$##' | sort -u
    return "${PIPESTATUS[0]}"
}

ACSL='(/\*@|//@)'
# Annotated headers which are already proved with another test
HEADERS=' '

# Print arguments of run_unit() for a test, a line for each call
units_of() {
    local name="$1"
    local file="$VERIFY_SUITE/$name.c"
    local verdicts=
    local tables
    local func
    local header
    local path

    ! grep -qE 'assert[[:space:]]+(objective|defect)[a-z0-9_]*:' "$file" ||
        verdicts=-v
    tables="$(sed -nE 's#^/\* frama-c: -t(.*) \*/$#\1 #p' "$file")"

    for func in $("$FC_DIR/run.sh" -l "$file"); do
        if [[ "$tables" == ' ' || "$tables" == *" $func "* ]]; then
            echo "$name $func${verdicts:+ $verdicts} -t"
        else
            echo "$name $func${verdicts:+ $verdicts}"
        fi
    done
    [[ -z "$verdicts" ]] || echo "$name - -s"

    for header in $(sed -nE 's/^#include "([^"]+)".*/\1/p' "$file"); do
        for path in "$(dirname "$file")/$header" "$VERIFY_SUITE/$header"; do
            [[ -f "$path" ]] || continue
            if [[ "$HEADERS" != *" $path "* ]] &&
               grep -qE "$ACSL" "$path"; then
                HEADERS+="$path "
                for func in $("$FC_DIR/run.sh" -l "$path"); do
                    echo "$name $func${verdicts:+ $verdicts}"
                done
            fi
            break
        done
    done
}

WORK="$(mktemp -d)" || exit 1
trap 'rm -rf "$WORK"' EXIT

list_tests "$@" >"$WORK/tests" || exit 1
skipped=0
while read -r name; do
    if grep -qE "$ACSL" "$VERIFY_SUITE/$name.c"; then
        units_of "$name"
    else
        skipped=$((skipped + 1))
    fi
done <"$WORK/tests" >"$WORK/units"

[[ -s "$WORK/units" ]] || fatal "There are no annotated tests to prove"
echo "Proving $(cut -d ' ' -f 1 "$WORK/units" | sort -u | wc -l | tr -d ' ')" \
     "tests, $JOBS functions at a time, logs are in $VERIFY_LOGS"

run_units() {
    xargs -P "$JOBS" -L 1 "$FC_DIR/verify.sh" --unit <"$1" |
        tee -a "$WORK/results"
}

VERIFY_RETRY="$WORK/retry" run_units "$WORK/units"
if [[ -s "$WORK/retry" ]]; then
    WP_TIMEOUT=$((${WP_TIMEOUT:-15} * 4)) run_units "$WORK/retry"
fi

# Be sure that nothing is lost, whatever happened to xargs
total="$(grep -c . "$WORK/units")"
passed="$(grep -c '^PASS ' "$WORK/results")"
echo "Proved $passed of $total, $((total - passed)) not proved;" \
     "$skipped tests without annotations are not checked"
[[ "$passed" -eq "$total" ]] || exit 2
