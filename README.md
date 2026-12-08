# Animone 3D

Prototype d'**Animone en 3D complète**, pour **Nintendo Switch (homebrew .nro)**, **Android (.apk)** et PC (pour les tests).
Même univers que [Animone](https://github.com/Setivos/animone) : les cartes, les Animones, les attaques et les types
viennent de son contenu, passés en 3D.

## Ce qu'il y a dans le prototype

- **3 cartes** en 3D, reprises d'Animone : Bourg-Trèfle, Sentier des Pâquerettes (Route 1) et Bois des Lucioles.
  Terrain en blocs avec des hauteurs, mare en creux avec de l'eau qui bouge, arbres, sapins, hautes herbes, fleurs,
  barrières, lampadaires, maisons et laboratoire. On passe d'une carte à l'autre par les chemins.
- **5 Animones** en modèles 3D (formes simples, faites en code) : Trèflin, Braisou, Bulloutre, Pioupette, Lucioly.
- **Écran titre**, choix du premier Animone parmi les trois de départ.
- **Exploration** : on marche ou on court dans le sens de la caméra, l'Animone de tête suit. On bute contre les arbres,
  les maisons et l'eau en glissant le long, et on monte les petites marches.
- **Caméra** : derrière le joueur à 6 m et 35° de haut, elle tourne autour de lui, zoome en 3 crans (4, 6, 9 m),
  revient derrière lui sur demande et se rapproche quand un arbre ou une maison la cache.
- **Habitants** : on leur parle (A). Mamie Rose soigne l'équipe.
- **Rencontres** dans les hautes herbes, **combats** en 3D (attaques avec les types d'Animone, efficacité, baisse de stats),
  **Bulle** pour attraper, changer d'Animone, fuir, expérience et niveaux, nouvelles attaques.
- **Menu** : l'équipe (mettre un Animone en tête), sauvegarder. Sauvegarde automatique en changeant de carte et après un combat.

## Commandes

| | Manette (Switch) | Clavier (PC) | Téléphone |
|---|---|---|---|
| Marcher | stick gauche, croix | flèches ou ZQSD/WASD | glisser à gauche de l'écran |
| Tourner la caméra | stick droit, L / R | Q / E | glisser à droite de l'écran |
| Courir | garder B, ou stick poussé à fond | Maj | pousser le doigt loin |
| Recentrer la caméra | ZR | C | double toucher à droite |
| Zoom (3 crans) | clic du stick droit | R, molette | |
| Parler, valider | A | Entrée, Espace | bouton A, toucher |
| Retour | B | Échap, Retour arrière | toucher en dehors |
| Menu | + ou X | M ou Tab | bouton Menu |

## Organisation

| Chemin | Rôle |
|---|---|
| `source/main.c` | Point d'entrée ; une seule unité de compilation : tous les `source/*.h` y sont inclus |
| `source/plat.h`, `maths.h` | Plateforme (dossiers, fichiers, fenêtre OpenGL ES 2), vecteurs et matrices |
| `source/modele.h` | Lecture des modèles glTF 2.0 binaires (`.glb`) : maillages, couleurs, matériaux, nœuds, squelettes, animations (avec fondu) |
| `source/rendu.h`, `texte.h` | Dessin 3D (shaders « toon », formes simples, ombres rondes), dessin 2D (texte, panneaux) |
| `source/entrees.h` | Clavier, manette, écran tactile |
| `source/contenu.h`, `jeu.h` | Lecture du contenu, l'équipe et la sauvegarde |
| `source/carte.h`, `monde.h` | Les cartes en 3D, l'exploration |
| `source/physique.h`, `camera.h` | Collisions du joueur avec le décor (cercle contre cases, glissement, marches) ; caméra d'exploration |
| `source/combat.h`, `ecrans.h` | Les combats, l'écran titre et le choix du premier Animone |
| `source/autotest.h` | Le scénario de test qui joue tout seul (`ANIMONE3D_TEST=base`) |
| `contenu/` | `jeu.json`, `types.json`, `attaques.json`, `animones/*.json` (données + formes simples), `animones3d/*.glb` (modèles 3D), `squelettes3d/*.glb` (os et animations par famille), `cartes/*.json`, `police/` |
| `tools/convertir_cartes.py` | Convertit des cartes d'Animone (`.tmj`) en cartes 3D |
| `tools/modeles.py` | Écrit les Animones (données d'Animone + modèles en formes simples) |
| `tools/gen_animone3d.py` | Écrit les modèles 3D `contenu/animones3d/<id>.glb` (glTF 2.0, avec squelette) à partir des formes simples, et les squelettes animés `contenu/squelettes3d/<famille>.glb` |
| `tools/test_pc.sh` | Compile la version PC ; `tools/test_pc.sh base` joue le scénario de test |
| `android/preparer.py` | Prépare le projet Gradle (SDL2 + code + contenu) |
| `.github/workflows/` | `tests.yml` (scénario sur chaque PR), `build.yml` (à chaque push sur `main` : tests, `.nro`, APK, Release) |

## Compiler et tester (Linux)

```bash
sudo apt install libsdl2-dev libgles-dev libegl-dev xvfb
tools/test_pc.sh          # compile et lance le jeu
tools/test_pc.sh base     # joue le scénario de test ; captures dans /tmp/animone3d
```

## Un modèle 3D d'Animone

Le jeu lit d'abord `contenu/animones3d/<id>.glb` (glTF 2.0 binaire, le format du cahier des charges) ; s'il manque ou
n'est pas lisible, il construit le modèle à partir des formes simples du `.json`. Un modèle fait dans Blender
(Fichier → Exporter → glTF 2.0, format « .glb ») peut donc remplacer le modèle généré tel quel.

Ce que le jeu lit dans un `.glb` pour l'instant : les maillages en triangles (`POSITION`, `NORMAL`, `COLOR_0`, indices),
la couleur des matériaux (`baseColorFactor`), `emissiveFactor` (la partie brille dans le noir), l'arbre des nœuds
(`matrix` ou `translation`/`rotation`/`scale`), la peau (`JOINTS_0`, `WEIGHTS_0`, `skins[0]`, 32 os au plus) et les
animations (`LINEAR` ou `STEP`). Repère : y vers le haut, z vers l'avant, environ 1 m de haut.
Pas encore : textures, niveaux de détail.

### Squelettes et animations

Comme le prévoit le cahier des charges, il y a **un squelette par famille de corps** (pour l'instant `bipede`,
`quadrupede`, `oiseau` : 8 os chacun) et ses **12 animations** sont partagées par tous les Animones de la famille :
`attente`, `marche`, `course`, `saut-de-joie`, `attaque-physique`, `attaque-distance`, `attaque-statut`, `coup-recu`,
`ko`, `entree-combat`, `sortie-bulle`, `calin`. Elles sont rangées dans `contenu/squelettes3d/<famille>.glb` et reliées
aux os de chaque Animone par leur nom (`racine`, `corps`, `tete`, `bras.g`, `jambe.d`, `patte.av.g`, `aile.d`, `queue`…).
La famille d'un Animone est `squelette` dans sa fiche ; `os` dans une forme dit quel os la porte (sinon c'est deviné).
Un `.glb` fait dans Blender peut avoir ses propres animations avec les mêmes noms : elles passent avant celles de la famille.

Dans le jeu : l'Animone qui suit attend, marche ou court avec le joueur ; en combat, il sort de sa Bulle, attaque
(physique, à distance ou de statut selon l'attaque), reçoit les coups et tombe K.O. ; au choix du premier Animone,
celui qu'on regarde saute de joie. Le passage d'une animation à l'autre se fait en fondu (0,2 s).

```bash
python3 tools/gen_animone3d.py           # réécrit tous les .glb et les squelettes animés
python3 tools/gen_animone3d.py braisou   # un seul
```

Dans `contenu/animones/<id>.json`, `modele` est une liste de formes : `sphere`, `cone`, `cylindre` ou `boite`, avec
`pos` (y vers le haut, z vers l'avant), `taille` (les rayons ; pour cône et cylindre : rayon, hauteur, rayon), `rot` en degrés,
`couleur`, `lumineux` (brille dans le noir) et `miroir` (la même forme de l'autre côté). Le modèle mesure environ 1 de haut.
