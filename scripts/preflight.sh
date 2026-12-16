#!/bin/bash
# The preflight of a commit (NDS-METEOR-93): builds it from scratch, runs the
# tests and reports what ran to Quasar, which decides whether it is green.
# A promotion to main is asked for only with a green preflight (AGENTS.md,
# "Releasing a version").
#
#   QUASAR_TEST_RUN_URL=<reportUrl> QUASAR_TEST_RUN_TOKEN=<token> \
#       scripts/preflight.sh <sha>
#
# The token and the address come from Quasar's start_test_run for that very
# commit. They are read from the environment and never printed: the token is
# good for one report only. The script, not a person or an agent, reports
# the result.
#
# Needs only what a Mac with the developer tools already has: bash, git,
# cmake, ctest, curl, jq and perl.

set -u

if [ $# -ne 1 ]; then
    echo "usage: QUASAR_TEST_RUN_URL=... QUASAR_TEST_RUN_TOKEN=... $0 <sha>" >&2
    exit 2
fi
if [ -z "${QUASAR_TEST_RUN_URL:-}" ] || [ -z "${QUASAR_TEST_RUN_TOKEN:-}" ]; then
    echo "preflight: QUASAR_TEST_RUN_URL and QUASAR_TEST_RUN_TOKEN must be set (from start_test_run)" >&2
    exit 2
fi
for tool in git cmake ctest curl jq perl; do
    if ! command -v "$tool" > /dev/null; then
        echo "preflight: $tool is missing" >&2
        exit 2
    fi
done

repo=$(git rev-parse --show-toplevel) || exit 2
if ! git -C "$repo" cat-file -e "$1^{commit}" 2> /dev/null; then
    git -C "$repo" fetch --quiet origin
fi
sha=$(git -C "$repo" rev-parse --verify "$1^{commit}") || {
    echo "preflight: no commit $1" >&2
    exit 2
}

# The commit is checked out on its own, away from the working copy, so that
# what is tested is exactly that commit and nothing else.
work=$(mktemp -d -t meteoroids-preflight) || exit 2
cleanup() {
    git -C "$repo" worktree remove --force "$work/source" > /dev/null 2>&1
    rm -rf "$work"
}
trap cleanup EXIT
git -C "$repo" worktree add --quiet --detach "$work/source" "$sha" || exit 2

milliseconds() {
    perl -MTime::HiRes=time -e 'printf "%d\n", time() * 1000'
}

# Each command that ran: its name, exit code and duration, one JSON object a line.
commands="$work/commands.jsonl"
: > "$commands"
all_passed=true

# Runs one step of the preflight, unless one before it failed.
step() {
    local name=$1
    shift
    if [ "$all_passed" != true ]; then
        return
    fi
    echo "preflight: $name"
    local start end code
    start=$(milliseconds)
    "$@" > "$work/$name.log" 2>&1
    code=$?
    end=$(milliseconds)
    jq -nc --arg name "$name" --argjson exitCode "$code" --argjson durationMs "$((end - start))" \
        '{name: $name, exitCode: $exitCode, durationMs: $durationMs}' >> "$commands"
    if [ "$code" -ne 0 ]; then
        all_passed=false
        echo "preflight: $name failed (exit $code); the last lines of its log:" >&2
        tail -n 30 "$work/$name.log" >&2
    fi
}

build="$work/build"
junit="$work/tests.xml"
step configure cmake -S "$work/source" -B "$build"
step build cmake --build "$build" -j "$(sysctl -n hw.ncpu)"
step tests ctest --test-dir "$build" --output-junit "$junit"

# The totals of the tests, from ctest's JUnit report.
# Its attributes may sit on lines of their own.
attribute() {
    tr '\n\t' '  ' < "$junit" \
        | sed -n "s/^[^<]*<?[^>]*>[[:space:]]*<testsuite[^>]*[[:space:]]$1=\"\([0-9]*\)\".*/\1/p"
}
total=0
failed=0
skipped=0
if [ -f "$junit" ]; then
    total=$(attribute tests)
    failed=$(attribute failures)
    skipped=$(attribute skipped)
fi
echo "preflight: $total tests, $failed failed, $skipped skipped"

report=$(jq -n \
    --arg sha "$sha" \
    --slurpfile commands "$commands" \
    --argjson total "${total:-0}" --argjson failed "${failed:-0}" --argjson skipped "${skipped:-0}" \
    '{token: env.QUASAR_TEST_RUN_TOKEN, sha: $sha, commands: $commands,
      tests: {total: $total, failed: $failed, skipped: $skipped}}') || exit 2

answer=$(printf '%s' "$report" | curl -sS -X POST -H "Content-Type: application/json" \
    --data-binary @- -w '\n%{http_code}' "$QUASAR_TEST_RUN_URL")
status=$(printf '%s' "$answer" | tail -n 1)
body=$(printf '%s' "$answer" | sed '$d')
if [ "${status:0:1}" != 2 ]; then
    echo "preflight: Quasar refused the report (HTTP $status):" >&2
    printf '%s\n' "$body" | jq 'del(.token)' >&2 2> /dev/null || printf '%s\n' "$body" >&2
    exit 1
fi
# Green is Quasar's to decide: its answer says so, wherever it puts it.
green=$(printf '%s' "$body" | jq -r '[.. | objects | select(has("green")) | .green][0] // empty' 2> /dev/null)
flags=$(printf '%s' "$body" | jq -c '[.. | objects | select(has("flags")) | .flags][0] // []' 2> /dev/null)
echo "preflight: reported to Quasar for $sha: green=${green:-unknown}, flags=${flags:-[]}"

if [ "$green" = true ] && [ "$all_passed" = true ]; then
    exit 0
fi
exit 1
