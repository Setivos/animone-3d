#!/bin/sh
# Compile la version PC et joue le scénario de test (sans fenêtre visible : Xvfb).
#   tools/test_pc.sh          compile puis lance le jeu (fenêtre)
#   tools/test_pc.sh base     compile puis joue le scénario « base » ; captures dans /tmp/animone3d
#   tools/test_pc.sh compiler compile seulement
set -e
cd "$(dirname "$0")/.."
mkdir -p build-pc
gcc -O2 -g -Wall -Wno-unused-function -Iinclude $(sdl2-config --cflags) source/main.c -o build-pc/animone3d $(sdl2-config --libs) -lGLESv2 -lm
echo "compilé : build-pc/animone3d"
[ -z "$1" ] && exec ./build-pc/animone3d
[ "$1" = compiler ] && exit 0
rm -rf /tmp/animone3d; mkdir -p /tmp/animone3d
export ANIMONE3D_TEST="$1" ANIMONE3D_CAPTURES=/tmp/animone3d ANIMONE3D_DATA=/tmp/animone3d/donnees
if [ -z "$DISPLAY" ] && command -v xvfb-run >/dev/null; then
  xvfb-run -a -s "-screen 0 1280x720x24" ./build-pc/animone3d
else
  ./build-pc/animone3d
fi
