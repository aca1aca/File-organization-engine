#!/usr/bin/env bash
# End-to-end tests: drive the program through stdin and check its output.
# Usage: tests/run_tests.sh [path/to/store]
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$(cd "$(dirname "${1:-$ROOT/build/store}")" && pwd)/$(basename "${1:-build/store}")"
PASS=0
FAIL=0
WORK=""

new_workdir() {
    WORK="$(mktemp -d)"
    cp "$ROOT"/data/*.txt "$ROOT"/tests/fixtures/*.txt "$WORK"/
}

run() {   # run <input>  -> output in $OUT
    OUT="$(cd "$WORK" && printf '%b' "$1" | timeout 10 "$BIN" 2>&1)"
    STATUS=$?
}

expect() {   # expect <description> <fixed string>
    if grep -qF -- "$2" <<<"$OUT"; then
        PASS=$((PASS + 1)); printf '  \033[32mPASS\033[0m %s\n' "$1"
    else
        FAIL=$((FAIL + 1)); printf '  \033[31mFAIL\033[0m %s (missing: "%s")\n' "$1" "$2"
    fi
}

expect_re() {   # expect_re <description> <extended regex>
    if grep -qE -- "$2" <<<"$OUT"; then
        PASS=$((PASS + 1)); printf '  \033[32mPASS\033[0m %s\n' "$1"
    else
        FAIL=$((FAIL + 1)); printf '  \033[31mFAIL\033[0m %s (no match: /%s/)\n' "$1" "$2"
    fi
}

BUILD_SEQ='1\n2\ndevices.txt\npurchases.txt\nseq.bin\n'
BUILD_GAPS='1\n2\ndevices_gaps.txt\npurchases_gaps.txt\nseq.bin\n'

# ---------------------------------------------------------------------------
echo "Part 1 - sequential file"
new_workdir
run "${BUILD_SEQ}5\n3\n4\n0\n0\n"
expect    "loads 13 devices"                 "Loaded 13 devices."
expect    "loads 20 purchases"               "Loaded 20 purchases."
expect    "writes 4 blocks (f = 4)"          "Blocks written: 4"
expect_re "last block has empty slots"       "^B3 +S3 +\*"
expect_re "aggregates revenue and units"     "^B1 +S0 +5 +Sony_WH1000XM5 .* 2399\.94 +6 "
expect    "global average per unit"          "Global average revenue per unit sold: 461.70"
expect    "above-average lists Xbox"         "Xbox_Series_X (ID: 12)"
expect_re "type report: Phone"               "^Phone +\| 1028\.56 +\| 7 "
expect_re "type report: Mouse"               "^Mouse +\| 91\.81 +\| 11 "
[[ -f "$WORK/type_report.bin" ]] && { PASS=$((PASS+1)); echo "  PASS type_report.bin created"; } \
                                 || { FAIL=$((FAIL+1)); echo "  FAIL type_report.bin missing"; }
rm -rf "$WORK"

# ---------------------------------------------------------------------------
echo "Part 2 - build and layout"
new_workdir
run "${BUILD_SEQ}0\n2\n2\nstore\n7\n0\n0\n"
expect_re "index node: INT_MIN -> B0, 5 -> B1" "^I0 +-2147483648 +0 +5 +1 +-1 +-1"
expect_re "block 1 chain head is P0"         "^B1 +S0 +5 .* P0 *$"
expect_re "overflow chain 9 -> 10"           "^P0 +9 .* P1 *$"
expect_re "overflow chain ends at 13"        "^P4 +13 .* - *$"
expect    "5 overflow records"               "Overflow zone: 5 records"
rm -rf "$WORK"

# ---------------------------------------------------------------------------
echo "Part 2 - ordered insert, displacement and sorted chains"
new_workdir
# Emits escaped newlines (\\n) so $(...) cannot strip the last one.
INS() { printf '3\\n%s\\nNew_%s\\nBrand\\nPhone\\nyes\\n50\\n1\\n' "$1" "$1"; }
run "${BUILD_GAPS}0\n2\n2\nstore\n$(INS 15)$(INS 45)$(INS 55)7\n0\n1\n5\n0\n0\n"
expect    "15 goes into block 0, slot 1"     "Record (ID=15) inserted into primary block 0, slot 1."
expect    "40 is displaced into overflow"    "Record (ID=40) displaced"
expect    "45 > all keys of block 0"         "Record (ID=45) is larger than every key in block 0 -> overflow."
expect    "55 goes into block 1, slot 1"     "Record (ID=55) inserted into primary block 1, slot 1."
expect_re "block 0 chain: P5(40) -> P6(45)"  "^P5 +40 .* P6 *$"
expect_re "block 1 chain head is P7 (80)"    "^B1 +S0 +50 .* P7 *$"
expect_re "80 links before 90"               "^P7 +80 .* P0 *$"
expect_re "Part 1 stays sorted (15 in B0 S1)" "^B0 +S1 +15 +New_15"
expect    "inserts are logged"               "[LOG] 'INSERT' recorded (log ID: 3, device: 55"
expect    "shares recalculated in Part 2"    "[SHARES] Part 2 shares recalculated (total units sold: 13)"
rm -rf "$WORK"

# ---------------------------------------------------------------------------
echo "Part 2 - duplicates, delete, reuse, modify"
new_workdir
run "${BUILD_GAPS}0\n2\n2\nstore\n$(INS 20)5\n20\n$(INS 20)4\n100\n\n\n\n\n9\n\n8\n0\n1\n5\n0\n0\n"
expect    "duplicate key rejected"           "Error: a record with ID 20 already exists."
expect    "logical delete"                   "Record (ID=20) logically deleted."
expect    "delete propagated to Part 1"      "[SYNC] Record (ID=20) logically deleted in the sequential file."
expect    "deleted key can be reused"        "Record (ID=20) overwrote a deleted record in the primary zone."
expect    "modify finds record in overflow"  "Record (ID=100) written to the overflow zone."
expect    "modify propagated to Part 1"      "[SYNC] Record (ID=100) updated in the sequential file"
expect_re "modified units visible in Part 1" "^B2 +S1 +100 .* 0\.6000 +4000\.00 +9 +NO *$"
expect_re "log statistics"                   "^100 +\| 0 +\| 1 "
rm -rf "$WORK"

# ---------------------------------------------------------------------------
echo "Persistence across runs"
new_workdir
run "${BUILD_SEQ}0\n2\n2\nstore\n$(INS 14)0\n0\n"
run "1\n1\nseq.bin\n0\n2\n1\nstore\n$(INS 16)8\n0\n0\n"
expect    "existing files can be selected"   "Active files: store_index.bin, store_primary.bin, store_overflow.bin"
expect    "log numbering continues"          "log ID: 2, device: 16"
rm -rf "$WORK"

# ---------------------------------------------------------------------------
echo "Input validation and errors"
new_workdir
run "abc\n7\n1\n2\nmissing.txt\npurchases.txt\nx.bin\n3\n0\n2\n2\n"
expect    "non-numeric menu input"           "Please enter a whole number"
expect    "unknown option"                   "Unknown option."
expect    "missing input file"               "Error: cannot open 'missing.txt'."
expect    "report without active file"       "Error: no active sequential file."
expect    "EOF exits cleanly"                "Input closed - exiting."
[[ $STATUS -eq 0 ]] && { PASS=$((PASS+1)); echo "  PASS exit code 0 on EOF"; } \
                    || { FAIL=$((FAIL+1)); echo "  FAIL exit code $STATUS on EOF"; }
run "1\n2\ndevices_small.txt\npurchases.txt\nsmall.bin\n0\n2\n2\n0\n0\n"
expect    "too few records for primary zone" "at least 8 records are needed"
run "2\n3\n0\n0\n"
expect    "insert without active Part 2"     "Error: no active index-sequential file."
rm -rf "$WORK"

# ---------------------------------------------------------------------------
echo
echo "Passed: $PASS  Failed: $FAIL"
[[ $FAIL -eq 0 ]]
