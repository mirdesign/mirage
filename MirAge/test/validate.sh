#!/bin/sh
# MirAge regression test
#
# Runs ./mirage.out on the sample data in ./data and compares the output with
# the stored reference in test/expected. Every refactoring step must keep this
# output byte-for-byte identical.
#
# Usage (from any directory):
#   sh test/validate.sh            run the test
#   sh test/validate.sh --update   replace the reference with the current output
#                              (only when a change in output is intended)
#
# Exit code: 0 = identical output, 1 = difference or failed run.

set -u
cd "$(dirname "$0")/.." || exit 1

EXPECTED=test/expected
BIN=./mirage.out
LOGS="results_Raw.log results_HighSensitivity.log results_Balanced.log results_HighPrecision.log"
HASHMAP=hashmap_reference.mhm

if [ ! -x "$BIN" ]; then
    echo "FAIL  $BIN not found. Build first with: sh compile.sh"
    exit 1
fi

OUT=$(mktemp -d)
TERM=dumb "$BIN" -outputpath "$OUT" > "$OUT/run.log" 2>&1
code=$?
RES=$(ls -d "$OUT"/results_* 2>/dev/null | head -n 1)

if [ "$code" -ne 0 ] || [ -z "$RES" ]; then
    echo "FAIL  mirage.out stopped with exit code $code. Last lines of the run:"
    tail -n 20 "$OUT/run.log"
    echo "      Output kept in $OUT"
    exit 1
fi

if [ "${1:-}" = "--update" ]; then
    mkdir -p "$EXPECTED"
    for f in $LOGS; do cp "$RES/$f" "$EXPECTED/$f"; done
    sha256sum "$RES/$HASHMAP" | cut -d ' ' -f 1 > "$EXPECTED/$HASHMAP.sha256"
    rm -rf "$OUT"
    echo "Reference updated in $EXPECTED"
    exit 0
fi

fail=0
for f in $LOGS; do
    if cmp -s "$EXPECTED/$f" "$RES/$f"; then
        echo "OK    $f"
    else
        echo "FAIL  $f"
        diff "$EXPECTED/$f" "$RES/$f" | head -n 10
        fail=1
    fi
done

hash=$(sha256sum "$RES/$HASHMAP" | cut -d ' ' -f 1)
if [ "$hash" = "$(cat "$EXPECTED/$HASHMAP.sha256")" ]; then
    echo "OK    $HASHMAP (sha256)"
else
    echo "FAIL  $HASHMAP (sha256 $hash)"
    fail=1
fi

grep "Program took" "$OUT/run.log" | sed 's/^/      /'

if [ "$fail" -eq 0 ]; then
    rm -rf "$OUT"
    echo "PASS  output identical to reference"
else
    echo "      Output kept in $OUT"
fi
exit "$fail"
