#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")"/.. && pwd)
cd "$ROOT"

GREEN='\033[0;32m'
RED='\033[0;31m'
RESET='\033[0m'

./cleanup_ipc || true

check_msg() {
    local expected="$1"
    local actual="$2"
    if [[ "$actual" == *"MSG=\"${expected}\""* ]]; then
        echo -en "${GREEN}OK ${RESET}"
    else
        echo -en "${RED}FAIL ${RESET}"
    fi
}

check_output() {
    local expected="$1"
    local actual="$2"
    if [[ "$actual" == *"$expected"* ]]; then
        echo -en "${GREEN}OK ${RESET}"
    else
        echo -en "${RED}FAIL ${RESET}"
    fi
}

run_cmd() {
    echo "$@"
    "$@"
}

TEST='#producer and consumer works with a simple message'
run_cmd ./producent "test"
line="$(./konsument)"
echo "$line"
check_msg "test" "$line"
echo "${TEST}"

TEST='#producer saves in the chosen spot'
line="$(./producent 7 "test2")"
echo "$line"
check_output "Written to slot k=7." "$line"
echo "${TEST}"

TEST='#producer saves in the first free spot'
line="$(./producent "test3")"
echo "$line"
check_output "Written to first free slot: k=1." "$line"
echo "${TEST}"

TEST='#producer handles an empty msg'
line="$(./producent 2>&1 || true)"
echo "$line"
check_output "Usage: ./producent [k] message" "$line"
echo "${TEST}"

TEST='#producer handles if k out of range'
line="$(./producent 99 "test" 2>&1 || true)"
echo "$line"
check_output "Wrong index k=99" "$line"
echo "${TEST}"

TEST='#consumer shows all available messages'
./cleanup_ipc || true
run_cmd ./producent "foo"
run_cmd ./producent bar
run_cmd ./producent 7 "baz"
run_cmd ./konsument
actual="$(./konsument 2>&1 | sed -E 's/PID=[0-9]+/PID=XXX/')"
expected=$'[k=0] PID=XXX MSG="foo"\n[k=1] PID=XXX MSG="bar"\n[k=7] PID=XXX MSG="baz"'
check_output "$actual" "$expected"
echo "${TEST}"

TEST='#consumer shows message from the chosen spot'
./cleanup_ipc || true
run_cmd ./producent "foo"
run_cmd ./producent bar
actual="$(./konsument 1 2>&1 | sed -E 's/PID=[0-9]+/PID=XXX/')"
echo "$actual"
expected=$'[k=1] PID=XXX MSG="bar"'
check_output "$actual" "$expected"
echo "${TEST}"

TEST='#consumer removes message from the chosen spot after reading it'
./cleanup_ipc || true
run_cmd ./producent "test"
run_cmd ./konsument 0
line="$(./konsument 2>&1 || true)"
echo "$line"
expected=$'No data to display.'
check_output "$line" "$expected"
echo "${TEST}"

./cleanup_ipc || true
