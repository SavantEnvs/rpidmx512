#!/usr/bin/env bash
#
# mayhem/test.sh — RUNS the functional oracle mayhem/build.sh built (/mayhem/test_artnet): known
# Art-Net packets go into the real ArtNetNode and the replies are asserted (ArtPoll -> ArtPollReply
# with port 0x1936 and the power-on report, ArtAddress long-name programming visible in the next
# ArtPollReply, a bad packet id gets no reply). Upstream ships no tests of its own.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

RUNNER=/mayhem/test_artnet
[ -x "$RUNNER" ] || { echo "missing $RUNNER: mayhem/build.sh must build it" >&2; exit 1; }
EXPECTED=5

out="$(cd "$(mktemp -d)" && timeout 120 "$RUNNER" 2>/dev/null)"
rc=$?
echo "$out"
passed=$(grep -c '^TEST-PASS ' <<<"$out")
failed=$(grep -c '^TEST-FAIL ' <<<"$out")
# A runner that crashed, exited early or never ran its assertions counts the missing ones as failures.
if [ "$failed" -eq 0 ] && { [ "$rc" -ne 0 ] || ! grep -q '^DONE$' <<<"$out"; }; then failed=1; fi
missing=$(( EXPECTED - passed - failed ))
[ "$missing" -gt 0 ] && failed=$(( failed + missing ))
emit_ctrf "artnet-node-oracle" "$passed" "$failed" 0
