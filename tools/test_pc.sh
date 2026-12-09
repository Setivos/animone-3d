#!/bin/sh
# Compile la version PC et joue le scénario de test (sans fenêtre visible : Xvfb).
#   tools/test_pc.sh          compile puis lance le jeu (fenêtre)
#   tools/test_pc.sh base     compile puis joue le scénario « base » ; captures dans /tmp/animone3d
#   tools/test_pc.sh compiler compile seulement
#   tools/test_pc.sh nas      le contenu depuis un serveur local (serveur/serveur3d.py), puis sans serveur
#   tools/test_pc.sh enligne  jouer en ligne : serveur local + un faux joueur (tools/faux_joueur.py)
set -e
cd "$(dirname "$0")/.."
mkdir -p build-pc
gcc -O2 -g -Wall -Wno-unused-function -Wno-misleading-indentation -Wno-format-truncation -Iinclude $(sdl2-config --cflags) source/main.c -o build-pc/animone3d $(sdl2-config --libs) -lGLESv2 -lcurl -lm
echo "compilé : build-pc/animone3d"
[ -z "$1" ] && exec ./build-pc/animone3d
[ "$1" = compiler ] && exit 0
rm -rf /tmp/animone3d; mkdir -p /tmp/animone3d
lancer() {
  if [ -z "$DISPLAY" ] && command -v xvfb-run >/dev/null; then
    xvfb-run -a -s "-screen 0 1280x720x24" ./build-pc/animone3d
  else
    ./build-pc/animone3d
  fi
}
if [ "$1" = nas ]; then
  # un faux NAS : une copie du contenu dont jeu.json est un peu changé, servie par serveur3d.py
  rm -rf /tmp/animone3d-nas; cp -r contenu /tmp/animone3d-nas
  python3 - <<'PY'
import json
p = '/tmp/animone3d-nas/jeu.json'; j = json.load(open(p, encoding='utf-8'))
j['depart']['texte'][0] += ' (depuis le NAS)'
json.dump(j, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
PY
  python3 serveur/serveur3d.py /tmp/animone3d-nas 8186 > /tmp/animone3d/serveur.log 2>&1 &
  SRV=$!
  sleep 1
  export ANIMONE3D_CAPTURES=/tmp/animone3d ANIMONE3D_DATA=/tmp/animone3d/donnees ANIMONE3D_NAS=http://127.0.0.1:8186
  ok=0
  ANIMONE3D_TEST=nas lancer || ok=1
  kill $SRV
  ANIMONE3D_TEST=nas-hors-ligne lancer || ok=1
  exit $ok
fi
if [ "$1" = enligne ]; then
  rm -rf /tmp/animone3d-parties
  ANIMONE3D_DONNEES=/tmp/animone3d-parties ANIMONE3D_MAJ_AUTO=0 python3 serveur/serveur3d.py contenu 8187 > /tmp/animone3d/serveur.log 2>&1 &
  SRV=$!
  sleep 1
  python3 tools/faux_joueur.py http://127.0.0.1:8187 300 > /tmp/animone3d/faux_joueur.log 2>&1 &
  FAUX=$!
  # une deuxième console : Zoé (partie créée ici), qui accepte le combat et l'échange de Sam
  python3 - <<'PY'
import json, urllib.request
def api(q, d):
    r = urllib.request.Request('http://127.0.0.1:8187/api/jeu/' + q, json.dumps(d).encode(), {'Content-Type': 'application/json'})
    return json.load(urllib.request.urlopen(r, timeout=5))
p = api('creer', {'nom': 'Zoe', 'code': '1111'})
api('sauver', {'id': p['id'], 'jeton': p['jeton'], 'partie': {'carte': 'bourg-trefle', 'x': 10.5, 'z': 10.5, 'argent': 100, 'bulles': 5,
    'equipe': [{'animone': 'bulloutre', 'niveau': 6}, {'animone': 'trefflin', 'niveau': 5}]}})
PY
  export ANIMONE3D_CAPTURES=/tmp/animone3d ANIMONE3D_NAS=http://127.0.0.1:8187
  ok=0
  ANIMONE3D_TEST=enligne-zoe ANIMONE3D_DATA=/tmp/animone3d/donnees-zoe lancer > /tmp/animone3d/zoe.log 2>&1 &
  ZOE=$!
  ANIMONE3D_TEST=enligne ANIMONE3D_DATA=/tmp/animone3d/donnees lancer || ok=1
  wait $ZOE || { ok=1; echo "[test] ÉCHEC  : la console de Zoé (voir /tmp/animone3d/zoe.log)"; }
  grep "\[test\]" /tmp/animone3d/zoe.log | sed 's/^/  (Zoé) /'
  kill $FAUX $SRV 2>/dev/null
  n=$(ls /tmp/animone3d-parties/parties | wc -l)
  [ "$n" = 3 ] && echo "[test] OK     : 3 parties dans donnees/parties du serveur" || { echo "[test] ÉCHEC  : $n parties sur le serveur"; ok=1; }
  exit $ok
fi
export ANIMONE3D_TEST="$1" ANIMONE3D_CAPTURES=/tmp/animone3d ANIMONE3D_DATA=/tmp/animone3d/donnees
lancer
