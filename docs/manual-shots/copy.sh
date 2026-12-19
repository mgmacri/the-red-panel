#!/bin/sh
# Builds the firmware, takes the manual's screenshots and copies the ones the manual uses to docs/img/manual/.
#   sh docs/manual-shots/copy.sh
set -e
HERE="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$HERE"
sh tools/build.sh
python3 docs/manual-shots/gen_shots.py docs/manual-shots/manual.json
rm -rf build/manual-shots && mkdir -p build/manual-shots docs/img/manual
node sdk/tools/wasmtest.mjs build/red-panel.wasm docs/manual-shots/manual.json build/manual-shots
for n in play-idle play-playing home-play home-seq-grid sound-harmonics sound-scan sound-timbre sound-modosc \
         sound-pitch-mix gate-lpg-strike gate-envelope matrix-router matrix-sources matrix-svs keys-arp keys-keyboard \
         keys-presets fx-spring fx-leveler-playing fx-mixer seq-grid-playing seq-grid-lock-s5 sound-locked-step seq-step \
         seq-step-row2 seq-pattern seq-pattern-mutes seq-song seq-song-playing seq-song-end seq-grid-clear-sure seq-grid-cleared-undo \
         seq-grid-shift-latched play-focus play-calm play-edited play-browse play-browse-chip play-browse-undone sound-series sound-noise home-sound-noise gate-function gate-function-depths home-gate-function; do
  cp "build/manual-shots/$n.png" "docs/img/manual/$n.png"
done
# the PROJECT chapter (14): the scripted tour of ADR 0028 on the factory project (tools/preview/project.sh)
sh tools/preview/project.sh build/red-panel.wasm
for n in play-chip seq-shift section saveas-named load warn-new new-sound hold-half done-new warn-clear-patterns \
         warn-clear-tracks turn-full warn-replace calm-hold-half; do
  f=$(ls build/preview/project/p*-"$n".png | head -n 1); cp "$f" "docs/img/manual/project-$n.png"
done
echo "copied to docs/img/manual/"
