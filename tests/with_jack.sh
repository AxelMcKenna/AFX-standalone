#!/usr/bin/env bash
# Run the audio test inside a private JACK server that has no sound card.
set -uo pipefail
status=0
run() {
    export JACK_DEFAULT_SERVER="afx-test-$$-$1"
    jackd --no-realtime -d dummy -r "$1" -p 256 >/dev/null 2>&1 &
    local server=$!
    jack_wait -w -t 10 >/dev/null || status=1
    "${@:2}" || status=1
    kill "$server" 2>/dev/null
    wait "$server" 2>/dev/null
}
run 48000 "$1"
run 44100 "$1" wrong-rate
exit "$status"
