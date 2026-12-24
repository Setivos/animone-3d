#!/bin/bash
# Teste et fabrique Animone 3D sur le PC (dans Ubuntu / WSL), comme le faisait GitHub Actions (build.yml, tests.yml) :
#   tools/fabriquer.sh tests     les scénarios base, nas, enligne + la mise à jour du NAS + l'atelier (captures PNG dans dist/captures)
#   tools/fabriquer.sh nro       le .nro de la Switch (et l'.elf, pour lire les plantages)
#   tools/fabriquer.sh apk       l'APK Android (signée avec android/debug.keystore)
#   tools/fabriquer.sh nas       le paquet du serveur du NAS (animone3d-nas.zip)
#   tools/fabriquer.sh sanstests le .nro, l'APK et le zip du NAS, sans jouer les tests (steve, 2026-12-24)
#   tools/fabriquer.sh tout      les tests, puis (s'ils passent) le .nro, l'APK et le zip du NAS
# Tout arrive dans dist/v0.1.<n>/. Le numéro <n> : ANIMONE3D_BUILD=<n>, sinon le suivant de dist/numero.txt
# ou de la dernière Release GitHub si elle est plus récente, le même pour le .nro, l'APK et le zip d'un même « tout ».
# Les outils s'installent avec tools/installer_outils.sh (tools\fabriquer.bat installer, depuis Windows).
set -e
cd "${ANIMONE3D_DEPOT:-$(dirname "$0")/..}"
# Sur le disque de Windows (/mnt/c, fins de ligne CRLF, lent) : on copie le dépôt tel qu'il est (même ce qui n'est pas commité)
# dans /root/animone-3d avec des fins de ligne Linux, on y travaille, puis dist/ revient dans le dépôt de Windows.
if [ -z "$ANIMONE3D_MIROIR" ] && [[ "$PWD" == /mnt/* ]]; then
  SRC=$PWD; DST=/root/animone-3d
  mkdir -p "$DST"
  rsync -a --delete --exclude /dist --exclude /build --exclude /build-pc --exclude /build-android --exclude /.idea     --exclude '*.nro' --exclude '*.elf' --exclude '*.nacp' --exclude __pycache__ "$SRC/" "$DST/"
  find "$DST" -path "$DST/.git" -prune -o -type f \( -name '*.sh' -o -name '*.c' -o -name '*.h' -o -name Makefile -o -name '*.py'     -o -name '*.java' -o -name '*.mk' -o -name '*.gradle' -o -name '*.properties' -o -name '*.js' -o -name '*.html' -o -name '*.css' \) -print0 | xargs -0 sed -i 's/\r$//'
  mkdir -p "$DST/dist" "$SRC/dist"; [ -f "$SRC/dist/numero.txt" ] && cp "$SRC/dist/numero.txt" "$DST/dist/"
  r=0; (cd "$DST" && ANIMONE3D_MIROIR=1 ANIMONE3D_DEPOT="$DST" bash tools/fabriquer.sh "$@") || r=$?
  cp -r "$DST/dist/." "$SRC/dist/"
  exit $r
fi
[ -f /etc/profile.d/animone3d.sh ] && . /etc/profile.d/animone3d.sh
QUOI=${1:-tout}

numero() {
  if [ -n "$ANIMONE3D_BUILD" ]; then echo "$ANIMONE3D_BUILD"; return; fi
  mkdir -p dist
  # le plus grand des deux : le dernier fabriqué ici, la dernière Release (GitHub en fabrique aussi)
  n=$( (git -c safe.directory='*' tag -l 'v0.1.*' | sed 's/v0\.1\.//'; cat dist/numero.txt 2>/dev/null || true) | tr -d '\r ' | grep -E '^[0-9]+$' | sort -n | tail -1)
  echo $(( ${n:-0} + 1 ))
}
N=$(numero); export ANIMONE3D_BUILD=$N
SORTIE=dist/v0.1.$N
mkdir -p "$SORTIE"
fini() { echo "$N" > dist/numero.txt; }

# les captures d'un scénario, en PNG (test_pc.sh vide /tmp/animone3d au début de chaque scénario)
captures() {
  mkdir -p "$SORTIE/captures"
  python3 -c "
import glob, os
from PIL import Image
for f in glob.glob('/tmp/animone3d/*.bmp'): Image.open(f).save('$SORTIE/captures/' + os.path.basename(f)[:-4] + '.png')
"
}

tests() {
  echo "== Tests (version PC)"
  python3 - <<'PY'
import json, glob, sys
bad = 0
for f in glob.glob('contenu/**/*.json', recursive=True):
    try: json.load(open(f, encoding='utf-8'))
    except Exception as e: print('ERREUR', f, e); bad = 1
sys.exit(bad)
PY
  for s in base nas enligne; do
    echo "-- scénario $s"
    tools/test_pc.sh "$s" 2>&1 | tee "$SORTIE/test-$s.txt" | tail -3
    captures
    grep -q " 0 erreur(s)" "$SORTIE/test-$s.txt" || { echo "ÉCHEC du scénario $s (journal : $SORTIE/test-$s.txt)"; exit 1; }
  done
  python3 tools/test_maj_nas.py
  python3 tools/test_atelier.py > "$SORTIE/test-atelier.txt" 2>&1 || { tail -20 "$SORTIE/test-atelier.txt"; echo "ÉCHEC des tests de l'atelier"; exit 1; }
  tail -1 "$SORTIE/test-atelier.txt"
  echo "Tests réussis (captures : $SORTIE/captures)"
}

nro() {
  echo "== Switch (.nro) v0.1.$N"
  [ -n "$DEVKITPRO" ] || { echo "devkitPro manque : tools/installer_outils.sh"; exit 1; }
  make -j"$(nproc)" APP_VERSION=0.1.$N ANIMONE3D_BUILD=$N
  cp animone3d.nro animone3d.elf "$SORTIE/"
}

apk() {
  echo "== Android (APK) v0.1.$N"
  [ -n "$ANDROID_HOME" ] || { echo "Le SDK Android manque : tools/installer_outils.sh"; exit 1; }
  export NDK_VERSION=$(grep Pkg.Revision "$ANDROID_NDK_HOME/source.properties" | cut -d= -f2 | tr -d ' ')
  python3 android/preparer.py /opt/sdl2/SDL2-2.30.9 build-android "$N"
  echo "sdk.dir=$ANDROID_HOME" > build-android/local.properties
  (cd build-android && chmod +x gradlew && ./gradlew --no-daemon -q assembleDebug)
  cp build-android/app/build/outputs/apk/debug/app-debug.apk "$SORTIE/animone3d.apk"
}

nas() {
  echo "== Serveur du NAS v0.1.$N"
  rm -rf build/paquet && mkdir -p build/paquet/animone3d
  cp serveur/serveur3d.py serveur/admin.html serveur/*.js \
     serveur/docker-compose.yml tools/gen_animone3d.py build/paquet/animone3d/
  cp -r serveur/atelier3d build/paquet/animone3d/atelier3d
  cp -r contenu build/paquet/animone3d/contenu
  printf '{"build": %s}\n' "$N" > build/paquet/animone3d/contenu/version.json
  rm -f "$SORTIE/animone3d-nas.zip"
  (cd build/paquet && zip -qr "../../$SORTIE/animone3d-nas.zip" animone3d)
}

case "$QUOI" in
  tests) tests ;;
  nro) nro; fini ;;
  apk) apk; fini ;;
  nas) nas; fini ;;
  sanstests) nro; apk; nas; fini ;;
  tout) tests; nro; apk; nas; fini ;;
  *) echo "usage : tools/fabriquer.sh tests|nro|apk|nas|sanstests|tout"; exit 1 ;;
esac
echo "Fini : $SORTIE"; ls -la "$SORTIE" | grep -v "^total"
