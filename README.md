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
- **Exploration** : on marche dans le sens de la caméra, la caméra tourne autour du joueur, l'Animone de tête suit.
- **Habitants** : on leur parle (A). Mamie Rose soigne l'équipe.
- **Rencontres** dans les hautes herbes, **combats** en 3D (attaques avec les types d'Animone, efficacité, baisse de stats),
  **Bulle** pour attraper, changer d'Animone, fuir, expérience et niveaux, nouvelles attaques.
- **Menu** : l'équipe (mettre un Animone en tête), sauvegarder. Sauvegarde automatique en changeant de carte et après un combat.

## Commandes

| | Manette (Switch) | Clavier (PC) | Téléphone |
|---|---|---|---|
| Marcher | stick gauche, croix | flèches ou ZQSD/WASD | glisser à gauche de l'écran |
| Tourner la caméra | stick droit, L / R | Q / E | glisser à droite de l'écran |
| Parler, valider | A | Entrée, Espace | bouton A, toucher |
| Retour | B | Échap, Retour arrière | toucher en dehors |
| Menu | + ou X | M ou Tab | bouton Menu |

## Organisation

| Chemin | Rôle |
|---|---|
| `source/main.c` | Point d'entrée ; une seule unité de compilation : tous les `source/*.h` y sont inclus |
| `source/plat.h`, `maths.h` | Plateforme (dossiers, fichiers, fenêtre OpenGL ES 2), vecteurs et matrices |
| `source/rendu.h`, `texte.h` | Dessin 3D (shaders « toon », formes simples, ombres rondes), dessin 2D (texte, panneaux) |
| `source/entrees.h` | Clavier, manette, écran tactile |
| `source/contenu.h`, `jeu.h` | Lecture du contenu, l'équipe et la sauvegarde |
| `source/carte.h`, `monde.h` | Les cartes en 3D, l'exploration |
| `source/combat.h`, `ecrans.h` | Les combats, l'écran titre et le choix du premier Animone |
| `source/autotest.h` | Le scénario de test qui joue tout seul (`ANIMONE3D_TEST=base`) |
| `contenu/` | `jeu.json`, `types.json`, `attaques.json`, `animones/*.json` (données + modèle 3D), `cartes/*.json`, `police/` |
| `tools/convertir_cartes.py` | Convertit des cartes d'Animone (`.tmj`) en cartes 3D |
| `tools/modeles.py` | Écrit les Animones (données d'Animone + modèles 3D) |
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

Dans `contenu/animones/<id>.json`, `modele` est une liste de formes : `sphere`, `cone`, `cylindre` ou `boite`, avec
`pos` (y vers le haut, z vers l'avant), `taille` (les rayons ; pour cône et cylindre : rayon, hauteur, rayon), `rot` en degrés,
`couleur`, `lumineux` (brille dans le noir) et `miroir` (la même forme de l'autre côté). Le modèle mesure environ 1 de haut.
