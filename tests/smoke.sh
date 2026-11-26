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
