#!/bin/sh
# Run after make check with port 23053 free. Pass GrowlServerHackNoFork to test that build.
set -eu

cd "$(dirname "$0")"
tmp=$(mktemp -d "${TMPDIR:-/tmp}/growl-console.XXXXXXXX")
log=$tmp/output
../examples/"${1:-GrowlServerHack}" --console --set-nu >"$log" &
server=$!
cleanup() {
	kill "$server" 2>/dev/null || :
	wait "$server" 2>/dev/null || :
	rm -rf "$tmp"
}
trap cleanup EXIT

for attempt in 1 2 3 4 5; do
	grep -qs '^Server listening' "$log" && break
	kill -0 "$server"
	sleep 1
done
grep -q '^Server listening' "$log"

# Each invocation opens one connection to register and another to notify.
for message in one two three; do
	../examples/growlnotify "$message" libgrowl 127.0.0.1
done

# The response is sent before the server prints. Wait for the last line.
for attempt in 1 2 3 4 5; do
	grep -q 'three' "$log" && break
	sleep 1
done
test "$(grep -c '^Server listening' "$log")" -eq 1
grep '<libgrowl>' "$log" >"$log.lines"
diff -u - "$log.lines" <<'END'
1:<libgrowl>[one]
2:<libgrowl>[two]
3:<libgrowl>[three]
END
