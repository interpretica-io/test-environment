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
  -v          also demand that verdicts are justified: "assert objective: ..."
              right before every TEST_SUCCESS and "assert defect: ..." right
              before every TEST_VERDICT and TEST_FAIL
  -s          check that every verdict of the test can be reached and the
              contracts used by it are not contradictory
  -t          use the contents of constant tables, those in headers too: every
              goal becomes larger
  -p          only parse the tests
  -l          only list functions of the files, nothing else is needed for it

Environment: FRAMA_C (frama-c), WP_PROVERS (alt-ergo,z3,cvc5),
WP_TIMEOUT (15 seconds per goal), WP_PAR (4 provers at a time),
WP_MODEL (Typed+Cast; Typed is stricter, but refuses byte buffers).

Exit status is 0 if everything is proved.
EOF
}

TE_INC=
CPP_FLAGS=
FUNCS=
MODE=prove
VERDICTS=
TABLES=(-wp-no-init-const)
while getopts "i:c:f:vstplh" opt; do
    case "$opt" in
        i) TE_INC="$(cd "$OPTARG" && pwd)" ;;
        c) CPP_FLAGS="$OPTARG" ;;
        f) FUNCS="$OPTARG" ;;
        v) VERDICTS=yes ;;
        s) MODE=smoke ;;
        # Without -wp-literals WP takes all characters of literals for zeros
        t) TABLES=(-wp-init-const -wp-literals) ;;
        p) MODE=parse ;;
        l) MODE=list ;;
        h) usage; exit 0 ;;
        *) usage >&2; exit 2 ;;
    esac
done
shift $((OPTIND - 1))

# Functions defined in the file. The name is at the beginning of a line,
# as the TE style asks for. Without the list WP would also try to prove
# inline functions of all headers. Parts for DEBUG are never compiled.
functions_of() {
    awk '
        /^#ifdef DEBUG$/ { debug = 1; next }
        debug && /^#if/ { debug++ }
        debug && /^#endif/ { debug-- }
        debug { next }
        /^[A-Za-z_][A-Za-z0-9_]*\(/ { name = $0; sub(/\(.*/, "", name) }
        /;[ \t]*$/ { name = "" }
        /^\{/ { if (name != "") print name; name = "" }
    ' "$1" | paste -s -d , -
}

if [[ "$MODE" == list ]]; then
    for file in "$@"; do
        functions_of "$file" | tr , '\n'
    done
    exit 0
fi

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

# Make char unsigned: then WP keeps char and uint8_t in the same memory, so
# data can go from one to the other as they do in tests.
MACHDEP=machdep.yaml
sed 's/^char_is_unsigned: false/char_is_unsigned: true/' \
    "$("$FRAMA_C" -print-share-path)/machdeps/machdep_gcc_x86_64.yaml" \
    >"$WORK/$MACHDEP"
grep -q '^char_is_unsigned: true' "$WORK/$MACHDEP"

# String literals with bytes from 0x80, escaped or not
HIGH_BYTES='"[^"]*(\\x[89a-fA-F][0-9a-fA-F]|\\[23][0-7][0-7]|'$'[\x80-\xff]'')[^"]*"'

# Print what matters from a log of Frama-C. Functions without a contract
# are only named: WP makes an arbitrary guess about them.
report() {
    awk '
        function flush() {
            if (msg ~ /Neither code nor specification for function/) {
                sub(/.*for function */, "", msg)
                sub(/,.*/, "", msg)
                print "No contract, the result is not reliable: " msg
            } else if (msg ~ /te_framac.h:[0-9]+: Warning: *Cast with/) {
                # The mocks cast on purpose
            } else if (msg ~ /No .assigns. specification for function/) {
                sub(/.*for function ./, "", msg)
                sub(/[^A-Za-z0-9_].*/, "", msg)
                if (msg != "main")
                    print "No contract, nothing is known after: " msg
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

# Names of goals that are not proved
unproved_goals() {
    sed -nE 's/^\[wp\] \[(Timeout|Unknown|Stepout|Failure)\] ([^ ]+).*/\2/p' \
        "$1"
}

# Check that every verdict can be reached: its goal is false, so it has to stay
# not proved. A goal may be split into parts, one for a way to the verdict. Not
# every way has to be possible, but at least one.
reachable() {
    grep -oE '"(goal|passed)": *("[^"]*"|true|false)' "$1" | awk '
        /^"goal"/ {
            name = $0
            sub(/^"goal": *"/, "", name)
            sub(/(_part[0-9]+)?"$/, "", name)
            all[name] = 1
        }
        /false$/ { reached[name] = 1 }
        END {
            for (name in all) {
                n++
                if (!(name in reached)) {
                    print "Out of reach: " name
                    bad = 1
                }
            }
            exit bad || !n
        }
    '
}

# Print places where a verdict is given without a reason
unjustified() {
    awk '
        function annotation(text) {
            armed = ""
            if (text ~ /assert[ \t]+objective[a-z0-9_]*:/)
                armed = "objective"
            else if (text ~ /assert[ \t]+defect[a-z0-9_]*:/)
                armed = "defect"
        }
        function need(what) {
            if (armed != what) {
                print FILENAME ":" FNR ": no \"assert " what "\" before this"
                bad = 1
            }
        }
        block != "" {
            text = text " " $0
            if (/\*\//) {
                if (block == "annotation")
                    annotation(text)
                block = ""
            }
            next
        }
        /^[ \t]*\/\/@/ { annotation($0); next }
        /^[ \t]*\/\*/ {
            block = /^[ \t]*\/\*@/ ? "annotation" : "comment"
            text = $0
            if (/\*\//) {
                if (block == "annotation")
                    annotation(text)
                block = ""
            }
            next
        }
        /^[ \t]*(\/\/.*)?$/ { next }
        /^[ \t]*#/ { next }
        /(^|[^A-Za-z0-9_])TEST_SUCCESS[ \t]*;/ { need("objective") }
        /(^|[^A-Za-z0-9_])TEST_(VERDICT|FAIL)[ \t]*\(/ { need("defect") }
        { armed = "" }
        END { exit bad }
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

    if grep -qE '\bRCF_RPC_(CALL|WAIT)\b' "$file"; then
        echo "$file: calls that do not wait for the result are not" \
             "supported" >&2
        return 1
    fi

    # Such bytes are negative for -wp-literals, but char is unsigned here:
    # the contents would contradict it and anything would be proved
    if [[ "${TABLES[*]}" == *-wp-literals* ]] &&
       LC_ALL=C grep -qE "$HIGH_BYTES" "$file"; then
        echo "$file: literals with bytes from 0x80 are not supported by -t" >&2
        return 1
    fi

    if [[ -n "$VERDICTS" ]]; then
        unjustified "$file" >&2 || return 1
    fi

    args=(-machdep "$WORK/$MACHDEP"
          -kernel-warn-key attrs:unknown=inactive
          -warn-special-float none
          -kernel-warn-key typing:incompatible-types-call=inactive
          -cpp-frama-c-compliant
          -cpp-command="$FC_DIR/cpp.sh %o %args %i"
          -cpp-extra-args="-include $WORK/$AXIOMS \
-include te_framac_all.h -D_GNU_SOURCE $probe \
-I$FC_DIR/include -I$FC_DIR/libc -I$TE_INC $CPP_FLAGS")

    if [[ "$MODE" != parse ]]; then
        if [[ -z "$funcs" ]]; then
            echo "$file: no functions found, use -f" >&2
            return 1
        fi
        # Tables in TE headers are constants, their contents make
        # every goal huge, so without -t they are not known
        args+=(-wp -wp-rte "${TABLES[@]}"
               -lib-entry -wp-no-warn-memory-model
               -wp-fct "$funcs"
               -wp-prover "${WP_PROVERS:-alt-ergo,z3,cvc5}"
               -wp-timeout "${WP_TIMEOUT:-15}" -wp-par "${WP_PAR:-4}"
               -wp-model "${WP_MODEL:-Typed+Cast}" -wp-cache none)
        [[ "$MODE" != smoke ]] || args+=(-wp-prop contradiction
                                      -wp-report-json "$WORK/goals.json")
    fi

    log="$WORK/log"
    if ! "$FRAMA_C" "${args[@]}" "$file" >"$log" 2>&1; then
        cat "$log" >&2
        return 1
    fi
    if [[ "$MODE" == smoke ]]; then
        if ! reachable "$WORK/goals.json"; then
            report "$log"
            echo "$file: a verdict is never given, or contracts are" \
                 "contradictory, or there are no verdicts" >&2
            return 1
        fi
        return 0
    fi

    report "$log"
    [[ "$MODE" != parse ]] || return 0
    # What WP guesses about such a function may be wrong
    ! grep -q 'Neither code nor specification for function' "$log" || return 1
    grep -q '^\[wp\] Proved goals:' "$log" || return 1

    local unproved
    local names
    local goal
    local left=0

    unproved="$(unproved_goals "$log")"
    if [[ -z "$unproved" ]]; then
        # Be sure that nothing is missed in the log
        awk '/^\[wp\] Proved goals:/ { ok = ($4 == $6) }
             END { exit !ok }' "$log"
        return
    fi

    # There are as many ways to the cleanup as there are checks, and provers
    # may get lost in all of them at once. Try again way by way. A number at
    # the end is of the goal or belongs to the name, so take both.
    names="$(sed -nE 's/.*_(requires|assert)_([a-z].*)$/\2/p' <<<"$unproved" |
             sed -E 'p; s/_[0-9]+$//' | sort -u | paste -s -d , -)"
    if grep -vqE '_(requires|assert)_[a-z]' <<<"$unproved" ||
       grep -q '_assert_rte_' <<<"$unproved"; then
        return 1
    fi
    if ! "$FRAMA_C" "${args[@]}" -wp-split -wp-prop="$names" "$file" \
            >"$log.split" 2>&1 ||
       ! grep -qE '^\[wp\] Proved goals: +[1-9]' "$log.split"; then
        return 1
    fi
    while read -r goal; do
        if unproved_goals "$log.split" | sed -E 's/_part[0-9]+$//' |
                grep -qxF "$goal"; then
            echo "Not proved way by way, too: $goal"
            left=1
        else
            echo "Proved way by way: $goal"
        fi
    done <<<"$unproved"
    return $left
}

result=0
for file in "$@"; do
    echo "== $file"
    check "$file" || { echo "== $file: FAILED"; result=1; }
done
exit $result
