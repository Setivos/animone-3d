#!/bin/bash
# Installe, dans Ubuntu (WSL sur le PC de steve), tout ce qu'il faut pour tester et fabriquer Animone 3D sans GitHub
# (demande de steve, 2026-12-17 : « on lancera les tests ici, pas sur GitHub ; idem pour l'APK, le .nro et le NAS ») :
#   - la version PC et ses tests : gcc, SDL2, OpenGL ES (Mesa), curl, Xvfb, Pillow ;
#   - la Switch : devkitPro (devkitA64, libnx et les portlibs : SDL2, curl, Mesa…), comme l'image devkitpro/devkita64 de la CI ;
#   - Android : Java 17, le SDK (cmdline-tools, plateforme, build-tools) et le NDK, dans /opt/android-sdk ; SDL2 2.30.9 dans /opt/sdl2 ;
#   - le paquet du NAS : zip.
# Se lance en root (tools\fabriquer.bat installer le fait). Peut se relancer : ce qui est déjà là est gardé.
set -e
[ "$(id -u)" = 0 ] || { echo "À lancer en root (sudo $0)"; exit 1; }
export DEBIAN_FRONTEND=noninteractive

echo "== Paquets Ubuntu"
apt-get update -q
apt-get install -y -q build-essential pkg-config libsdl2-dev libgles-dev libegl-dev libcurl4-openssl-dev xvfb xauth \
  python3 python3-pil zip unzip rsync curl wget ca-certificates git openjdk-17-jdk-headless skopeo jq

echo "== devkitPro (Switch)"
# apt.devkitpro.org refuse les téléchargements automatiques (403) : on prend /opt/devkitpro dans leur image Docker officielle,
# celle de la CI (devkitA64, libnx et les portlibs y sont déjà), sans installer Docker.
if [ ! -f /opt/devkitpro/.complet ]; then
  IMG=$(mktemp -d /tmp/devkita64.XXXXXX)
  skopeo copy -q docker://docker.io/devkitpro/devkita64:latest "dir:$IMG"
  rm -rf /opt/devkitpro
  for c in $(jq -r '.layers[].digest' "$IMG/manifest.json"); do
    f="$IMG/${c#sha256:}"
    if tar tzf "$f" | grep -q '^opt/devkitpro/'; then tar xzf "$f" -C / --wildcards 'opt/devkitpro/*'; fi
  done
  rm -rf "$IMG"
  [ -x /opt/devkitpro/devkitA64/bin/aarch64-none-elf-gcc ] && [ -d /opt/devkitpro/portlibs/switch/lib ] || { echo "devkitPro incomplet"; exit 1; }
  touch /opt/devkitpro/.complet
fi

echo "== SDL2 pour Android"
SDL_VERSION=2.30.9
if [ ! -d /opt/sdl2/SDL2-$SDL_VERSION ]; then
  mkdir -p /opt/sdl2
  curl -fsSL --retry 3 -o /tmp/sdl.tgz "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VERSION/SDL2-$SDL_VERSION.tar.gz"
  tar xzf /tmp/sdl.tgz -C /opt/sdl2
fi

echo "== SDK et NDK Android"
SDK=/opt/android-sdk
if [ ! -x $SDK/cmdline-tools/latest/bin/sdkmanager ]; then
  mkdir -p $SDK/cmdline-tools
  curl -fsSL --retry 3 -o /tmp/cmdline.zip https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip
  rm -rf /tmp/cmdline-tools && unzip -q /tmp/cmdline.zip -d /tmp
  rm -rf $SDK/cmdline-tools/latest && mv /tmp/cmdline-tools $SDK/cmdline-tools/latest
fi
yes | $SDK/cmdline-tools/latest/bin/sdkmanager --sdk_root=$SDK --licenses >/dev/null || true
$SDK/cmdline-tools/latest/bin/sdkmanager --sdk_root=$SDK "platform-tools" "platforms;android-34" "build-tools;34.0.0" "ndk;27.2.12479018"

cat > /etc/profile.d/animone3d.sh <<'EOF'
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=/opt/devkitpro/devkitARM
export DEVKITPPC=/opt/devkitpro/devkitPPC
export ANDROID_HOME=/opt/android-sdk
export ANDROID_SDK_ROOT=/opt/android-sdk
export ANDROID_NDK_HOME=/opt/android-sdk/ndk/27.2.12479018
export PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/pacman/bin:$PATH
EOF
echo "== Tout est installé."
