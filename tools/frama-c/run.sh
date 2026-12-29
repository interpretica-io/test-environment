#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (C) 2026 Interpretica. All rights reserved.
#
# Check TE tests with Frama-C, with mocks in place of TAPI.

set -e -o pipefail

FC_DIR="$(cd "$(dirname "$0")" && pwd)"

usage() {
    cat <<EOF
Usage: $(basename "$0") -i <include dir> [options] <test.c>...

  -i <dir>    headers of an installed TE (inst/default/include)
  -c <flags>  more preprocessor flags, for example -I of the test suite
  -f <list>   functions to prove, all functions of the file by default
  -s          check that the contracts used by the test are not contradictory,
              the test must have TEST_SUCCESS
  -p          only parse the tests

Environment: FRAMA_C (frama-c), WP_PROVERS (alt-ergo,z3,cvc5),
WP_TIMEOUT (30 seconds per goal), WP_PAR (4 provers at a time),
WP_MODEL (Typed+Cast; Typed is stricter, but refuses byte buffers).

Exit status is 0 if everything is proved.
EOF
}

TE_INC=
CPP_FLAGS=
FUNCS=
MODE=prove
while getopts "i:c:f:sph" opt; do
    case "$opt" in
        i) TE_INC="$(cd "$OPTARG" && pwd)" ;;
        c) CPP_FLAGS="$OPTARG" ;;
        f) FUNCS="$OPTARG" ;;
        s) MODE=smoke ;;
        p) MODE=parse ;;
        h) usage; exit 0 ;;
        *) usage >&2; exit 2 ;;
    esac
done
shift $((OPTIND - 1))

if [[ -z "$TE_INC" || $# -eq 0 ]]; then
    usage >&2
    exit 2
fi

FRAMA_C="${FRAMA_C:-frama-c}"
if ! command -v "$FRAMA_C" >/dev/null; then
    echo "frama-c is not found, try: eval \$(opam env)" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# Axioms on strings in libc of Frama-C 33.0 are contradictory: for n = 0
# and a string without the final zero, which has negative strlen(), they
# say that strlen() is not negative. Provers do find it and "prove"
# anything. Use a copy with the condition added.
AXIOMS=__fc_string_axiomatic.h
sed -E 's/&& (strlen\(s[12]\) < n)/\&\& 0 <= \1/' \
    "$("$FRAMA_C" -print-share-path)/libc/$AXIOMS" >"$WORK/$AXIOMS"

# Functions defined in the file. The name is at the beginning of a line,
# as the TE style asks for. Without the list WP would also try to prove
# inline functions of all headers.
functions_of() {
    awk '
        /^[A-Za-z_][A-Za-z0-9_]*\(/ { name = $0; sub(/\(.*/, "", name) }
        /;[ \t]*$/ { name = "" }
        /^\{/ { if (name != "") print name; name = "" }
    ' "$1" | paste -s -d , -
}

# Print what matters from a log of Frama-C. Functions without a contract
# are only named: WP makes an arbitrary guess about them.
report() {
    awk '
        function flush() {
            if (msg ~ /Neither code nor specification for function/) {
                sub(/.*for function */, "", msg)
                sub(/,.*/, "", msg)
                print "No contract, the result is not reliable: " msg
            } else if (msg ~ /No .assigns. specification for function/) {
                sub(/.*for function ./, "", msg)
                sub(/[^A-Za-z0-9_].*/, "", msg)
                if (msg != "main")
                    print "No contract, the result is not reliable: " msg
            } else if (msg ~ /pedantic-assigns/) {
                # Pointers in contracts without \\from
            } else if (msg != "" &&
                       msg !~ /missing-spec|Undefined array-size/ &&
                       msg !~ /^\[kernel\] Parsing|goals scheduled/ &&
                       msg !~ /^\[rte|Running WP|\[Cache\]/ &&
                       msg !~ /typing:variadic.*te_errno.h/) {
                print text
            }
        }
        /^\[/ { flush(); msg = $0; text = $0; next }
        { msg = msg " " $0; text = text "\n" $0 }
        END { flush() }
    ' "$1"
}

check() {
    local file="$1"
    local funcs="${FUNCS:-$(functions_of "$file")}"
    local log
    local args
    local probe=

    [[ "$MODE" != smoke ]] || probe=-DTE_FC_PROBE

    if grep -qE '\bgoto[[:space:]]+cleanup[[:space:]]*;' "$file"; then
        echo "$file: goto cleanup is not supported, use TEST_STOP" >&2
        return 1
    fi

    args=(-machdep gcc_x86_64
          -kernel-warn-key attrs:unknown=inactive
          -kernel-warn-key typing:incompatible-types-call=inactive
          -cpp-extra-args="-include $WORK/$AXIOMS \
-include te_framac_all.h -D_GNU_SOURCE $probe \
-I$FC_DIR/include -I$FC_DIR/libc -I$TE_INC $CPP_FLAGS")

    if [[ "$MODE" != parse ]]; then
        if [[ -z "$funcs" ]]; then
            echo "$file: no functions found, use -f" >&2
            return 1
        fi
        # Tables in TE headers are constants, their contents make
        # every goal huge
        args+=(-wp -wp-rte -wp-no-init-const
               -lib-entry -wp-no-warn-memory-model
               -wp-fct "$funcs"
               -wp-prover "${WP_PROVERS:-alt-ergo,z3,cvc5}"
               -wp-timeout "${WP_TIMEOUT:-30}" -wp-par "${WP_PAR:-4}"
               -wp-model "${WP_MODEL:-Typed+Cast}" -wp-cache none)
        [[ "$MODE" != smoke ]] || args+=(-wp-prop contradiction)
    fi

    log="$WORK/log"
    if ! "$FRAMA_C" "${args[@]}" "$file" >"$log" 2>&1; then
        cat "$log" >&2
        return 1
    fi
    if [[ "$MODE" == smoke ]]; then
        # The goal is false, so it has to stay not proved
        if ! grep -qE '^\[wp\] \[(Timeout|Unknown|Stepout)\].*contradiction' \
             "$log"; then
            report "$log"
            echo "$file: contradiction in contracts or no TEST_SUCCESS" >&2
            return 1
        fi
        return 0
    fi

    report "$log"
    [[ "$MODE" == parse ]] ||
        awk '/^\[wp\] Proved goals:/ { ok = ($4 == $6) }
             END { exit !ok }' "$log"
}

result=0
for file in "$@"; do
    echo "== $file"
    check "$file" || { echo "== $file: FAILED"; result=1; }
done
exit $result
