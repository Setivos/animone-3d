#!/bin/sh
# Rend une icône 256 × 256 (PNG, fond transparent) de chaque Animone depuis son modèle 3D : contenu/animones2d/<id>.png
# Ces images servent de repli 2D quand un modèle manque. Une vraie image d'Animone 2D peut prendre leur place.
set -e
cd "$(dirname "$0")/.."
tools/test_pc.sh compiler
if [ -z "$DISPLAY" ] && command -v xvfb-run >/dev/null; then
  ANIMONE3D_ICONES=contenu/animones2d xvfb-run -a -s "-screen 0 1280x720x24" ./build-pc/animone3d
else
  ANIMONE3D_ICONES=contenu/animones2d ./build-pc/animone3d
fi
ls -la contenu/animones2d
