#!/bin/sh
# Refait les musiques et les bruits propres à la 3D (contenu/musiques, contenu/sons) depuis musiques.cx.js et bruits.cx.js.
#   CHIRP=<dossier de chirp> tools/sons3d/fabriquer.sh [nom…]     (chirp : synthétiseur en JavaScript, Node ≥ 22.18 ; ffmpeg et numpy aussi)
# Une musique ou un bruit de plus : l'écrire ici, puis son nom dans contenu/sons3d.json (« musiquesDuJeu » ou « bruits »).
set -e
cd "$(dirname "$0")/../.."
[ -f "$CHIRP/bin/chirp.js" ] || { echo "CHIRP=<dossier de chirp> manque"; exit 1; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
SEULS=$(echo "$*" | tr ' ' ',')
for f in musiques bruits; do node "$CHIRP/bin/chirp.js" build tools/sons3d/$f.cx.js --out "$T" --no-preview ${SEULS:+--only "$SEULS"} || [ -n "$SEULS" ]; done
python3 tools/sons3d/niveaux.py "$T" contenu "$@"
