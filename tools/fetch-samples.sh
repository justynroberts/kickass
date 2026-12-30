#!/bin/bash
# MIT License - Copyright (c) fintonlabs.com
# Fetches the built-in samples from their CC0 sources and prepares them: mono, 48 kHz, 16 bit, leading silence removed,
# silence trimmed at both ends, at most 2.5 s, a short fade out, peak at -1 dB. Run from the project folder; needs curl, ffmpeg and sox.
#   tools/fetch-samples.sh [work folder]
set -euo pipefail
OUT=$(cd "$(dirname "$0")/.." && pwd)/assets/samples
WORK=${1:-$(mktemp -d)}; mkdir -p "$WORK" "$OUT"
BRD=https://raw.githubusercontent.com/sfzinstruments/karoryfer.big-rusty-drums/main
SWD=https://raw.githubusercontent.com/sfzinstruments/karoryfer.swirly-drums/main
VIR=https://raw.githubusercontent.com/sfzinstruments/virtuosity_drums/master
VCS=https://raw.githubusercontent.com/sgossner/VCSL/master
get() {  # get <file name> <url>
  local name=$1 url=${2// /%20} raw="$WORK/$1.${2##*.}"
  [ -s "$raw" ] || curl -fsSL -m 120 -o "$raw" "$url"
  ffmpeg -v error -y -i "$raw" -ac 1 -ar 48000 -c:a pcm_s24le "$WORK/$name.mono.wav"
  sox "$WORK/$name.mono.wav" "$WORK/$name.cut.wav" silence 1 1 0.4% trim 0 2.5 reverse silence 1 1 0.05% reverse
  sox "$WORK/$name.cut.wav" -b 16 "$OUT/$name.flac" fade t 0 0 0.12 norm -1
  printf '%-18s %6.2fs  %s\n' "$name" "$(soxi -D "$OUT/$name.flac")" "$2"
}
get rusty-close      "$BRD/Samples/kick_24/kick/kick/k_vl14_rr1.flac"
get rusty-overhead   "$BRD/Samples/kick_24/kick/oh/k_vl14_rr1.flac"
get rusty-open       "$BRD/Samples/kick_24_nodamp/kick/kick/k_nodamp_vl6_rr1.flac"
get rusty-open-room  "$BRD/Samples/kick_24_nodamp/kick/oh/k_nodamp_vl6_rr1.flac"
get cajon            "$SWD/Samples/cajon_kick/cajon_kick_vl13_rr1_front.wav"
get marching-beater  "$SWD/Samples/marching_kick/marching_kick_vl22_rr1_beater.wav"
get marching-reso    "$SWD/Samples/marching_kick/marching_kick_vl22_rr1_reso.wav"
get marching-hall    "$SWD/Samples/wetter/marching_kick/marching_kick_vl11_rr1_reso.wav"
get buzz             "$SWD/Samples/kick_buzz/buzz_kick_with_snare_buzz_vl11_rr1.wav"
get pedal            "$SWD/Samples/mech_noises/kick_pedal_rr1.wav"
get studio-mid       "$VIR/Samples/mid/kick/mid_kick_snoff_vl4_rr1.flac"
get studio-room      "$VIR/Samples/room/kick/room_kick_snoff_vl4_rr1.flac"
get studio-lofi      "$VIR/Samples/lofi/kick/lofi_kick_snoff_vl4_rr1.flac"
get concert-hit      "$VCS/Membranophones/Struck Membranophones/Bass Drum 1/BDrumNew_hit_v7_rr1_Sum.wav"
get concert-boom     "$VCS/Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_hit_ff.wav"
