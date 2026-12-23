#!/usr/bin/env bash
# Install and run the deck: PipeWire settings, afx-deck, afx-router and Mixxx.
set -uo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
BUILD=$ROOT/build/app
CONFIG=${XDG_CONFIG_HOME:-$HOME/.config}
SETTINGS=$CONFIG/afx-deck/mixxx
AUTOSTART=$CONFIG/autostart/afx-deck.desktop
OUTPUT=${AFX_OUTPUT:-FLX4}
FRAMES=${AFX_FRAMES:-256}
POWEROFF=${AFX_POWEROFF:-systemctl poweroff}

usage() {
    cat <<USAGE
usage: pi/deck.sh install         install packages, and build
       pi/deck.sh run             start the deck; Ctrl-C stops it
       pi/deck.sh autostart on    start it at login (or: off)
Run as the desktop user, not with sudo. Settings, as environment variables:
  AFX_FRAMES=512     bigger audio buffer, if 256 drops out
  AFX_OUTPUT=NAME    another audio output, default FLX4
  AFX_ROTATE=left    which way to turn a portrait screen, default right
USAGE
    exit 2
}

die() { echo "$*" >&2 && exit 1; }

# The deck keeps its own Mixxx settings, so an existing Mixxx setup is not touched.
# Mixxx rewrites this file when it closes, so only change it while Mixxx is not running.
mixxx_setting() {
    local file=$SETTINGS/mixxx.cfg
    touch "$file"
    awk -v section="[$1]" -v key="$2" -v value="$3" '
        $0 == section { print; print key, value; inside = done = 1; next }
        /^\[/ { inside = 0 }
        inside && $1 == key { next }
        { print }
        END { if (!done) printf "\n%s\n%s %s\n", section, key, value }' "$file" >"$file.new" &&
        mv "$file.new" "$file"
}

settings() {
    mkdir -p "$SETTINGS/skins"
    rm -rf "$SETTINGS/skins/AFXStrip"
    cp -r "$ROOT/mixxx/AFXStrip" "$SETTINGS/skins/"
    mixxx_setting Config ResizableSkin AFXStrip
    mixxx_setting Config ScaleFactorAuto 0
    mixxx_setting Config ScaleFactor 1
    mixxx_setting Controls show_menubar 0
    mixxx_setting Library RowHeight 40
    cat >"$SETTINGS/soundconfig.xml" <<'XML'
<!DOCTYPE SoundManagerConfig>
<SoundManagerConfig force_network_clock="0" samplerate="48000" latency="5" api="JACK Audio Connection Kit" sync_buffers="2" deck_count="2">
 <SoundDevice name="afx-1000" portAudioIndex="0">
  <output channel="0" channel_count="2" index="0" type="Master"/>
  <output channel="2" channel_count="2" index="0" type="Headphones"/>
 </SoundDevice>
</SoundManagerConfig>
XML
}

# Mixxx asks for the music folder once, and its controller page needs a mouse.
# Do both in its normal window, before the panel covers half the screen.
first_time() {
    cat <<'STEPS'
First time only. In the Mixxx window that opens:
  1. Choose your music folder. If it warns about output devices, press Continue.
  2. Open Options, Preferences, Controllers, DDJ-FLX4 and tick Enabled.
  3. Close Mixxx. The deck starts by itself.
STEPS
    mkdir -p "$SETTINGS"
    mixxx --settings-path "$SETTINGS" && touch "$SETTINGS/.ready"
}

install() {
    [ -f "$ROOT/engine/CMakeLists.txt" ] || die "The engine is missing. Run: git submodule update --init"
    local sudo=sudo
    [ "$EUID" -eq 0 ] && sudo=
    $sudo apt-get update
    $sudo apt-get install -y build-essential cmake ninja-build pkg-config \
        libsdl3-dev libjack-jackd2-dev libasound2-dev libfreetype-dev libfontconfig-dev fonts-inter \
        pipewire-jack pipewire-bin wireplumber pulseaudio-utils mixxx x11-xserver-utils xinput ||
        die "package install failed"
    # Two at a time: the engine's largest files need about 1 GB each to compile.
    cmake -S "$ROOT" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release || die "build setup failed"
    cmake --build "$BUILD" --parallel 2 || die "build failed"
    echo "Installed. Start it with: pi/deck.sh run"
}

# The panel is drawn for 1280 x 720, so make any screen show exactly that.
screen() {
    local output size width height
    output=$(xrandr | awk '/ connected primary/{print $1; found=1; exit} / connected/&&!first{first=$1} END{if(!found)print first}')
    [ -n "$output" ] || die "no screen found"
    size=$(xrandr | awk -v o="$output" '$1==o{on=1;next} /^[^ ]/{on=0} on{print $1; exit}')
    width=${size%x*} height=${size#*x} height=${height%%[!0-9]*}
    if [ "$height" -gt "$width" ]; then
        xrandr --output "$output" --rotate "${AFX_ROTATE:-right}"
    elif xrandr | awk -v o="$output" '$1==o{on=1;next} /^[^ ]/{on=0} on&&$1=="1280x720"{f=1} END{exit !f}'; then
        xrandr --output "$output" --mode 1280x720
    elif [ "$size" != 1280x720 ]; then
        xrandr --output "$output" --scale-from 1280x720
    fi
    xset s off -dpms 2>/dev/null
    # Turn touches with the picture.
    local id
    for id in $(xinput list 2>/dev/null | grep -i touch | sed -n 's/.*id=\([0-9]*\).*/\1/p'); do
        xinput map-to-output "$id" "$output" 2>/dev/null
    done
}

audio() {
    local card
    # Pro Audio shows all four outputs. WirePlumber remembers it after this.
    card=$(pactl list cards short 2>/dev/null | awk -v o="$OUTPUT" 'index($2,o){print $2; exit}')
    [ -n "$card" ] && pactl set-card-profile "$card" pro-audio
    pw-metadata -n settings 0 clock.force-rate 48000 >/dev/null || die "PipeWire is not running"
    pw-metadata -n settings 0 clock.force-quantum "$FRAMES" >/dev/null
}

# Restart a program until it ends normally or asks for something.
keep() {
    local name=$1 status
    shift
    while :; do
        "$@" &
        child=$!
        # shellcheck disable=SC2064
        trap "kill $child 2>/dev/null; exit 0" TERM
        wait "$child"
        status=$?
        [ "$status" -eq 0 ] || [ "$status" -eq 10 ] && return "$status"
        echo "$name stopped with status $status, starting it again"
        sleep "${RETRY:-0.3}"
    done
}

run() {
    [ -x "$BUILD/afx-deck" ] || die "run pi/deck.sh install first"
    [ -n "${DISPLAY:-}" ] || die "start this from the desktop, not over SSH"
    [ "${XDG_SESSION_TYPE:-x11}" = x11 ] || die "The desktop must use X11: sudo raspi-config, Advanced Options, Wayland, X11, then reboot."
    [ -f "$SETTINGS/.ready" ] || first_time || die "Mixxx did not close normally, so setup is not finished"
    settings
    screen
    audio
    local status deck router player
    cleanup() {
        trap - EXIT INT TERM
        # shellcheck disable=SC2046
        kill $(jobs -p) 2>/dev/null
        wait
        pw-metadata -n settings 0 clock.force-quantum 0 >/dev/null
        pw-metadata -n settings 0 clock.force-rate 0 >/dev/null
    }
    trap cleanup EXIT
    trap 'exit 0' INT TERM
    keep afx-deck pw-jack "$BUILD/afx-deck" --controller "$OUTPUT" &
    deck=$!
    RETRY=1 keep afx-router pw-jack "$BUILD/afx-router" --output "$OUTPUT" &
    router=$!
    # Mixxx only offers afx-1000 as a sound device if it is already there.
    for _ in $(seq 50); do
        pw-link -i 2>/dev/null | grep -q '^afx-1000:in_4' && break
        sleep 0.2
    done
    RETRY=2 keep mixxx pw-jack mixxx --full-screen --settings-path "$SETTINGS" "$@" &
    player=$!
    wait -n "$deck" "$router" "$player"
    status=$?
    if [ "$status" -eq 10 ]; then
        cleanup
        $POWEROFF
    fi
}

autostart() {
    case ${1:-} in
    on)
        mkdir -p "$(dirname "$AUTOSTART")"
        printf '[Desktop Entry]\nType=Application\nName=AFX deck\nExec="%s" run\n' "$ROOT/pi/deck.sh" >"$AUTOSTART"
        echo "The deck will start at login."
        ;;
    off) rm -f "$AUTOSTART" && echo "The deck will not start at login." ;;
    *) usage ;;
    esac
}

[ $# -ge 1 ] || usage
command=$1
shift
case $command in
install | run | autostart) "$command" "$@" ;;
*) usage ;;
esac
