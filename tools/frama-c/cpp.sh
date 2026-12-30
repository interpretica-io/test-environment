#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (C) 2026 Interpretica. All rights reserved.
#
# Preprocessor for Frama-C: cpp.sh <output> <arguments of cc...>
#
# Without -CC annotations inside macros are dropped, and nobody says so. With
# it the ends of lines of a macro stay in them, and Frama-C refuses these.
set -e

out="$1"
shift
gcc -E -CC -Wno-builtin-macro-redefined "$@" -o "$out"

perl -0777 -i -pe '
    # Definitions themselves are printed too, no annotations are needed there
    s{^(#[ \t]*define\b(?:/\*.*?\*/|\\\n|[^\n])*)}
     {my $d = $1; $d =~ s{/\*.*?\*/}{ my $c = $&;
          my $n = () = $c =~ /\n/g; " " . ("\\\n" x $n) }gse; $d}gmse;
    s{/\*\@.*?\*/}{ my $a = $&; $a =~ s/\\[ \t]*\n/\n/g; $a }gse;
' "$out"
