#!/bin/bash
# Checks that nothing in the case collides, and that the Pi can be fitted. Needs OpenSCAD.
cd "$(dirname "$0")" || exit 1
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
hit() {  # name part [Pi offset]
    log=$(openscad -D "part=\"$2\"" -D "move=${3:-[0,0,0]}" -o "$out/$RANDOM$RANDOM.stl" enclosure.scad 2>&1)
    if grep -q 'top level object is empty' <<<"$log"; then echo "ok    $1"
    elif grep -qE 'Volumes|Facets' <<<"$log"; then echo "HIT   $1"
    else echo "ERROR $1: $(tail -1 <<<"$log")"; fi
}
export -f hit; export out
{
    for p in base_pi base_top base_lid lid_display lid_brackets display_brackets top_pi fan plugs ribbon; do
        echo "'$p' hit_$p"
    done
    echo "'air gap: Pi still clears the screen 8 mm higher' hit_top_pi '[0,0,8]'"
    # Lower the Pi in 10 mm to the right and forward, then slide it left and back.
    for z in 0 5 10 20 30 40; do echo "'fitting the Pi, $z mm up' hit_base_pi '[10,-10,$z]'"; done
    echo "'fitting the Pi, half slid' hit_base_pi '[5,-5,0]'"
} | xargs -P "$(nproc)" -L 1 bash -c 'hit "$@"' _ | sort | tee "$out/result"
! grep -qv '^ok' "$out/result"
