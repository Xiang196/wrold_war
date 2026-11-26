#!/bin/sh
# SPDX-License-Identifier: MIT
#
# Smoke tests for the wroldwar CLI. These do not replace a real unit or
# scenario test suite; they only check that the binary runs and keeps its
# basic command-line contract.

set -eu

BIN=${BIN:-./build/wroldwar}
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT INT TERM

fail() {
  printf 'FAIL: %s\n' "$1" >&2
  exit 1
}

[ -x "$BIN" ] || fail "cannot execute $BIN (run make first)"

# --help prints the version banner and usage, then exits successfully.
"$BIN" --help >"$TMP_DIR/help.txt" 2>&1 || fail "--help exited non-zero"
grep -q '^Wrold War V1\.0\.0$' "$TMP_DIR/help.txt" || fail "version banner missing"
grep -q '^Usage: wroldwar' "$TMP_DIR/help.txt" || fail "usage line missing"

# Invalid options are rejected with a non-zero exit status.
if "$BIN" --mode nope >"$TMP_DIR/bad.txt" 2>&1; then
  fail "invalid --mode was accepted"
fi
grep -q '^Error:' "$TMP_DIR/bad.txt" || fail "invalid --mode produced no error"

# Quitting at the first prompt, and EOF, both exit cleanly.
printf 'q\n' | "$BIN" --mode pvp >"$TMP_DIR/quit.txt" 2>&1 || fail "quit failed"
grep -q 'Quit\.' "$TMP_DIR/quit.txt" || fail "quit message missing"
"$BIN" --mode pvp </dev/null >"$TMP_DIR/eof.txt" 2>&1 || fail "EOF handling failed"

# The human action prompt is a two-level wizard: type, then parameters.
printf '%s\n' 1 2 1 b 1 1 q | "$BIN" --mode pvp >"$TMP_DIR/wizard-found.txt" 2>&1 || fail "wizard found path failed"
grep -q '^Choose action type:$' "$TMP_DIR/wizard-found.txt" || fail "action type prompt missing"
grep -q '^b) back$' "$TMP_DIR/wizard-found.txt" || fail "back prompt missing"
grep -q 'P1 action: FOUND FRA' "$TMP_DIR/wizard-found.txt" || fail "wizard found action missing"

# Grouped move/attack prompts; "a" selects the maximum legal count.
printf '%s\n' 1 2 1 1 2 1 1 1 1 2 1 1 1 a 1 2 2 1 1 q \
  | "$BIN" --mode pvp >"$TMP_DIR/wizard-move.txt" 2>&1 \
  || fail "wizard move/attack path failed"
grep -q '1) Move (1 source)' "$TMP_DIR/wizard-move.txt" || fail "move source count missing"
grep -q 'Count \[1\.\.1\]' "$TMP_DIR/wizard-move.txt" || fail "count prompt missing"
grep -q 'P1 action: MOVE FRA -> GER 1' "$TMP_DIR/wizard-move.txt" || fail "wizard move action missing"
grep -q 'P1 action: ATTACK GER 1' "$TMP_DIR/wizard-move.txt" || fail "wizard attack action missing"

# Back from the count prompt returns to destination selection.
printf '%s\n' 1 2 1 1 2 1 1 1 1 2 1 1 1 b 1 1 q \
  | "$BIN" --mode pvp >"$TMP_DIR/wizard-count-back.txt" 2>&1 \
  || fail "wizard count-back path failed"
grep -q 'P1 action: MOVE FRA -> GER 1' "$TMP_DIR/wizard-count-back.txt" || fail "count-back move missing"

# Invalid choices re-prompt without losing the turn.
printf '%s\n' 1 2 99 1 1 q | "$BIN" --mode pvp >"$TMP_DIR/wizard-invalid.txt" 2>&1 || fail "wizard invalid path failed"
grep -q 'Invalid choice; try again\.' "$TMP_DIR/wizard-invalid.txt" || fail "invalid choice was not rejected"
grep -q 'P1 action: FOUND FRA' "$TMP_DIR/wizard-invalid.txt" || fail "turn lost after invalid input"

# Quit and EOF work inside the action wizard, not only at the RPS prompt.
printf '%s\n' 1 2 q | "$BIN" --mode pvp >"$TMP_DIR/wizard-quit.txt" 2>&1 || fail "wizard quit failed"
grep -q 'Quit\.' "$TMP_DIR/wizard-quit.txt" || fail "wizard quit message missing"
printf '%s\n' 1 2 | "$BIN" --mode pvp >"$TMP_DIR/wizard-eof.txt" 2>&1 || fail "wizard EOF failed"
grep -q 'Quit\.' "$TMP_DIR/wizard-eof.txt" || fail "wizard EOF message missing"

# A seeded AI-vs-AI match is reproducible and reaches a result.
"$BIN" --mode aivai --seed 1 >"$TMP_DIR/match1.txt" 2>&1 || fail "seeded match failed"
"$BIN" --mode aivai --seed 1 >"$TMP_DIR/match2.txt" 2>&1 || fail "second seeded match failed"
cmp -s "$TMP_DIR/match1.txt" "$TMP_DIR/match2.txt" || fail "seeded match is not deterministic"
grep -qE '^(P1 wins!|P2 wins!|Draw\.)$' "$TMP_DIR/match1.txt" || fail "no match result"
if grep -qE 'Invalid state|Action failed' "$TMP_DIR/match1.txt"; then
  fail "seeded match reported an invalid state or failed action"
fi

# Debug mode validates the state after every action; any report is a bug.
"$BIN" --mode aivai --seed 7 --debug --max-actions 50 >"$TMP_DIR/debug.txt" 2>&1 || fail "debug match failed"
if grep -q 'Invalid state' "$TMP_DIR/debug.txt"; then
  fail "debug validation reported an invalid state"
fi

printf 'OK: smoke tests passed\n'
