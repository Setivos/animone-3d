#!/bin/sh
# Compile la version PC et joue le scénario de test (sans fenêtre visible : Xvfb).
#   tools/test_pc.sh          compile puis lance le jeu (fenêtre)
#   tools/test_pc.sh base     compile puis joue le scénario « base » ; captures dans /tmp/animone3d
#   tools/test_pc.sh compiler compile seulement
#   tools/test_pc.sh nas      le contenu depuis un serveur local (serveur/serveur3d.py), puis sans serveur
#   tools/test_pc.sh tactile  au doigt, sur un écran de téléphone (captures 90 à 98)
#   tools/test_pc.sh enligne  jouer en ligne : serveur local + un faux joueur (tools/faux_joueur.py)
set -e
cd "$(dirname "$0")/.."
mkdir -p build-pc
gcc -O2 -g -Wall -Wno-unused-function -Wno-misleading-indentation -Wno-format-truncation -Iinclude $(sdl2-config --cflags) source/main.c -o build-pc/animone3d $(sdl2-config --libs) -lGLESv2 -lcurl -lm
echo "compilé : build-pc/animone3d"
[ -z "$1" ] && exec ./build-pc/animone3d
[ "$1" = compiler ] && exit 0
# sans le son : dans WSL, la musique des tests sortait sur les haut-parleurs du PC (ANIMONE3D_SON=1 pour l'entendre)
[ -n "$ANIMONE3D_SON" ] || export SDL_AUDIODRIVER=dummy
# la fausse manette de l'étape 112 : dans WSL, la fenêtre du jeu n'a pas le focus et SDL jetait les boutons
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
rm -rf /tmp/animone3d; mkdir -p /tmp/animone3d
# une date fixe pour le scénario (sans fête ni événement du calendrier : une fête change les cartes et les répliques) ;
# ANIMONE_DATE=… tools/test_pc.sh base pour essayer un autre jour
export ANIMONE_DATE="${ANIMONE_DATE:-2026-12-13}"
# et une heure fixe (midi) : le soir, le câlin devant l'Animone qui suit (étape 61) ne se faisait plus
export ANIMONE_HEURE="${ANIMONE_HEURE:-12}"
lancer() {
  if [ -z "$DISPLAY" ] && command -v xvfb-run >/dev/null; then
    xvfb-run -a -s "-screen 0 ${ANIMONE3D_ECRAN:-1280x720}x24" ./build-pc/animone3d
  else
    ./build-pc/animone3d
  fi
}
# attendre que le serveur local réponde (le premier lancement, qui publie tout le contenu, peut prendre plus d'une seconde)
attendre_serveur() {
  for i in $(seq 60); do
    python3 -c "import socket; socket.create_connection(('127.0.0.1', $1), 1).close()" 2>/dev/null && return 0
    sleep 0.5
  done
  echo "[test] ÉCHEC  : le serveur local (port $1) ne répond pas"; return 1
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
  # ses données à part (le contenu publié aux joueurs : donnees/contenu-publie, que le jeu change pour simuler « Publier »)
  rm -rf /tmp/animone3d-nas-donnees
  ANIMONE3D_DONNEES=/tmp/animone3d-nas-donnees ANIMONE3D_MAJ_AUTO=0 python3 serveur/serveur3d.py /tmp/animone3d-nas 8186 > /tmp/animone3d/serveur.log 2>&1 &
  SRV=$!
  attendre_serveur 8186
  export ANIMONE3D_CAPTURES=/tmp/animone3d ANIMONE3D_DATA=/tmp/animone3d/donnees ANIMONE3D_NAS=http://127.0.0.1:8186
  ok=0
  ANIMONE3D_TEST=nas ANIMONE3D_ESSAI_PUBLIE=/tmp/animone3d-nas-donnees/contenu-publie lancer || ok=1
  kill $SRV
  ANIMONE3D_TEST=nas-hors-ligne lancer || ok=1
  exit $ok
fi
if [ "$1" = enligne ]; then
  rm -rf /tmp/animone3d-parties
  ANIMONE3D_DONNEES=/tmp/animone3d-parties ANIMONE3D_MAJ_AUTO=0 python3 serveur/serveur3d.py contenu 8187 > /tmp/animone3d/serveur.log 2>&1 &
  SRV=$!
  attendre_serveur 8187
  python3 tools/faux_joueur.py http://127.0.0.1:8187 900 > /tmp/animone3d/faux_joueur.log 2>&1 &
  FAUX=$!
  # une deuxième console : Zoé (partie créée ici), qui accepte le combat et l'échange de Sam
  python3 - <<'PY'
import json, urllib.request
def api(q, d):
    r = urllib.request.Request('http://127.0.0.1:8187/api/jeu/' + q, json.dumps(d).encode(), {'Content-Type': 'application/json'})
    return json.load(urllib.request.urlopen(r, timeout=5))
p = api('creer', {'nom': 'Zoe', 'code': '1111'})
# au Village des Joueurs, Zoé a le terrain 2 : un Animone dans son enclos, une baie mûre dans son jardin (une partie d'avant le domaine : l'ancien numéro 33)
api('sauver', {'id': p['id'], 'jeton': p['jeton'], 'partie': {'carte': 'bourg-trefle', 'x': 10.5, 'z': 10.5, 'argent': 100, 'bulles': 5,
    'equipe': [{'animone': 'bulloutre', 'niveau': 6}, {'animone': 'trefflin', 'niveau': 5}],
    'reserve': [{'animone': 'mimouton', 'niveau': 7, 'ranch': 2}], 'terrain': 2, 'drapeaux': ['maison-veranda'],
    'jardin': [{'ou': 'village-joueurs:33', 'plante': 'baie', 'etape': 3, 'arrose': 1, 't': 0},
               {'ou': 'ma-maison-veranda:101', 'plante': 'baie', 'etape': 1, 'arrose': 0, 't': 0},
               {'ou': 'ferme:3', 'plante': 'baie', 'etape': 1, 'arrose': 0, 't': 0}],
    'ferme': {'champs': 12, 'epouvantail': 1, 'animaux': [{'sorte': 'poule', 'nom': 'Cocotte', 'acc': 1}]}}})      # (une plante qui a soif dans sa véranda, une autre à sa ferme)
api('quartier_choisir', {'id': p['id'], 'jeton': p['jeton'], 'terrain': 2})
json.dump({'id': p['id'], 'jeton': p['jeton']}, open('/tmp/animone3d/zoe.json', 'w'))     # (Sam écrira « comme Zoé » dans sa boîte)
PY
  export ANIMONE3D_CAPTURES=/tmp/animone3d ANIMONE3D_NAS=http://127.0.0.1:8187
  ok=0
  ANIMONE3D_TEST=enligne-zoe ANIMONE3D_DATA=/tmp/animone3d/donnees-zoe lancer > /tmp/animone3d/zoe.log 2>&1 &
  ZOE=$!
  ANIMONE3D_TEST=enligne ANIMONE3D_DATA=/tmp/animone3d/donnees lancer || ok=1
  wait $ZOE || { ok=1; echo "[test] ÉCHEC  : la console de Zoé (voir /tmp/animone3d/zoe.log)"; }
  grep "\[test\]" /tmp/animone3d/zoe.log | sed 's/^/  (Zoé) /'
  kill $FAUX $SRV 2>/dev/null || true      # (sur une machine lente, le faux joueur a déjà fini)
  python3 - <<'PY' || ok=1
import json, os
d = '/tmp/animone3d-parties/parties'
for f in os.listdir(d):
    p = json.load(open(os.path.join(d, f), encoding='utf-8'))
    if p.get('nom') == 'Zoe':
        b = p.get('boite') or []
        if len(b) == 1 and b[0]['de'] == 'Sam' and b[0]['objet'] == 'baie-douce' and b[0]['texte']:
            print('[test] OK     : la lettre de Sam (un mot et un cadeau) attend dans la boîte de Zoé, sur le NAS')
        else:
            print('[test] ÉCHEC  : la boîte de Zoé sur le NAS :', b); raise SystemExit(1)
        v = json.load(open('/tmp/animone3d-parties/visites.json', encoding='utf-8')); z = f[:-5]; l = v['livres'].get(z, {}).get('mots', [])
        if len(l) == 1 and l[0]['de'] == 'Sam' and l[0]['texte'] and [a for a in v['arroses'].get(z, []) if a['de'] == 'Sam' and a['ou'] in ('ma-maison-veranda:101', 'ferme:3')][1:]:
            print("[test] OK     : le mot de Sam dans le livre d'or de Zoé, et ses plantes arrosées (véranda et ferme), sur le NAS")
        else:
            print('[test] ÉCHEC  : visites.json :', v); raise SystemExit(1)
q = json.load(open('/tmp/animone3d-parties/quartier.json', encoding='utf-8'))['terrains']
if len(q) == 2 and '1' in q and '2' in q: print('[test] OK     : quartier.json : les terrains 1 (Sam) et 2 (Zoé)')
else: print('[test] ÉCHEC  : quartier.json', q); raise SystemExit(1)
PY
  n=$(ls /tmp/animone3d-parties/parties | wc -l)
  [ "$n" = 3 ] && echo "[test] OK     : 3 parties dans donnees/parties du serveur" || { echo "[test] ÉCHEC  : $n parties sur le serveur"; ok=1; }
  exit $ok
fi
if [ "$1" = tactile ]; then export ANIMONE3D_ECRAN=1600x720 ANIMONE3D_TACTILE=1; fi
export ANIMONE3D_TEST="$1" ANIMONE3D_CAPTURES=/tmp/animone3d ANIMONE3D_DATA=/tmp/animone3d/donnees
# un .glb « comme Blender » importé sur le NAS (étape 71)
mkdir -p /tmp/animone3d/donnees/nas/decors3d && python3 tools/glb_essai.py /tmp/animone3d/donnees/nas/decors3d/essai-blender.glb > /dev/null
# un .glb écrit par « Télécharger pour Blender » de la page d'admin (glbExporter de serveur/formes3d.js), réimporté tel quel
cp tools/essais/telecharge-admin.glb /tmp/animone3d/donnees/nas/decors3d/
# un Animone passé par Blender (« Télécharger pour Blender » → import, export glTF Binary → « Importer un .glb ») : même squelette et animations
mkdir -p /tmp/animone3d/donnees/nas/animones3d && cp tools/essais/animone-blender.glb /tmp/animone3d/donnees/nas/animones3d/essai-blender.glb
# une image peinte et un .glb peint (étape 73 : la peinture des modèles)
python3 tools/peinture_essai.py /tmp/animone3d/donnees/nas
# une partie d'Animone 2D convertie (serveur/atelier3d/convertir2d.py), chargée à l'étape 75
python3 tools/sauvegarde2d_essai.py /tmp/animone3d/partie-2d.json /tmp/animone3d/donnees/partie-convertie.json > /dev/null
lancer
