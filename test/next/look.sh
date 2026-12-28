#!/bin/sh
# look.sh NAME SECONDS "KEYS" "SNAP TIMES" [debug]: runs the game on the Next in
# Pinesy, from the SD card. KEYS and the log are as look.lua says. It prints the
# folder with the log and the pictures. With BATMAN_NET=1 the original is not on
# the card, so the game downloads it, at real speed. BATMAN_HZ=60: 60 frames.
: "${PINESY_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for copies of the SD card}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
build=$root/build/${5:-release}; out=$root/build/test/look; mkdir -p "$out"
cp "$root/original/Batman (The Hit Squad).tzx" "$out/tape.tzx"
{
echo "put $build/Batman.nex /batman/Batman.nex"
[ "$BATMAN_NET" ] || echo "put $out/tape.tzx /batman/tape.tzx"
[ "$BATMAN_HZ" = 60 ] && echo 'autostart OUT 9275,5: OUT 9531,5'
echo 'autostart .cd "/batman"'
[ "$BATMAN_NET" ] || echo 'autostart MOVE "tape.tzx" TO "Batman (The Hit Squad).tzx"'
echo 'autostart .nexload Batman.nex'
[ "$BATMAN_NET" ] || printf 'no-network\nmame -nothrottle\n'
cat <<S
seconds $2
timeout 100
snap $4
S
} > "$out/$1.scn"
BATMAN_MAP=$build/tmp/Batman.map BATMAN_KEYS=$3 BATMAN_LOG=$out/$1.log PINESY_HARNESS_PROBE=$here/look.lua \
PINESY_HARNESS_RUNS=$out PINESY_HARNESS_IMAGES=$PINESY_HARNESS_IMAGES \
python3 "$PINESY_HARNESS/run.py" "$out/$1.scn" > "$out/$1.out" 2>&1
image=$(readlink "$out/$1/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$1/latest"
