# Animone 3D

**Animone en 3D complète**, pour **Nintendo Switch (homebrew .nro)**, **Android (.apk)** et PC (pour les tests).
Même univers que [Animone](https://github.com/Setivos/animone) : les cartes, les Animones, les attaques et les types
viennent de son contenu, passés en 3D.

## Ce qu'il y a dans le jeu

- **Les 31 cartes extérieures de la Vallée de Trèfle** en 3D, reprises d'Animone (lot 2) : Bourg-Trèfle, la Route 1,
  le Bois des Lucioles, le Désert Doré, le Col des Neiges, la Grotte Scintillante, le Village Sakura, le Volcan Braise…
  Terrain en blocs avec des hauteurs, eau (mare, mer, marais) en creux, lave, une cinquantaine de décors (arbres, cactus,
  cristaux, bambous, statues…) et une trentaine de bâtiments dessinés d'après leur nom, entrées de grottes, panneaux à lire.
  Chaque carte a son ambiance (forêt, grotte, neige, désert, volcan, marais, mer, nuages). On passe d'une carte à l'autre par les chemins.
- **Les Terres de Brumefer et l'Archipel des Marées** (régions 2 et 3, reprises d'Animone 2D, steve 2026-12-17) : 109 cartes de plus (47 dehors,
  62 intérieurs), 130 dresseurs, 13 arènes, 10 gardiens, boutiques, nids, salles de jeux et quêtes (« Le Cœur de Brume », « La Marée Noire »…). On y va en
  **bateau** depuis Port-Bleu, quand l'histoire le permet. La Grotte de Glace (on glisse tout droit), les Abysses (sous la mer), la musique de chaque région.
  La **carte du monde** et les **badges** ont une page par région (L / R).
- **34 intérieurs** dans la Vallée : maisons, boutiques, nids, arènes, salles, moulins, phare, temple… On y entre en allant sous la porte des bâtiments (passer devant ne fait pas entrer).
  Une quarantaine de meubles en 3D (lit, bibliothèque, cheminée, comptoir, aquarium, trône…), tournés dos au mur ; les murs
  entre la caméra et la pièce ne sont pas dessinés (comme une maison de poupée).
- **Les 461 Animones** d'Animone en modèles 3D. Les 10 du prototype (Trèflin, Braisou, Bulloutre…) sont faits à la main ;
  les 451 autres sont **générés** par `tools/dessin3d.py` à partir de leur « dessin » d'Animone 2D (corps, tête, oreilles,
  queue, yeux, bouche, motif, accessoire, ailes, pattes, couleurs). Le générateur refait en 3D le dessin du générateur de
  l'atelier d'Animone 2D (mêmes places, tailles et couleurs : grosse tête, grandes oreilles, queue, ailes ; corps en goutte
  ou en poire qui suit le contour 2D), avec les touches des modèles faits à la main : yeux à reflets, joues roses, museau
  et truffe, petits bras. Visage, taches et motifs sont posés sur la surface. Les 41 Animones dessinés à la main en 2D
  (sans « dessin ») ont une recette relevée sur leur image (`RELEVES`, avec bec et pinces en plus). Chacun a un squelette, 3 niveaux de détail et une image 2D.
  **Animones détaillés** (les 461) : chacun est refait avec sa propre recette (`tools/recettes3d.py` et `recettes3d_*.py`, corps communs dans
  `tools/corps3d.py`, morceaux dans `tools/detail3d.py`) et le squelette qui va à son corps : d'après leur image d'Animone 2D dans la Vallée et
  à Brumefer, d'après leur texte de présentation dans l'Archipel.
  Les modèles ne sont lus qu'au moment où ils servent (24 au plus en mémoire). On les rencontre dans toute la Vallée.
- **Animones en liberté** : à Bourg-Trèfle, les 10 se promènent, s'arrêtent et repartent (« promeneurs » dans la carte) ;
  ailleurs, quelques-uns des Animones qu'on y rencontre.
  Chaque modèle a **3 niveaux de détail** ; sans modèle 3D, l'Animone s'affiche en **image 2D** (repli 2D).
- **Cartes découpées en blocs** de 8 m : seuls les blocs dans le champ de la caméra sont dessinés.
- **Écran titre** (`source/titre.h`) : le logo, le village derrière avec le héros et les trois premiers Animones, et quatre boutons :
  - **Jouer** : les parties **en ligne** (icône du serveur) et celles de **cet appareil** (icône de la Switch, du téléphone ou de l'ordinateur),
    avec le niveau, le lieu, les badges et la date. La partie en ligne de la console s'ouvre sans code ; les autres ont un cadenas.
    Quand le serveur ne répond pas, elle continue **sur sa copie** ; au retour du serveur, le jeu montre les deux versions et demande laquelle garder
    (l'autre reste dans `enligne-<id>-ecartee.json`).
  - **Nouvelle partie** : en ligne ou sur cet appareil (trois parties : `sauvegarde.json`, `sauvegarde-2.json`, `sauvegarde-3.json` ; le jeu demande avant d'en remplacer une).
  - **Une partie de cet appareil** (Y sur sa ligne, l'engrenage au doigt) : changer son nom (12 lettres au plus, demandé aussi à la création), ou l'**envoyer sur le serveur** :
    un nom et un code, et on la continue en ligne ; celle de l'appareil reste comme elle est.
  - **Réglages** (sons, graphismes, touches, adresse du serveur) et **Quitter**, qui ferme le jeu.
  - Le logo se redessine avec `NODE_PATH=$(npm root -g) node tools/logo_titre.js`. `ANIMONE3D_APPAREIL=switch|telephone` montre les autres icônes sur PC.
- Choix du premier Animone parmi les trois de départ.
- **Exploration** : on marche ou on court dans le sens de la caméra, l'Animone de tête suit. On bute contre les arbres,
  les maisons et l'eau en glissant le long, et on monte les petites marches.
- **Caméra** : derrière le joueur à 6 m et 35° de haut, elle tourne autour de lui, se zoome librement de 2,5 à 14 m (ou en 3 crans : 4, 6, 9 m),
  revient derrière lui sur demande et se rapproche quand un arbre ou une maison la cache.
- **Habitants** : on leur parle (A). Mamie Rose soigne l'équipe. Leurs **répliques** sont celles d'Animone 2D : ce qu'ils disent
  dépend de l'histoire (drapeaux, quêtes), avec des questions à choix ; un « ! » au-dessus d'eux annonce une quête, un « ? » une quête à rendre.
- **Dresseurs** (122 dans la Vallée) : celui qui regarde le chemin voit le joueur (« ! »), vient lui parler et le défie ;
  son équipe arrive Animone après Animone, on gagne ses pièces ; une fois battu, il le dit.
  Plus tard (la Ligue gagnée, ou Brumefer sauvé), il propose une **revanche** par jour avec une équipe plus forte (deux fois plus de pièces).
- **Les 5 arènes** de la Vallée (Vague, Spore, Braise, Pétale, Flocon) : apprentis et champion, badge à la clé ;
  avec les cinq, la Porte de la Ligue s'ouvre.
- **L'histoire du Baron Ronchon** de bout en bout (le cristal du phare, les Ronchons de la côte, de la pagode et du lac,
  le Baron au Château des Nuages, la Reine Céleste), et les autres quêtes d'Animone ; les **gardiens** de la Vallée (Animones
  géants qui barrent la route), les **barrières** qui s'ouvrent avec un badge, un levier ou une visite, les dalles.
- **Coffres** (parfois fermés à clé ; un coffre ouvert disparaît), **objets par terre**, **arbustes à baies** (on cueille chaque jour), **boutiques**.
- **Sac en combat** : le bouton « Sac » (Attaque, Sac, Équipe, Fuite) ouvre deux poches, **Bulles** et **Soins** (L / R). Chaque sorte de Bulle d'Animone 2D
  a sa force (Super, Hyper, d'un type, de nuit, sous la pluie, au premier tour…, « Efficace ! » à l'écran) ; un soin ou un rappel se donne à n'importe quel
  Animone de l'équipe, puis l'adversaire joue. Un objet qui ne servirait à rien est gardé. Contre un dresseur : les soins seulement (captures `88` à `90`).
- **Rencontres** dans les hautes herbes, **combats** en 3D : les 150 attaques d'Animone ont **chacune leur effet et leur geste** en 3D (l'Animone court, bondit, plonge, mord, griffe, souffle… selon son corps ; la caméra tourne autour, `contenu/effets3d.json`), et **21 effets simples** pour les attaques créées dans l'atelier
  (flammes, vague, éclair, feuilles, rayon, explosion…), efficacité des types, priorité, forces qui montent ou baissent,
  soin, drain, **états** (poison, sommeil, paralysie, brûlure, gel, confusion) montrés sur l'Animone et dans sa fiche,
  chiffres de dégâts, écran qui tremble sur un coup fort. L'**arène** est tirée du lieu (prairie, forêt, grotte, neige,
  désert, volcan, marais, plage, nuages, maison, arène de ville). **Bulle** lancée en arc : l'Animone y est aspiré en
  lumière, 3 secousses, puis des étoiles (attrapé) ou un éclat (raté). Changer d'Animone, fuir, expérience et niveaux, nouvelles attaques.
- **Menu** (le même qu'Animone 2D, `source/menus2d.h`) : une barre de 5 gros boutons en bas (Équipe, Sac, Carte, Carnet, Plus) et un
  tiroir à onglets qu'ouvre « Plus » (Village : Aventures, Compétences, Décorer, Monter, Qui joue ? ; Collection : Animopédia, Badges,
  Collections, Cartes, Succès, Album photo ; Système : Sauvegarder, Options, Jouer à deux), avec la carte du joueur à gauche ; le **sac** a ses poches (Tout, Soins, Bulles, Divers, Jardin, Maison, Trésors ; L / R) ;
  les pages ont un habillage cosy et les icônes des objets (voir « Les icônes et les menus » ; `contenu/theme.json`, ou l'habillage en pixel art d'Animone 2D). L'**équipe** et la **fiche** de chaque Animone (stats, attaques, expérience, mettre en tête), le **sac** (soigner
  avec une baie, relever un Animone K.O.), l'**Animodex** (les 461, vus et attrapés), le **carnet** (quêtes en cours, badges,
  pièces), les **options** (images par seconde, vitesse du texte, rencontres dans les herbes, caméra inversée, gardées dans
  `options.json`), le **voyage rapide** vers n'importe quelle carte (pour tester), sauvegarder. Sauvegarde automatique en
  changeant de carte et après un combat ; elle garde aussi les drapeaux de l'histoire, les pièces et le sac.

## Commandes

| | Manette (Switch) | Clavier (PC) | Téléphone |
|---|---|---|---|
| Marcher | stick gauche, croix | flèches ou ZQSD/WASD | glisser à gauche de l'écran |
| Tourner la caméra | stick droit, L / R | Q / E | glisser à droite de l'écran |
| Courir | garder B, ou stick poussé à fond | Maj | pousser le doigt loin |
| Recentrer la caméra | ZR | C | double toucher à droite |
| Zoomer, dézoomer | stick droit haut / bas | molette, + / - | pincer à deux doigts, boutons + / - |
| Zoom (3 crans) | clic du stick droit | R | |
| Parler, valider | A | Entrée, Espace | bouton A, toucher |
| Retour | B | Échap, Retour arrière | bouton Retour (orange), toucher en dehors |
| Menu | + ou X | M ou Tab | bouton Menu |
| Choisir dans un menu, faire défiler une liste | croix, stick gauche (tenu : ça défile) | flèches | glisser dans la liste |
| Onglets, pages | L / R | Page préc. / Page suiv. | balayer |
| Monter à dos d'Animone, descendre | Y | E | menu |
| Roue des gestes (puis Y : mode photo) | ZL, clic du stick gauche | G | bouton au visage |
| Combats rapides (x2), en combat | R | Page suiv. | options |
| Renfort, en combat | X | M | bouton Renfort |
| Mesures (images par seconde, dessin) | − | F3 | |

Les manettes sont dans `source/manette.h`. Le SDL de la Switch nomme les boutons d'après leur place (son « A » est le B de la console, son « X » le Y) : le jeu
remet le vrai nom avant d'ouvrir les manettes. Seul, la dernière manette touchée mène le héros ; à deux, chacun garde la sienne. Sur Switch, un petit fil
lit les boutons 125 fois par seconde : un appui bref compte même quand une image est longue. Étape 112 du scénario (une fausse manette rangée comme celle de la Switch).

Au doigt (Android, ou dès qu'on touche l'écran de la Switch), l'interface est plus grande (le menu a de gros boutons, comme Animone 2D),
et une option se choisit d'un premier toucher puis se change d'un deuxième (pour ne pas couper les rencontres sans le vouloir).
Chaque page du menu a ses boutons (`source/tactile.h`) : « Mettre en tête » dans l'équipe et sur la fiche, « < Page » / « Page > » dans
l'Animopédia, « Région > » des badges, « Déposer » / « Prendre » de la réserve, « Acheter », les onglets Médailles / Titres / Saison… On peut aussi
balayer vers la gauche ou la droite (page suivante, Animone suivant) et glisser de haut en bas pour faire défiler les listes. Toucher une ligne la
choisit ; la toucher encore l'ouvre ; dans la boutique, la réserve et le marché, seul le bouton agit.
Dans les hautes herbes, si les rencontres sont coupées, le jeu le dit : « Menu > Options > Rencontres ».

## Organisation

| Chemin | Rôle |
|---|---|
| `source/main.c` | Point d'entrée ; une seule unité de compilation : tous les `source/*.h` y sont inclus |
| `source/plat.h`, `maths.h` | Plateforme (dossiers, fichiers, fenêtre OpenGL ES 2), vecteurs et matrices |
| `source/modele.h` | Lecture des modèles glTF 2.0 binaires (`.glb`) : maillages, couleurs, matériaux, nœuds, squelettes, animations (avec fondu) |
| `source/rendu.h`, `texte.h` | Dessin 3D (shaders « toon », formes simples, ombres rondes, blocs et champ de vision, compteurs par image), dessin 2D (texte, panneaux) |
| `source/image.h` | Images PNG (`stb_image`) et panneaux 2D tournés vers la caméra (repli 2D) |
| `source/entrees.h` | Clavier, manette, écran tactile |
| `source/tactile.h` | Au doigt : les boutons de chaque page du menu, balayer |
| `source/regles.h` | **Copie automatique** des règles de calcul d'Animone 2D (stats, crans, dégâts, capture, expérience) : ne pas modifier ici |
| `source/nature.h`, `source/vie_nature.h` | La nature qui vit : vent, herbe, eau, sols, traces de pas, oiseaux, papillons, poissons, nuages, brouillard |
| `source/sauvages.h`, `source/allures.h`, `source/variantes.h` | Les Animones sauvages visibles, la façon de se déplacer de chaque squelette, les variantes rares |
| `source/vie_village.h` | La vie du village : la maison de chaque habitant, ses horaires, ses activités, la pluie, le marché, les fêtes de quartier |
| `source/promeneurs.h` | Les Animones en liberté qui se promènent dans une carte |
| `source/nas.h` | Le contenu depuis le NAS : liste des fichiers, téléchargement de ce qui a changé, copie pour jouer sans NAS |
| `source/en_ligne.h` | Jouer en ligne : parties sur le NAS (nom + code), les autres joueurs sur la carte, « Qui joue ? » |
| `tools/faux_joueur.py` | Un faux joueur en ligne pour le scénario `enligne` |
| `source/contenu.h`, `jeu.h` | Lecture du contenu, l'équipe et la sauvegarde |
| `source/carte.h`, `monde.h` | Les cartes en 3D, l'exploration |
| `source/physique.h`, `camera.h` | Collisions du joueur avec le décor (cercle contre cases, glissement, marches) ; caméra d'exploration |
| `source/combat.h`, `ecrans.h`, `titre.h` | Les combats (sauvages et dresseurs), le choix du premier Animone, l'écran titre |
| `source/histoire.h` | Drapeaux, répliques des habitants, dresseurs, quêtes et carnet, badges, barrières, gardiens, coffres, arbustes |
| `source/menus.h` | Les menus : équipe, fiche, sac, Animodex, options, voyage rapide, boutiques |
| `source/menus2d.h` | Le dessin des menus comme Animone 2D : barre, tiroir « Plus », pages, équipe, fiche, Animopédia, badges, carnet |
| `source/icones.h` | Les icônes des objets et des menus, les objets qu'on vient de recevoir |
| `source/autotest.h` | Le scénario de test qui joue tout seul (`ANIMONE3D_TEST=base`) |
| `contenu/` | `jeu.json`, `types.json`, `attaques.json`, `animones/*.json` (données + formes simples), `animones3d/*.glb` (modèles 3D), `animones2d/*.png` (images du repli 2D), `squelettes3d/*.glb` (os et animations par famille), `cartes/*.json`, `police/` |
| `tools/convertir_cartes.py` | Convertit des cartes d'Animone (`.tmj`) en cartes 3D |
| `tools/modeles.py` | Écrit les Animones (données d'Animone + modèles en formes simples) |
| `tools/copier_histoire.py` | Copie d'Animone 2D les quêtes, les badges et les objets (`contenu/quetes.json`, `badges.json`, `objets.json`) |
| `tools/test_maj_nas.py` | Essaie la mise à jour du serveur du NAS depuis un faux GitHub |
| `tools/gen_animone3d.py` | Écrit les modèles 3D `contenu/animones3d/<id>.glb` (glTF 2.0, avec squelette) à partir des formes simples, et les squelettes animés `contenu/squelettes3d/<famille>.glb` |
| `tools/test_pc.sh` | Compile la version PC (`compiler` : compile seulement) ; `tools/test_pc.sh base` joue le scénario de test ; `nas` : le contenu depuis un serveur local |
| `serveur/serveur3d.py`, `serveur/admin.html`, `serveur/docker-compose.yml` | Le serveur d'Animone 3D sur le NAS (port 8886) ; voir `docs/NAS.md` |
| `tools/copier_regles.py` | Recopie `source/regles.h` depuis Animone 2D (GitHub avec `gh`, ou `--depuis ../animone`) ; `--verifier` dit si la copie est à jour |
| `tools/icones.sh` | Réécrit les images 2D `contenu/animones2d/<id>.png` (256 px) en photographiant les modèles 3D |
| `include/` | `stb_image.h` (lecture des PNG), `stb_image_write.h` (écriture, PC seulement) |
| `android/preparer.py` | Prépare le projet Gradle (SDL2 + code + contenu) |
| `.github/workflows/` | `tests.yml`, `build.yml` (tests, `.nro`, APK, Release) : à la main seulement, en secours de `tools\fabriquer.bat publier` |

## Compiler et tester (Linux)

```bash
sudo apt install libsdl2-dev libgles-dev libegl-dev libcurl4-openssl-dev xvfb
tools/test_pc.sh          # compile et lance le jeu
tools/test_pc.sh base     # joue le scénario de test ; captures dans /tmp/animone3d
tools/test_pc.sh nas      # le contenu depuis un serveur local, puis sans serveur
tools/test_pc.sh enligne  # jouer en ligne : serveur local et un faux joueur
tools/test_pc.sh tactile  # au doigt, sur un écran de téléphone (captures 90 à 98)
```

## Un modèle 3D d'Animone

Le jeu lit d'abord `contenu/animones3d/<id>.glb` (glTF 2.0 binaire, le format du cahier des charges) ; s'il manque ou
n'est pas lisible, il construit le modèle à partir des formes simples du `.json`. Un modèle fait dans Blender
(Fichier → Exporter → glTF 2.0, format « .glb ») peut donc remplacer le modèle généré tel quel.

Ce que le jeu lit dans un `.glb` pour l'instant : les maillages en triangles (`POSITION`, `NORMAL`, `COLOR_0`, indices),
la couleur des matériaux (`baseColorFactor`), `emissiveFactor` (la partie brille dans le noir), l'arbre des nœuds
(`matrix` ou `translation`/`rotation`/`scale`), la peau (`JOINTS_0`, `WEIGHTS_0`, `skins[0]`, 32 os au plus) et les
animations (`LINEAR` ou `STEP`). Repère : y vers le haut, z vers l'avant, environ 1 m de haut.
Les niveaux de détail se lisent avec l'extension `MSFT_lod` (3 niveaux : proche, moyen au-delà de quelques mètres,
loin au-delà de 14 m). Pas encore : textures.

### Squelettes et animations

Comme le prévoit le cahier des charges, il y a **un squelette par famille de corps** (`bipede`, `quadrupede`,
`oiseau`, `dragon`, `griffon` (quatre pattes et des ailes), `slime`, `poisson`, `serpent`, `insecte` — aussi araignées et crabes —, `tentacules`, `fantome`, `roulant` : 7 à 18 os) et ses **12 animations** sont partagées par tous les Animones de la famille :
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
python3 tools/recettes3d.py pyrenard     # d'abord refaire la fiche d'un Animone détaillé depuis sa recette
```

Dans `contenu/animones/<id>.json`, `modele` est une liste de formes : `sphere`, `cone`, `cylindre` ou `boite`, avec
`pos` (y vers le haut, z vers l'avant), `taille` (les rayons ; pour cône et cylindre : rayon, hauteur, rayon), `rot` en degrés,
`couleur`, `lumineux` (brille dans le noir) et `miroir` (la même forme de l'autre côté). Le modèle mesure environ 1 de haut.
Les modèles générés ajoutent : la forme `tour` (de révolution, `profil` = [[y, r], …] de bas en haut : corps en goutte ou
en poire), `detail` (`fin` : plus de facettes de près ; `petit` : peu de facettes pour les yeux, taches, griffes) et
`tete` (la forme qui porte l'os de la tête).

### Niveaux de détail, repli 2D et budget

- `tools/gen_animone3d.py` écrit 3 niveaux par modèle (par exemple Trèflin : 3064, 1468 et 380 triangles).
- Si un Animone n'a ni `.glb` ni formes simples, le jeu affiche `contenu/animones2d/<id>.png` sur un panneau tourné
  vers la caméra, en exploration comme en combat. `tools/icones.sh` refait ces images à partir des modèles 3D.
- Le scénario de test compte les appels de dessin et les triangles d'une image du village et vérifie le budget
  (300 appels, 150 000 triangles au plus). Capture `13-repli-2d` : un combat avec un Animone sans modèle 3D.

## Les règles partagées avec Animone 2D

Les formules de calcul (stats, crans de stats, dégâts, coups critiques, capture, expérience) sont celles d'Animone 2D.
Elles vivent dans `source/regles.h` du dépôt d'Animone, un fichier sans état du jeu, et `tools/copier_regles.py`
le recopie tel quel ici. Pour changer une règle : la changer dans Animone 2D, puis relancer
`python3 tools/copier_regles.py` (le scénario de test vérifie quelques nombres calculés par Animone 2D).

## Le contenu depuis le NAS

Animone 3D a son propre serveur sur le NAS (`serveur/serveur3d.py`, port 8886, à côté de celui d'Animone 2D).
Au lancement, le jeu affiche « Mise à jour du contenu » et ne télécharge que les fichiers qui ont changé ; il en garde
une copie et, sans NAS, joue avec elle (ou avec le contenu rangé dans le jeu). Installation et réglages : [docs/NAS.md](docs/NAS.md).
Quand le jeu revient au premier plan après plus de 3 secondes derrière une autre appli (Android : bouton Accueil puis l'icône,
le jeu reprend sans être relancé), il redemande au NAS ce qui a été publié entre-temps, dans un fil à part, et relit la carte
où l'on est si elle a changé (« Carte mise à jour depuis le NAS ») ; le reste du contenu est pris au prochain lancement.
Chaque Release contient `animone3d-nas.zip` (le serveur et le contenu). Avec un jeton GitHub réglé sur la page
`http://<nas>:8886/maj`, le serveur installe tout seul chaque nouvelle Release (il garde les fichiers changés à la main sur le NAS),
et le jeu n'utilise pas un NAS resté sur une Release plus ancienne que lui (`contenu/version.json`).
La **page d'admin** `http://<nas>:8886/admin` (`serveur/admin.html`, mot de passe choisi à la première visite) montre l'état,
les mises à jour, le contenu (envoyer un fichier, remettre celui de la Release), les consoles qui se connectent et le journal.

## Porte A

Le cahier des charges fixe la Porte A : **Bourg-Trèfle et 10 Animones à 30 images par seconde sur Switch**.
Le scénario de test place les 10 Animones à l'image dans Bourg-Trèfle (capture `14-porte-a`) et vérifie le budget :
environ 50 appels de dessin et 42 000 triangles, pour un budget de 300 appels et 150 000 triangles.
Sur la console, le bouton **−** affiche les images par seconde (en vert à partir de 29) pour la mesure réelle.

## Lot 2 : la Vallée de Trèfle (puis Brumefer et l'Archipel)

Toutes les régions d'un coup : `python3 tools/convertir_cartes.py <contenu d'Animone> --tout` (179 cartes ; étape 76 du scénario, captures `82-…` à `87-…`).

Les cartes viennent d'Animone : `python3 tools/convertir_cartes.py <contenu d'Animone> --vallee` convertit toutes les
cartes extérieures de la région 1 (`monde.json`), puis tous les intérieurs qu'on atteint par leurs portes (65 cartes). Les sols, décors et bâtiments gardent leur nom d'Animone ; la carte dit
lesquels bloquent ou sont des hautes herbes (propriétés des jeux de tuiles), et `source/decors.h` dessine chaque nom
(un nom inconnu devient un rocher ou une touffe). Le scénario de test visite les 65 cartes, vérifie que chaque passage
mène à une carte et que chacune tient le budget (la plus lourde, le Bois des Champignons : environ 95 000 triangles),
prend les captures `15-desert` à `21-arene`, puis entre chez Mamie Rose par la porte et ressort.
`24-animones-generes` montre 32 des modèles générés. Le combat : `88-…` montre huit des 150 attaques, `22-effets` montre les 21 effets d'attaque, `23-combat-desert` un combat dans le désert (flammes, poison, dégâts).

### Dresseurs, arènes, histoire et quêtes

`python3 tools/copier_histoire.py <contenu d'Animone>` copie les quêtes, les badges et les objets ; le convertisseur de cartes
garde les dresseurs (équipe, pièces, vue, regard), les répliques des habitants, les gardiens, barrières, leviers, dalles,
coffres, objets, arbustes et marchands. Tout repose sur les **drapeaux** de la partie, avec les mêmes noms qu'Animone 2D
(`badge-vague`, `quete:<id>`, `dresseur:<carte>:<id>`, `visite:<carte>`, `badges-r1-5`…). Le scénario de test (étapes 46 à 56)
se fait voir par un dresseur de la Route 1, bat les 5 champions (la Porte de la Ligue s'ouvre), joue l'histoire du Baron Ronchon
jusqu'au merci de la Reine Céleste, bat un gardien, tire un levier, ouvre le carnet, utilise une baie, regarde l'Animodex et la fiche,
change une option, voyage, achète une Bulle, ouvre un coffre, cueille des baies et ramasse un objet (captures `25` à `38`).

### Le combat complet

Comme Animone 2D : chaque espèce a son **talent** (Courage, Robuste, Intimidant, Absorbe-onde…, « talent » de la fiche), les
Animones peuvent **tenir un objet** (Bandeau Force, Miettes de Goûter, Baie de Secours, amulettes… ; Sac → l'objet → l'Animone,
Y dans la fiche pour le reprendre), la **météo** de la carte compte (la pluie renforce les Onde, la neige pique ; `meteo` des cartes,
`combat.json` copié par `copier_histoire.py`), la **difficulté** se choisit dans les options (Facile, Normal, Défi avec un niveau
maximum selon les badges). Les attaques montrent leur force contre l'adversaire (x2, x0,5) et leur priorité ; une **5e attaque**
fait choisir laquelle oublier. Les **évolutions** (au niveau, par amitié, avec la Pierre Soleil) ont leur scène (`source/evolution.h`) ;
l'**amitié** (5 cœurs dans la fiche) grandit en marchant, en gagnant, avec les friandises, et aide à tenir bon. Un Animone sauvage
sur 200 est **brillant** (doré, avec des étincelles). Étape 57 du scénario, captures `39` à `42`.

### Le jour, la nuit et la météo

L'heure du jeu est celle de l'horloge (comme Animone 2D) : le soir le ciel rougit, la nuit tout devient bleu sombre et les étoiles
apparaissent, les lampes et les fenêtres restent allumées. La **météo** de chaque carte (`meteo`, tirée toutes les 3 heures, ou de
saison avec `meteoDate`) se voit : pluie, neige, brume, pétales, lucioles, aussi pendant les combats. Les **rencontres** suivent le
moment (`moment` des rencontres : jour, nuit, pluie, neige, rare ; ou une `date`) ; les **hautes herbes rares** ont leurs Animones
à elles et deux fois plus de brillants. Pour essayer : `ANIMONE_HEURE=23`. Étape 58 du scénario, captures `43` à `48`.

**L'heure et la météo à l'écran** (demande de steve, 2026-12-24) : en haut à gauche, pendant qu'on se promène, une petite étiquette donne l'heure du
jeu et le temps de la carte (« 14 h 05 · Pluie »), avec son icône : soleil, lune, pluie, orage, neige, brume, vent, pétales, feuilles, lucioles. Dans une maison
ou une grotte, il n'y a que l'heure. « En ligne : … » est juste dessous. Étape 114 du scénario.

**Temps et météo dans l'admin** (demande de steve, 2026-12-20) : l'onglet **Temps et météo** de `http://<nas>:8886/admin` règle la
vitesse du temps du jeu (normale, x2 … x72 = une journée en 20 min, une durée au choix, ou arrêté), met l'heure à la main, revient à
l'heure réelle du NAS, et peut mettre une météo sur toutes les cartes du dehors pendant un moment. Le NAS donne ce temps à toutes les
consoles (`/api/temps` au lancement, puis `temps` dans chaque présence en ligne ; `temps_admin` / `temps_vue` de `serveur3d.py`,
`donnees/temps.json`) ; le jeu (`TJ`, `tempsJeuSec`, `tempsLire` de `carte.h`) le fait avancer à la même vitesse, le garde dans
`<données>/temps.json` pour jouer sans le NAS, et tire la météo de chaque carte à partir de ce temps (une toutes les 3 heures du jeu) :
la même pour tous les joueurs en ligne. Étape 78 du scénario (capture `98-temps-nuit-neige`), `python3 tools/test_temps.py` pour le serveur.

### Obstacles, rochers, sources, messages et scènes

Comme Animone 2D : des **obstacles** bouchent des passages (ronces, rocher fissuré, feu, tas de feuilles, Animone grognon, glace…) ;
un Animone du bon type de l'équipe les dégage (A devant l'obstacle). Les **rochers** se poussent en marchant dedans et gardent
leur place ; **A** devant un rocher le tient : reculer le tire, avancer le pousse, A ou B le lâche (`rocherTenirMaj`, étape 117, au doigt 133),
donc un rocher coincé dans un angle en ressort toujours ; posé sur une **dalle**, un rocher pose son drapeau. Une **source** soigne l'équipe. Un **message** s'affiche quand on
marche sur sa case (une fois, ou fait venir un habitant). Une **scène** enchaîne des étapes (dire, marcher, venir, bulle, attendre,
actions, combat), toute seule ou sur une case : celle du laboratoire accueille le joueur. Les **lumières** s'allument le soir
(toujours dans une grotte ou une maison). Étape 59 du scénario, captures `49` à `54`.

### Montures, surf, pêche, grottes sombres, Répulsif et carte du monde

Comme Animone 2D : un Animone de l'équipe qui sait porter (« monture » dans sa fiche) permet de **monter** sur son dos (Y, ou
« Monter » dans le menu ; on va bien plus vite). Face à l'eau, un Animone qui **nage** (« nage », ou un Animone Onde) porte le
joueur sur l'eau ; on redescend sur la rive. A face à l'eau d'une carte qui a des rencontres « eau » : la **pêche** (attendre que
ça morde, puis ferrer trois fois dans la zone verte ; parfois un objet). Les **grottes sombres** (« sombre ») ne montrent presque
rien sans un Animone Flamme ou Étincelle ; avec lui, une grande lumière (17 m, `lampePoser` de carte.h) suit le joueur, aussi en combat. Le **Répulsif** (Sac) chasse les rencontres pendant 100 pas. La **carte du monde**
(menu) est l'écran d'Animone 2D (`source/carte2d.h`) : une île sur la mer par région, ses paysages, les zones visitées et leurs voisines, les badges des
arènes, les gardiens, la quête en cours, les copains en ligne, et la fiche de la zone ; avec un Animone Brise, A (« Voyager ici ») sur une zone déjà visitée.
Tous les Animones d'une zone attrapés : une étoile, et le cadeau « recompense » de `monde.json`. Étape 60 du scénario, captures `55` à `59`.

### Jouer en ligne

Comme Animone 2D, mais sur le serveur d'Animone 3D (celui de la 2D ne change pas) : à l'écran titre, **Jouer** montre
les parties du NAS. On en crée une (un nom tapé au clavier à l'écran, puis un code à 4 chiffres) ou on ouvre la sienne avec
son code ; la console garde un jeton pour **reprendre** sans retaper le code. La partie est sauvegardée sur le NAS
(`donnees/parties/<id>.json` à côté de `serveur3d.py`, code salé et haché) à chaque sauvegarde, avec une copie dans la console.
Dans le monde, on **voit les autres joueurs** de la même carte (leur nom au-dessus de la tête, l'Animone qui les suit) ;
« **Qui joue ?** » (menu) dit où est chacun. Le réseau tourne dans un fil à part (`source/en_ligne.h`) : la présence part deux
fois par seconde sans bloquer l'image. API : `POST /api/jeu/parties|creer|ouvrir|reprendre|sauver|presence|quitter`.
**Entre joueurs** : A devant un autre joueur, « Combattre / Échanger / Rien » ; il reçoit l'invitation et l'accepte ou non.
Le **combat** : celui qui invite calcule chaque tour (avec le coup que l'autre lui envoie par le NAS) et l'autre rejoue le
résultat ; un Animone K.O. est remplacé par le suivant en forme ; « Abandon » à la place de la fuite, le sac reste fermé. C'est un
combat amical : les deux équipes reviennent comme avant (le gagnant compte une victoire). L'**échange** : chacun choisit un
Animone, voit celui de l'autre, puis les deux valident.
**À deux contre un** : devant un dresseur, avec un autre joueur à moins de 4 m, « Avec X / Tout seul ». Ensemble, les deux
Animones se battent côte à côte ; le dresseur vise l'un ou l'autre ; un Animone K.O. est remplacé par le suivant, et sans
Animone on encourage l'autre. Gagné : chacun reçoit les pièces et l'expérience, et le dresseur compte comme battu pour les deux.
Test : `tools/test_pc.sh enligne` (serveur local, un faux joueur `tools/faux_joueur.py`, et une deuxième console qui joue
Zoé : elle accepte le combat, l'échange, puis aide Sam contre un dresseur), captures `70` à `83`.

### La vie au village (zone 1, étape 4)

Comme Animone 2D (`source/vie.h`) :
- **Réserve** : l'équipe pleine, les nouveaux Animones (attrapés, reçus, nés d'un œuf) y vont. Menu → Vie au village →
  Réserve (ou Y dans l'équipe) : prendre dans l'équipe, échanger, déposer.
- **Câlins** : A devant l'Animone qui suit : caresser, brosser, donner une friandise ; de l'amitié une fois par jour, des
  cœurs, il saute de joie. Gauche et droite : un autre Animone de l'équipe.
- **Ranch** (Ranch des Prés) : la fermière ouvre l'écran du ranch (au ranch / dans la réserve, 10 au plus). Ils s'y promènent,
  grandissent avec le temps (même jeu éteint), trouvent des objets et produisent (laine, miel… `production.json`) ; on les
  salue (A) pour un peu d'amitié.
- **Pension** : on confie deux Animones ; en marchant, ils trouvent un œuf ; l'œuf éclot en marchant (bébé de la forme de base,
  niveau 1, parfois brillant).
- **Cuisinière et établi** (`recettes.json`) ; les **plats** soignent ou donnent un bonus quelques minutes (expérience,
  pièces, brillants, vitesse, force, garde), affiché en bas à gauche.
- **Compétences** (`competences.json`) : cuisine, artisanat, élevage, pêche, exploration, minage… niveaux et titres ; certaines
  recettes demandent un niveau.
- **Collections** (`collections.json`) : des points brillants sur les routes, forêts, plages… (différents chaque jour) ;
  « Fouiller » donne une trouvaille selon le milieu, l'heure et la saison ; une collection complète donne sa récompense.
- **Filons** des grottes : avec une pioche, une fois par jour. Les boutiques vendent en plus les objets de `boutiques.json`
  (selon les badges).
Données copiées d'Animone 2D par `tools/copier_histoire.py`. Scénario : étape 61, captures `60` à `68`.

### Une maison pour chaque habitant (idée 8 choisie par steve, 2026-12-23 ; style cosy et chibi)

- Les 113 habitants des 22 villages ont **leur maison** : chaque village est agrandi vers l'est d'un petit quartier (une place pavée, des maisons à leur style, un kiosque, des bancs),
  et chaque maison a son intérieur (`chez-<village>-<nom>`) meublé selon le métier. « Chez … » s'affiche devant la porte.
- **Le jour**, ils sortent et font ce qu'ils aiment : s'asseoir sur un banc, arroser les fleurs, balayer devant chez eux, bavarder à deux, pêcher, faire leurs courses, se promener, lire, s'étirer sur
  la place, passer un moment chez eux. **La nuit**, ils rentrent : on peut entrer leur parler, ils dorment dans leur lit (leurs quêtes et leurs cadeaux restent les mêmes ; un « ! » au-dessus de la porte le rappelle).
- **Sous la pluie**, certains ouvrent un parapluie, les autres courent s'abriter (kiosque, façade, maison).
- **Le marché du dimanche** : trois étals sur la place (primeur, boulange, fleurs, brocante, laine, tisanes ; pas les mêmes partout ni chaque semaine), un peu moins cher qu'en boutique.
- **Les fêtes de quartier** : un jour de la semaine par village (guirlandes de lampions, buffet, danse, un petit cadeau par fête).
- Tout se règle dans l'atelier → **🏡 Vie du village** (`contenu/vie3d.json`) : heures, activités, métiers, pluie, marché et stands, fêtes, phrases, et le tableau « qui habite où ». Les joueurs le reçoivent après « Publier ».
- Code : `source/vie_village.h` ; contenu de départ : `python3 tools/vie3d.py` (à relancer : il n'ajoute que ce qui manque ; `--chez` refait les intérieurs, `--modeles` les modèles). Étape 111 du scénario ; pour regarder un
  village : `ANIMONE3D_ETAPE=111 ANIMONE3D_VILLAGES="bourg-trefle@12@pluie@2026-12-13;…"` avec `ANIMONE3D_TEST=base` (carte, heure, météo, date, x, z, recul).

### Le Village des Joueurs (zone 1, étape 4)

Un seul **domaine** par joueur (steve, 2026-12-23 : la ferme et le terrain du village faisaient doublon). `source/village.h`, par le portail du Village Sakura,
**en ligne seulement** (le village vit sur le NAS) : une rue avec 15 maisons, chacune avec son panneau, sa boîte aux lettres et son **portail**, qui ouvre le domaine.
- **Panneau** d'une maison libre : on la choisit (ou on déménage : tout le domaine suit) ; la sienne : changer de façade, entrer ; celle d'un voisin : visiter.
- **Le domaine** (`contenu/cartes/ferme.json`, 40 x 25 cases, une carte par joueur) : la maison, le potager (10 parcelles au départ, jusqu'à 54), le verger, les ruches, l'enclos des
  animaux de la ferme **et** celui des Animones. Il s'ouvre aussi par le Ranch des Prés : sans NAS, c'est par là.
- **Tout se réaménage** (`source/domaine.h` ; Menu → Décorer, ou le panneau du domaine), vu de haut, avec trois onglets (Y) : **Décorations** ; **Sols** (16 sols, un pinceau de 1 à 3 cases :
  l'herbe devient un chemin, et l'inverse) ; **Déplacer** (la maison, les enclos, les carrés du potager, la mare, les arbres, les ateliers… ; un décor peut aussi être rangé). Les plantes et les animaux
  suivent. Les voisins voient le domaine comme on l'a arrangé. Seuls le portail et la bordure restent en place.
- **Jardin** (`jardin.json`) : A sur une parcelle (celle sous les pieds ou juste devant, une étiquette dit ce que fera A) : labourer, planter, arroser (la pluie le fait, et on arrose en
  marchant dessus), trois étapes, récolter ; selon la saison dehors, toute l'année dans la serre du village. Chez un voisin, on arrose sans rien prendre.
- **Enclos des Animones** : au portillon, l'écran de l'enclos (6 Animones de la réserve au plus, `Mon.ranch = 2`) ; ils s'y promènent, produisent et jardinent.
- **Parties d'avant** : converties à la lecture (`domaineMigrer`) : les parcelles achetées au village et à la ferme s'additionnent, les plantes gardent leur état, les décorations du terrain reviennent dans le sac.
- **Boîte aux lettres** : la sienne (drapeau rouge levé quand une lettre attend) donne lettres et cadeaux ; celle d'un voisin :
  un petit mot, un cadeau du sac, ou les deux.
- **Portes** : chez soi, ou en **visite** chez un voisin (« La maison de … ») ; on ressort devant la porte. L'étage et le
  sous-sol de « Ma maison » s'ouvrent quand l'Architecte les a construits.
API : `POST /api/jeu/quartier|quartier_choisir|quartier_lettre|quartier_releve` (`donnees/quartier.json`, lettres dans la partie
du destinataire ; « domaine » de chaque terrain = son arrangement). Cartes : `python3 tools/domaine3d.py` (à relancer après `convertir_cartes.py`). Scénario : étapes 62
(sans NAS, `VQ.essai`, captures `69a` à `69e`) et 113 (réaménager, captures `113g` à `113l`), au doigt cases 129 à 131 ; avec le NAS : `tools/test_pc.sh enligne`, captures `84` et `85`.

### Décorer sa maison (zone 1, étape 4)

Comme Animone 2D (`source/maison.h`) : chez soi, **Menu → Décorer** (onglets Meubles, Sol, Murs ; Y passe de l'un à l'autre) :
- **Meubles** : les objets « meuble » du sac (en 9 styles : standard, Noël, Asie, rustique, moderne, cottage, forêt, mer, hiver) se posent sur une case
  libre (A, ou toucher la case deux fois) et se rangent dans le sac de la même façon. Ils bloquent leur case (sauf tapis et
  coussins), chaque étage a les siens. L'image vient du nom (`meuble-<sorte>-<style>`), dessinée par `mobilier()` (decors.h).
- **Petits objets** (demande de steve, 2026-12-21) : pot de fleurs, tasse, théière, pile de livres, bougies, corbeille de fruits,
  petit cactus, cadre photo, petit vase (vendus par Capucine). Choisis, puis A sur une table, un comptoir, une commode, un bureau, un
  chevet… : ils s'y posent en rang (« Poser dessus », 3 au plus, 1 sur un chevet ou un tabouret). Sans meuble, ils vont par terre
  (3 par case). **Main vide** (X après le dernier meuble du sac, ou « < » / « > ») : A range ce qui est sur la case, le dernier petit
  objet d'abord, puis le meuble. Dans `meubles3d.json` : `"petit": true`, et `"dessus": {"haut", "centre", "place", "places"}` = le
  plateau d'un meuble (page d'admin → Meubles 3D : « petit objet », « Plateau »). Ce sont des meubles comme les autres (même liste,
  même sauvegarde, 240 par maison) ; les objets propres à la 3D ont `"seul3d": true` dans `objets.json` (gardés par
  `copier_histoire.py`, ajoutés à la boutique de meubles par `convertir_cartes.py`). Capture `71e-petits-objets`.
- **Sol et murs** (`maison.json`, copié par `tools/copier_histoire.py`) : gratuits, sur toute la maison ; les murs ont deux
  couleurs et un motif (uni, rayures, lambris, frise).
- **Vitrines** du sous-sol (objets « vitrine » des cartes) : les trouvailles d'une collection, exposées.
- En **visite**, on voit la maison d'un voisin telle qu'il l'a décorée (le NAS la donne avec le village).
Sauvegarde : `meubles` (`id`, `x`, `y`, `c` = l'étage), `maisonSol`, `maisonMur`, comme Animone 2D. Scénario : étape 63,
captures `71a` à `71e` (et `69e` : la maison de Zoé).

### Pêche, insectes et musée (steve, 2026-12-23 : idée 4)

Une collection à remplir selon **le mois, l'heure et la météo** : 36 poissons et 36 insectes, chacun avec son modèle 3D, sa rareté (une à cinq étoiles) et sa taille.
- **Pêcher** : A au bord de n'importe quelle eau, comme avant ; l'ombre du poisson approche du bouchon. On sort soit un poisson de saison (rivière, lac ou mer), soit un Animone.
- **Attraper des insectes** : ils vivent sur les fleurs, par terre, sur les arbres et au-dessus de l'eau. Le conservateur du musée offre le **filet** la première fois ; A pour
  donner un coup de filet. Courir les fait fuir (un « ! » prévient). Trois meilleurs filets se fabriquent à l'établi.
- **Le musée** est à Bourg-Trèfle, sur la grande rue du nord, entre le laboratoire et l'allée du milieu (un panneau l'indique) : un hall, un aquarium et une serre, où les espèces offertes nagent et volent pour de vrai.
  Célestin donne des pièces à chaque nouvelle espèce, un cadeau à 5, 15, 30, 50 et 72 espèces, et reprend les doubles.
- **Carnet nature** (menu → Collection) : ce qu'on a attrapé, le record, ce qui est au musée, et des indices pour le reste ; Y montre seulement ce qui se trouve en ce moment.

Tout se règle dans l'atelier → **Pêche, insectes et musée** (`contenu/musee3d.json`) : une fiche par espèce avec un aperçu, on peut en ajouter ; puis « Publier ».
Les modèles : `python3 tools/musee3d.py` (« faune-… », « musee… » dans Modèles 3D → Décors). Essai : étape 109 du scénario.

### La ferme (steve, 2026-12-23 : idées 1 à 5)

Dans le **domaine** du joueur (`contenu/cartes/ferme.json`, voir « Le Village des Joueurs »), aussi au bout du chemin du Ranch des Prés, sans NAS :
- **Potager** devant la maison : A pour labourer (deux coups de houe, puis le héros reprend son repos ou sa marche), semer, arroser (trois étapes), récolter ; 10 parcelles au départ, jusqu'à 54 (tableau de la ferme). Chaque
  plante a ses saisons et son modèle (`culture-<plante>`) ; une chenille ralentit une plante (A la chasse, l'épouvantail l'éloigne).
- **Animones aidants** (la cabane) : 6 places. Onde et Givre arrosent, Feuille fait pousser plus vite, Flamme et Lumière réchauffent les serres (on plante hors saison), Brise,
  Ombre et Étincelle chassent les nuisibles, Caillou et Métal labourent, Douceur récolte dans le panier. Ils travaillent aussi pendant l'absence du joueur.
- **Verger** (pommier, cerisier, citronnier, noisetier), **ruches** (plus vite près des fleurs) et **petit élevage** (poules, moutons, vaches, chèvres : foin à la mangeoire, câlins).
- **Récoltes géantes et dorées**, et trois **graines rares** (fruit étoile, fruit de lune, fleur arc-en-ciel) trouvées après un combat ou en ramassant un objet brillant.
- **Concours** toutes les semaines au stand de Léonie : le plus beau légume et le plus beau jardin, notés par trois habitants. Léonie achète aussi les récoltes.

Tout se règle dans l'atelier → **Ferme** (`contenu/ferme3d.json` ; les prix sont ceux d'`objets.json`, sur la même page), puis « Publier ». Les modèles : `python3 tools/ferme3d.py [<noms>]`
(`--neuf` remet aussi les réglages de départ). Étape 99 du scénario (captures 101a à 101q).

### Agrandir et aménager sa maison (idées 11 à 15 choisies par steve, 2026-12-23 ; style cosy et chibi)

`source/maison_plus.h`, réglages `contenu/maison3d.json` (atelier → **Maison des joueurs**), page « Ma maison » du jeu (L / R, ou balayer) :
- **Travaux** : l'architecte Bâtisse, dans le salon, construit contre des pièces et des matériaux : chambre, grand salon (12 cases), véranda (6 bacs de terre), sous-sol, étage,
  cave, 2e étage, grenier. Un chantier à la fois ; il avance même quand le jeu est fermé. Un matériau que le jeu ne connaît pas n'est pas demandé.
  Un meuble posé devant une nouvelle porte revient dans le sac. Les pièces sont des cartes `ma-maison-…`.
- **Jardin libre** : 16 décorations de terrain (clôtures, muret, haie, qui se relient toutes seules ; chemins, fontaine, banc, lampion, arche, balançoire, mare, nichoir…), vendues par **Fantine**
  à la boutique de meubles, posées partout dans son domaine (60 au plus). **ZL** (ou « Tourner ») tourne un meuble d'un quart de tour, dedans comme dehors.
- **Ensembles** : cottage, forêt, mer, hiver (lit, table, chaise, armoire, lampe, tapis). Les six dans la même pièce : un bonus (expérience, capture, pièces, défense).
- **Note de déco** : Pomponette, la décoratrice, compte les points et donne une récompense à chacun des 6 paliers.
- **Visites** : chez un voisin, le **livre d'or** (on choisit un mot, jamais de texte libre) et ses plantes à arroser (jardin, véranda et **ferme**). Son domaine se visite par son portail (ou son panneau) : ses parcelles, ses animaux à caresser, son verger ; on n'y prend rien. Le NAS garde tout dans `donnees/visites.json`
  (`/api/jeu/quartier_livre`, `quartier_mot`, `quartier_arroser`) ; le propriétaire l'apprend en rentrant.
- Les cuisinières, établis et machines à coudre sont **droits**, dos au mur, et redessinés. Modèles : `python3 tools/meubles3d.py`, `python3 tools/meubles_maison.py`.
Scénario : étape 100 (captures 100a à 100r), `enligne` (Sam écrit et arrose chez Zoé), `tactile` (98za, 98zb).

### Façades, décorations du domaine, jardiniers (zone 1, étape 4)

Au panneau de sa maison (dans la rue ou dans le domaine), **Façade suivante / d'avant** (la maison change d'allure, les voisins la voient) ;
**Menu → Décorer** dans son domaine pose des meubles dehors (pas dans les enclos ni sur le potager) ; les Animones Feuille de l'enclos
**jardinent** pendant qu'on n'est pas là (arroser, récolter, replanter) et laissent la récolte dans un panier, au portillon
(ils repassent aussi quand on ouvre le portillon, et l'écran de l'enclos dit combien de jardiniers s'occupent du jardin, comme Animone 2D).
Scénario : étape 64, capture `72a`.

### Mini-jeux et concours (zone 1, étape 4)

Comme Animone 2D (`source/minijeux.h`, `contenu/minijeux.json` copié par `tools/copier_histoire.py`) : dans les **salles de jeux**
de Dunebourg et de Moussebourg, **8 bornes** (Attrape-baies, Tir aux bulles, Mémoire, Course, Danse, Pêche éclair, Cache-cache,
Taquin), à **1 ou 2 joueurs** sur la même console (deux manettes, le clavier coupé en deux, ou au doigt chacun sa moitié d'écran).
Des pièces selon le score, un record par jeu. Devant chaque borne, le **pupitre** de son concours : seul, le score part au NAS
(`/api/jeu/concours_score`, `donnees/concours.json`), le pupitre montre le classement de la semaine de tous les joueurs, et les
trois premiers de la semaine passée y reçoivent leur prix. Scénario : étape 65 (captures `73a` à `73k`) ; avec le NAS :
`tools/test_pc.sh enligne`.

### Salle d'arcade (steve, 2026-12-23)

Les six salles de jeux sont agrandies (13 x 10 : moquette étoilée, néons, bornes à oreilles, machine à pince, distributeur, comptoir des lots) et **chaque borne
ouvre le menu de tous les jeux** : affiches, règle, record, médailles, 1 ou 2 joueurs, classement. **Cinq nouveaux jeux** (`source/arcade.h`) : Casse-nuages
(casse-briques), Labyrinthe gourmand, Patrouille des étoiles (tir spatial et boss), Gelées en cascade (on envoie des gelées grises à l'autre joueur), Pince à
peluches (collection de peluches, capsule surprise). Seul, une médaille donne des tickets de la Place des Jeux.
Réglages : atelier → **Salle d'arcade** (`contenu/arcade3d.json`), puis Publier. Affiches, bornes et salles : `python3 tools/arcade3d.py`.
Scénario : étape 105 (des robots jouent chaque jeu ; `ANIMONE3D_BANC=6` avec `ANIMONE3D_ETAPE=105` : scores par niveau, pour régler les médailles), au doigt captures `105s` à `105u`.

### Album photo et élevage de couleurs (zone 1, étape 4)

Comme Animone 2D (`source/album.h`, `source/couleurs.h`), dans **Menu → Vie au village** :
- **Album photo** : « Prendre une photo » ferme le menu et photographie le monde sans l'interface (640 x 360, dans
  `<données>/photos/`, 24 au plus, avec l'endroit et le jour) ; on les regarde en grand, on les jette.
- **Couleurs** (`contenu/couleurs.json`, copié de `vivant.json → couleurs`) : 1 Animone sauvage sur 80 a une couleur
  inhabituelle ; à la pension, l'œuf hérite de la couleur de ses parents, les mélange, ou mute en une couleur neuve qu'on
  baptise à l'éclosion (4 noms selon la teinte). Les lignées baptisées partent au NAS (`/api/jeu/couleur_*`,
  `donnees/couleurs.json`) : **Couleurs des joueurs** les montre ; les autres joueurs voient la couleur de l'Animone qui nous suit.

### Missions du jour et médailles (zone 1, étape 5)

Comme Animone 2D (`source/missions.h`, `source/succes.h`), dans `source/succes.h` :
- **Tableau des missions** à Bourg-Trèfle (objet `missions` des cartes) : 3 missions du jour et 3 de la semaine, tirées de
  `contenu/missions.json` (attraper, vaincre, récolter, pêcher, cuisiner, fabriquer, marcher, câlins, mini-jeux, ou un compteur) ;
  un « ! » doré flotte au-dessus quand une récompense attend.
- **Médailles** (`contenu/succes.json`, **Menu → Vie au village → Médailles**) : vérifiées chaque seconde, avec objets, pièces
  et titres ; A sur une médaille obtenue prend son titre.
- Les compteurs (`compter("miner")`…, mêmes noms qu'Animone 2D) et les statistiques sont gardés dans la sauvegarde
  (`stats`, `compteurs`, `missions`, `titre`, comme Animone 2D).

### Fêtes, calendrier, raid et Tour des défis (zone 1, étape 5)

Comme Animone 2D :
- **Fêtes de saison** (`contenu/fetes.json`, `source/fetes.h`) : entre deux dates, des Animones de la fête dans les herbes,
  plus d'XP et de pièces, un cadeau une fois par an, un bandeau coloré sous le nom de la carte.
- **Calendrier des événements** (`contenu/calendrier.json`) : jours à XP, pièces ou brillants multipliés, remise dans les
  boutiques, raid en plus ; un petit mot le jour même.
- **Le grand Bourg-Trèfle** (`tools/bourg3d.py`) : 50 x 38 cases. Au nord, la grande rue (gare, laboratoire, musée, maison de Mamie Rose, Club des Cartes) et, à l'est,
  le jardin des peintres avec le tableau géant ; au milieu, l'étang et sa promenade, puis le quartier des habitants ; au sud, la place ronde du raid, et à l'ouest la place de
  l'arche des Jeux. Le village en fête (Ligue gagnée) a le même plan. Une carte déjà changée sur le NAS prend le nouveau plan et garde ce qui y avait été ajouté
  (`serveur/atelier3d/plans.py`). Étape 115 du scénario.
- **Qualité des graphismes** (steve, 2026-12-24 ; Options → Qualité des graphismes) : tout est au maximum au départ. Les personnages et les Animones gardent tous leurs
  détails à toute distance (avant : simplifiés à 7 m, puis à 12 m, et dès 4 m dans un village chargé). « Tous les graphismes » règle tout d'un coup (Au maximum, Équilibrés,
  Fluides) ; chaque ligne se change aussi seule. Sur Android, les ombres des personnages restent coupées et la nature « automatique » au départ. Étape 116 du scénario.
- **Raid du week-end** (`contenu/raid.json`, `source/raid.h`) : un Animone géant au portail de Bourg-Trèfle, PV partagés par
  tous les joueurs sur le NAS (`/api/jeu/raid*`, `donnees/raid.json`) ; récompense pour tous quand il est vaincu.
- **Tour des défis** (`source/tour.h`) : étages fabriqués par le jeu à chaque montée (grotte, forêt, cristaux), un coffre par
  étage, un gardien tous les 5 étages (palier pour reprendre), record et classement des joueurs (`/api/jeu/tour_classement`).

### Carnet de saison, titres, Nouvelle partie+ et tutoriels (zone 1, étape 5)

Comme Animone 2D, dans **Menu → Vie au village** :
- **Carnet de saison** (`contenu/progression.json`, `source/progression.h`) : chaque mois, missions, médailles, quêtes et
  combats donnent des points ; les paliers donnent objets, pièces ou titres.
- **Titres** : gagnés par les médailles, la Ligue, le carnet ; celui qu'on porte s'affiche au-dessus de son nom chez les autres joueurs.
- **Nouvelle partie+** : après la Ligue, on recommence l'histoire avec un nouveau compagnon, en gardant ses Animones (réserve),
  son sac, ses médailles et son Animodex ; sauvages et dresseurs ont plus de niveaux.
- **Tutoriels** (`contenu/tutoriels.json`, `source/tutos.h`) : des quêtes qui commencent et finissent seules, notées dans le carnet,
  avec un bandeau pour l'étape en cours ; Options → Tutoriels pour les couper.

### Le monde vivant : caractères, carnet de vie, rubans, expéditions (zone 1, étape 5)

Comme Animone 2D (`contenu/vivant.json`, `source/vivant_donnees.h` et `source/vivant.h`) :
- Chaque Animone qui nous rejoint reçoit un **caractère** (un peu plus d'une statistique, un peu moins d'une autre, et ce qu'il aime :
  friandises, câlins, victoires, ranch, trouvailles en marchant, fuite) et commence son **carnet de vie** (arrivé le…, à…,
  victoires, inséparables depuis…, rubans) : Équipe → fiche → haut / bas (ou le bouton « Carnet de vie »).
- **Rubans** : un exploit (Ligue, Baron…) en donne un à toute l'équipe ; 10, 100 victoires…
- **Évolutions à embranchements** (la nuit, la pluie, un objet, son caractère, l'amitié, une compétence), qui passent avant l'évolution habituelle.
- En combat : **Éveil du lien** (une fois par combat à 5 cœurs : une attaque de lien et plus de force quelques tours),
  **Approcher** un Animone sauvage pour l'**apprivoiser** (sa friandise préférée aide ; certains ne veulent que ça),
  **styles des dresseurs** (fonceur, rusé, prudent qui se soigne, champion).
- **Variantes de cartes** après un exploit (Bourg-Trèfle en fête une fois la Ligue gagnée).
- **Aventures** (Menu → Vie au village), en ligne avec tous les joueurs du NAS :
  - **Nouvelles du monde** : un **événement de zone** (nuée, orage d'étincelles…), les **Animones de passage** de la semaine,
    l'**écosystème** (les Animones beaucoup attrapés se font rares ; en relâcher ici les aide) ; flèches sur la carte du monde ;
  - le **Légendaire errant** : un seul pour tous, il change de zone ; le premier qui l'attrape entre au **Panthéon** ;
  - les **Expéditions** : des Animones de la réserve partent quelques heures dans une zone déjà visitée et rapportent objets,
    pièces, parfois un œuf, et une carte postale ;
  - le **Grand Chantier**, la **place du marché**, les **codes trésor** (page `/tresor/<code>` du NAS pour les QR codes),
    **relâcher un Animone** ;
  - et sur les cartes, les **fantômes** des autres joueurs à défier ; le **courrier** (lettres et cadeaux) arrive tout seul.

### Le Duel d'Animones, le jeu de cartes (zone 1, étape 5)

Les écrans d'Animone 2D, recopiés tels quels (`source/duel.h`, `route.h`, `duel_ligue.h`) et dessinés par-dessus le monde 3D
(`source/ecran2d.h`, une toile de 1280 x 720) ; leurs images dans `contenu/duel/` et leurs données dans `contenu/duel.json`,
`contenu/duel-ligue.json` (copiés par `tools/copier_histoire.py`) :
- **Menu → Cartes** : collection (classeur, filtres), decks (10 decks nommés), duels d'entraînement, défi du jour, éditions ;
- les **boosters** à la boutique (« Boosters de cartes »), une **carte offerte** à la première capture de chaque Animone,
  une carte parfois rapportée d'**expédition** ;
- les **joueurs de cartes** et les **champions** des villes sur les cartes, la **ligue des cartes** (badges) et le **Grand Maître** ;
- Aventures : la **Route des Cartes** (une course de duels, record), le **Tournoi scellé** du samedi, le **Studio photo**
  (ses propres cartes) ;
- en ligne : devant un autre joueur, **Duel de cartes** et **Échanger des cartes** (aussi depuis l'écran « Amis » du Duel).

#### Le Duel d'Animones enrichi (idées 7 à 15 choisies par steve, 2026-12-23)

- **Cartes en 3D** : l'Animone sort de sa carte quand on la pose, puis fait sa vraie attaque animée. Options : tout, seulement les belles cartes, ou non.
- **Cartes brillantes et variantes rares** : les 9 variantes des Animones existent en cartes, chacune avec son cadre (1 carte sur 40, 1 sur 12 en Premium).
- **Boosters** : on peut les garder et les ouvrir plus tard ; animation d'ouverture, belles cartes montrées en 3D. Aussi gagnés en duel, aux défis, à l'album, au classé.
- **Decks** : filtre par rareté, **decks conseillés** d'après ses cartes, et 11 **decks de départ** (un par type, le premier est offert).
- **Duel classé** (points, rangs, saison d'un mois) et **Coupe du week-end** : en direct contre un joueur, sinon contre le deck d'un absent ou un membre du club.
- **Club des Cartes** à Bourg-Trèfle : cinq membres, et un champion qui change chaque semaine (trois membres à battre avant).
- **Bourse d'échange** : on pose une carte et on dit laquelle on veut ; l'échange se fait même si l'autre ne joue pas (courrier).
- **Album** : les cartes manquantes en silhouette, la carte en 3D, une récompense à chaque palier.
- **Défis du jour** et l'édition « Cocon » : 60 cartes de plus, avec de nouveaux objets, terrains, météos et pièges.
- **Tout se règle** : atelier → **Duel d'Animones** (créer et changer les cartes) et atelier → **Cartes 3D, club et classé** (tout le reste, `contenu/duel3d.json`). Rien n'arrive aux
  joueurs avant « Publier ». Essais : étape 102 du scénario (captures 100a à 100w), `tools/test_pc.sh enligne`, `python3 tools/test_duel_club.py`.

### Jouer ensemble (comme Animone 2D)

- **Rejoindre un ami** : dans « Qui joue ? », A sur un joueur en ligne nous emmène à côté de lui (sur une carte déjà visitée).
- **Arrivées** : un petit message quand un joueur se connecte ou s'en va.
- **Jouer à deux** (Menu → Jouer à deux) : une 2e manette (un Joy-Con suffit) mène un 2e héros avec son Animone, qui combat à nos
  côtés (chacun choisit son attaque).
- **Renfort** : pendant un combat difficile, une fois par jour, on appelle l'Animone d'un ami, qui aide quelques tours ; l'ami
  reçoit un petit cadeau par courrier. Tout se règle sur le NAS (`donnees/multijoueur/reglages.json`).

### Le rendu sur la télé (Switch dans son dock)

Lancé sur la télé, le jeu dessine en **1920 x 1080** (et non plus en 1280 x 720 agrandi par la télé) ; en posant ou en retirant
la console du dock, il passe de lui-même en 1080p ou en 720p. Les bords des formes sont **lissés** (anticrénelage MSAA 4x) et les
textures des modèles sont adoucies. Options → « Lissage des bords » : 4x, 2x ou Non (au prochain lancement) si la console ralentit
(le bouton « − » montre les images par seconde). Le talkie-walkie d'Animone 2D a été retiré (demande de steve).

### Tester et fabriquer sur le PC (sans GitHub)

Les tests, le .nro, l'APK et le zip du NAS se font sur le PC (demande de steve, 2026-12-17), dans Ubuntu sous WSL :

```
tools\fabriquer.bat installer   (une fois : WSL + Ubuntu 24.04, gcc/SDL2/Xvfb, devkitPro, SDK + NDK Android, SDL2 2.30.9)
tools\fabriquer.bat tests       (scénarios base, nas, enligne, mise à jour du NAS, atelier ; captures PNG)
tools\fabriquer.bat nro | apk | nas
tools\fabriquer.bat tout        (les tests, puis le .nro, l'APK et le zip du NAS)
tools\fabriquer.bat publier     (pareil, puis crée la Release sur GitHub ; après avoir commité et envoyé main)
tools\fabriquer.bat publier sans-tests     (pareil, sans jouer les tests : quelques minutes)
```

Le résultat est dans `dist\v0.1.<n>\` (numéro suivant de `dist\numero.txt`, au départ la dernière Release + 1, ou
`ANIMONE3D_BUILD=<n>`). Le dépôt (même non commité) est recopié dans `/root/animone-3d` avec des fins de ligne Linux
(`tools/fabriquer.sh`), les outils sont installés par `tools/installer_outils.sh` (comme les images de build.yml / tests.yml).

### L'atelier 3D (sur le NAS)

`http://<nas>:8886/atelier` (même mot de passe que la page d'admin) : les fiches des Animones (stats, types, talent, évolution,
attaques), les attaques, objets, quêtes, badges, boutiques, missions, médailles, fêtes, calendrier, village, mini-jeux, Duel…
(un formulaire par fichier), un **éditeur de cartes** (sol, hauteurs, décors, bâtiments, habitants, passages, départ, rencontres),
et les pages en direct : parties (voir, changer, code, lettre avec cadeaux), Maître du jeu (météo,
événement), codes trésor, tournoi scellé, jouer ensemble, santé du jeu. Chaque enregistrement garde l'ancienne version.

Les réglages sans page à eux (jouer ensemble, tournoi, une partie, les réglages d'une carte, « Tout le fichier ») sont des
**formulaires lisibles** (demande de steve, 2026-12-20) : de vrais noms et une aide par champ, des curseurs, des listes de choix,
des cases Oui / Non, une ligne par élément pour « animone:niveau » ou « objet:nombre », des dates « du … au … », des étiquettes
pour les listes d'Animones ou de cartes. Le texte JSON reste possible, plié sous « Avancé ».

Repris de l'atelier d'Animone 2D (demande de steve, 2026-12-17) : la **recherche rapide** (Ctrl+K : un onglet, un Animone, une
attaque, un objet, une quête, une carte ; `#onglet/<id>` ouvre la fiche), les onglets **récents**, **« Où faire quoi »**, le
tableau de bord **« À faire »** (soucis graves, plantages, nouvelle Release), **✔ Vérifier le contenu** (passages et arrivées,
Animones, attaques, objets, quêtes, carte du monde, départ, ranch, recettes, jardin, boutiques ; corrections sûres en un clic),
la **Carte du monde** à la souris (zones, régions, maisons, arènes, voyage, récompenses ; molette = zoom), le **📅 Calendrier**
(fêtes, concours, jours du raid, événements), le **Schéma des quêtes** (qui donne chaque quête, qui pose ses drapeaux, liens
« après » à tirer), l'**Équilibre** (simulateur de combats aux règles du jeu et bilan : types, attaques, Animones, chances contre
chaque dresseur), le **Thème** des menus (`theme.json`), les **Sons** (musiques .ogg par moment, bruitages, cris : convertis en
.wav par le navigateur), l'**Historique des fichiers** (et le journal du serveur) et la page **Tests**. Pages :
`serveur/atelier3d/outils.js`, `monde.js`, `calendrier.js`, `schema.js`, `equilibre.js`, `sons.js` ; serveur :
`/api/admin/atelier/tout|verifier|afaire|historiques|sons` (`contenu_verifier`, `atelier_tout`… de serveur3d.py).
Les **pages du contenu** ont le même contenu que dans l'atelier d'Animone 2D (demande de steve, 2026-12-17) : Animones, attaques,
types et table des forces, objets, boutiques, quêtes par étapes, badges, tutoriels, guide, départ et difficulté, village, ranch,
jardin, compétences et recettes, minage, collections, maison, couleurs, mini-jeux, duel (avec la fabrique d'éditions), fêtes,
missions, médailles, raid, saison, monde vivant. Écrites dans `fiches.js`, `fiches_aventure.js`, `fiches_village.js`,
`fiches_duel.js`, `fiches_vivant.js` ; enregistrées par `serveur/atelier3d/fiches.py` (`/api/admin/atelier/fiches/<quoi>`), qui garde
les champs que la page ne montre pas. « Versions » et « Tout le fichier » restent en haut de chaque page.

**Importer une partie d'Animone 2D** (Atelier → Parties ; demande de steve, 2026-12-17) : depuis le NAS d'Animone 2D (son adresse, la
partie, son code) ou depuis un fichier (`switch/animone/sauvegarde.json` de la carte SD, ou `donnees/parties/<id>.json` de son NAS).
L'atelier montre ce qui est repris, puis crée la partie en ligne dans Animone 3D, ou donne le fichier à poser dans
`switch/animone3d/sauvegarde.json` pour jouer en solo. La partie 2D n'est pas changée. En ligne de commande :
`python3 serveur/atelier3d/convertir2d.py <sauvegarde 2D> <sauvegarde 3D>`. Pas repris : les vitesses de texte et les touches, les
formes régionales, les missions en cours ; une carte pas encore en 3D : réveil au dernier lit.
Essai : `python3 tools/test_atelier.py` (doit finir par « 0 erreur(s) »). Pas repris : l'atelier d'images, les tuiles,
le générateur d'Animones 2D (la 3D a ses éditeurs de modèles sur la page d'admin), les comptes et la publication (l'atelier 3D
écrit directement sur le NAS), le talkie-walkie (retiré).

L'éditeur de cartes montre la carte **en 3D comme dans le jeu** (`serveur/atelier3d/carte3d.js` : même terrain que `carteCharger`,
décors et bâtiments de `decors3d.json`, meubles de `meubles3d.json`, murs des intérieurs) et l'on y peint directement ; le bouton
« Dessus » garde la vue case par case. Vue 3D : clic droit glissé = tourner, Maj + glisser (ou clic du milieu) = déplacer, molette =
zoomer, outil « Vue » pour le doigt. Hauteurs : « Monter » / « Descendre » (un cran par case et par coup de pinceau) ou un chiffre ;
1 = le sol, chaque cran en plus = 30 cm jusqu'à 9 (2,40 m), 0 = un creux. Un cran se monte à pied, deux d'un coup font une falaise
(`hauteurNiv` de carte.h ; le jeu s'arrêtait avant à 2). Les aperçus 3D partagent `serveur/formes3d.js` (formesTriangles).

Dans la fiche d'un objet choisi sur la carte : **Tourner** (↺ ↻ par 45°, 90° pour un bâtiment ; touche R, Maj+R dans l'autre sens)
écrit `"angle"` (degrés) sur le décor, la maison ou l'habitant (`DECOR_ANGLE` de decors.h, lu par `carteCharger`). Pour un habitant :
**Type** (parle, soigne, marchand, donne un objet `cadeau` / `cadeauNombre` une seule fois, joueur de cartes, champion de cartes,
dresseur, Boutique des Exploits, ranch, pension, panneau), **Ce qu'il fait** (`"action"` : immobile, `hasard` dans un `rayon` de cases,
`trajet` = suite de cases `[[x,y],…]` posées en cliquant sur la carte, en boucle ou en aller-retour avec `boucle`, `regarde` autour de
lui ; `habitantAgir` de histoire.h, il s'arrête quand on est près de lui ou qu'il parle) et **Sa tenue** (une pièce et une couleur par
partie, au hasard ou de départ ; écrite dans `pnj3d.json` avec la carte). Un habitant de rôle « cartes… » posé sur la carte est un
joueur de cartes (`cartesEstJoueur`). Étape 69 du scénario.
Les décors dessinés par le code (pas dans `decors3d.json`) et les objets posés (coffres, obstacles, sources…) se tournent aussi.

**Collisions** : le joueur bute contre les formes du modèle (le poteau d'un lampadaire, le tronc d'un arbre, les planches d'une
barrière), tournées avec lui, et non plus contre toute la case. « Traversable » (Modèles 3D → Décors, ou par objet dans l'éditeur
de cartes) laisse passer au travers ; fleurs, herbes, champignons et nénuphars le sont déjà.

### Publier, aperçu, tableau de bord, assistant (demandes de steve, 2026-12-21)

- **Brouillon puis « Publier »** : ce qu'on change dans l'atelier ou l'admin (une carte, un Animone, un meuble…) reste un
  brouillon ; les joueurs ne le reçoivent qu'après **Publier** (bouton vert de l'atelier et page « Publier » de l'admin :
  la liste des changements, leur différence, publier une sélection, annuler, l'historique des publications). Le NAS garde ce
  que voient les joueurs dans `donnees/contenu-publie/` ; une Release publie d'elle-même les fichiers qu'elle apporte.
  `ANIMONE3D_BROUILLON=0` revient à l'ancien fonctionnement (tout part tout de suite).
- **Console d'aperçu** (admin → Consoles → Aperçu) : cette console reçoit le brouillon, pour l'essayer avant les autres.
- **Versions** : chaque fichier a son historique avec la différence, « Revenir à hier ».
- **Un seul site** : les pages de l'admin s'ouvrent dans le menu de l'atelier (groupe « Le NAS »), Ctrl+K cherche partout ;
  pages plus rapides (gzip, ETag / 304, éditeurs 3D chargés à la demande).
- **Tableau de bord en direct** (admin → État) : joueurs en ligne et où ils sont, plantages, images par seconde, changements en attente.
- **Calendrier du Maître du jeu** (atelier → Maître du jeu, Calendrier) : programmer une météo, un événement ou le Légendaire
  à une date et une heure ; le NAS les lance tout seul (`mj_programme_boucle`).
- **Assistant de contenu** (atelier → Assistant) : une phrase (« une quête où il faut rapporter 3 baies à Mamie Rose ») →
  une fiche JSON vérifiée (quête, objet, attaque, dresseur, habitant), avec une clé Claude (`donnees/assistant.json`) ou en
  copiant le texte proposé dans n'importe quelle IA.
- Essai : `python3 tools/test_admin_plus.py` (finit par « 0 erreur(s) »).

### Les Animones vivent sur les cartes (demandes de steve, 2026-12-22)

- **Sauvages visibles** (`source/sauvages.h`) : sur les cartes à rencontres, quelques Animones sauvages se promènent pour de vrai (mêmes chances,
  heures et météo que les hautes herbes, qui gardent leurs surprises). **Marcher sur l'un d'eux lance le combat**, avec celui qu'on voyait : niveau,
  brillant, couleur, variante. Quand on approche, il nous voit (« ! ») : un timide s'enfuit (en courant on le rattrape), un curieux nous attend ;
  de dos on s'approche plus près. Avec un Répulsif, tous s'enfuient. Rencontres coupées dans les options : seulement avec A.
- **Chacun chez soi**, d'après son squelette : poissons et tentacules (et tout ce qui se pêche) dans l'eau, touchés du bord ou en surfant ; oiseaux dans
  les arbres (ils descendent picorer ; au pied de l'arbre, ils s'envolent ou foncent sur nous) ; fantômes la nuit et dans le noir des grottes.
  `"habitat"` de la fiche (`sol`, `eau`, `arbre`, `nuit`) en décide autrement (les pingouins restent par terre).
- **Au village**, A devant un Animone en liberté : le défier, le caresser, le laisser.
- **Celui qui suit** se déplace selon son squelette (`source/allures.h`) : l'oiseau vole, le slime fait des bonds, le serpent ondule, le fantôme plane.
  Il court derrière notre monture ; sur l'eau viennent ceux qui nagent ou volent. À l'arrêt, il se tourne vers nous.
- **Variantes rares** (`contenu/variantes_rares.json`, `source/variantes.h`) : 1 sauvage sur 60 est Fleurie, Royale, Nocturne, Givrée, Ardente, Feuillue,
  Arlequin, Aventurière ou Bonbon : d'autres couleurs et un accessoire sur la tête, pour les 461 Animones. Gardée quand il évolue, vue par les autres
  joueurs, écrite sur sa fiche. Chance, couleurs et accessoires se règlent dans l'atelier (Tous les fichiers JSON).

### La nature qui vit (demande de steve, 2026-12-22)

- **Vent** : l'herbe, les fleurs et les feuillages se balancent ; ils s'écartent quand le héros, un Animone ou un habitant passe.
- **Eau** : vaguelettes, écume au bord, éclats du soleil, vrai reflet des décors et des personnages, éclaboussures ; des flaques sur les
  chemins quand il pleut.
- **Traces de pas** dans la neige, le sable et la boue (chaussures ou pattes), qui s'effacent toutes seules ; un peu de poussière en courant.
- **Vie** : des oiseaux posés qui s'envolent quand on approche, des vols dans le ciel, des papillons, des poissons.
- **Horizon** : nuages et leur ombre, collines au loin, brouillard doux, brume du matin.
- **Options du joueur** : « Herbe et feuillages » (oui / non), « Détails de la nature » (automatique, tous, moyens, légers ; tous au départ, sauf sur Android ; en automatique, le
  jeu allège tout seul s'il passe sous 40 images par seconde) et « Brouillard au loin » (normal, léger, proche, aucun).
- **Tout se règle** (`contenu/nature3d.json`) : atelier → Nature. Chaque carte peut avoir son vent et son brouillard (Cartes → Réglages
  de la carte). Les images sont dans Modèles 3D → Textures, les oiseaux, papillons et poissons (`vie-…`) dans Modèles 3D → Décors, où
  chaque décor a aussi sa case « Souple au vent ».

### Les sols extérieurs en textures (demande de steve, 2026-12-23)

- **31 sols dessinés** (herbe, herbe fleurie, chemin, sable, neige, pavés, terre rouge, marais, lave, néon, pont…) et les côtés
  des talus : des images de 256 x 256 qui se répètent sans couture, une image couvrant plusieurs cases pour ne plus voir le quadrillage.
- **Bords ronds** : le sol le plus haut (`niveau`) déborde en petits festons sur son voisin, avec une ombre douce ; l'herbe, la mousse et la
  neige retombent aussi sur les talus. Le sol des combats prend l'image du lieu.
- **Tout se règle** : atelier → Sols extérieurs (`contenu/sols3d.json`), avec une carte en 3D pour voir le résultat : l'image (ou la tienne avec
  « Mettre mon image », ses bords sont raccordés tout seuls), sa taille en mètres, une couleur, son niveau, la largeur et l'ombre des bords.
  Les images se changent aussi dans Modèles 3D → Textures (`terrain-…`).
- Les images de départ : `python3 tools/textures_sols.py`. Le jeu : `source/sols.h` ; l'atelier : `serveur/atelier3d/sols.js` (mêmes calculs).
  Étape 106 du scénario (captures `106a` à `106e`).

### Les quêtes 3D et le Val d'Aquarelle (idée 3 choisie par steve, 2026-12-23 ; style cosy et chibi)

- **Des quêtes à étapes** (`source/quetes3d.h`, `contenu/quetes3d.json`) : parler, aller quelque part, chercher des choses par terre, prendre une photo,
  danser, attraper, battre quelqu'un, attendre la nuit, choisir la bonne réponse, venir avec un Animone d'une certaine couleur… 24 quêtes nouvelles dans les
  quatre régions, et 38 quêtes d'Animone 2D enrichies par-dessus (`quetes.json` reste sa copie).
- **La quête suivie** : un petit cadre en haut à gauche, une flèche et la distance ; le carnet de quêtes (menu) a trois onglets (En cours, À découvrir, Réussies), A pour suivre.
  Un « ! » au-dessus de ceux qui ont une quête, un « ? » quand on peut la rendre.
- **Le Val d'Aquarelle**, une 4e région de 12 cartes : après le premier badge, on y entre par le chevalet géant de Bourg-Trèfle. Le monde y est pâle ; chaque
  pigment retrouvé rend sa couleur au paysage. Bourg-Pastel et sa championne Iris (Badge Palette), Gribouille et la Tour du Croquis, la fin du chapitre.
  Les niveaux y suivent ceux de l'équipe.
- **Les Animones du Val** sont ceux du jeu, dans d'autres couleurs : pastel, menthe, lavis bleu, couchant, encre, croquis et, très rare, arc-en-ciel.
- **Tout se règle** : atelier → Monde et aventure → 🗺 Quêtes 3D (quêtes, étapes, personnages et portes ajoutés, fins de chapitre, variantes et leurs cartes,
  réglages), puis « Publier ». « Vérifier le contenu » trouve une personne absente, un objet ou une carte inconnus.
- Contenu de départ : `cd tools && python3 aquarelle3d.py` (cartes, décors, meubles, quêtes du Val ; `--carte` et `--tout` refont tout, donc effacent les
  changements du dépôt) et `tools/quetes3d.py` (les autres quêtes). Étape 107 du scénario : un robot joue chaque quête jusqu'au bout
  (`ANIMONE3D_ETAPE=107 ANIMONE3D_JUSQUA=107`, `ANIMONE3D_QUETE=<id>` pour une seule, `ANIMONE3D_QUETES_VUES=1` pour les captures).

### Récolte, craft, cuisine et commandes (demande de steve, 2026-12-23)

- **Récolte** (`source/recolte.h`) : des arbres à couper, des rochers à casser, des fleurs à cueillir sur les cartes, toujours aux mêmes endroits ;
  ils repoussent en quelques heures. On se met devant et on appuie sur A : le héros sort sa hache ou sa pioche.
- **Établi** (dans les villages, à côté du tableau des commandes) : planches, briques, lingots, soins, meubles… Certains meubles demandent un **plan**.
- **Outils** (`source/outils.h`) : hache, pioche, arrosoir et canne à pêche s'améliorent à l'établi, quatre niveaux chacun : moins de coups,
  plus d'objets, plus de cases arrosées, le poisson mord plus vite et la zone verte est plus large.
- **Cuisine** : la première ligne de la cuisinière, « Essayer un mélange », met de 1 à 4 ingrédients dans la marmite. Le bon mélange fait un
  nouveau plat, noté dans le **carnet de recettes** (menu → Collection → Recettes, « 12 / 70 ») ; raté, c'est une potée surprise.
- **Commandes** (`source/commandes.h`) : chaque jour, trois habitants demandent quelque chose au tableau des villages ; ils paient en pièces et
  parfois avec un plan de meuble ou une recette.

Tout se règle dans l'atelier → Vie au village → **Craft et cuisine** (`contenu/craft3d.json`) et **Compétences et recettes** (case « À trouver » :
la recette reste cachée tant que le joueur n'a pas le plan), puis « Publier ». Dans l'éditeur de cartes, l'habitant « À récolter » pose un arbre, un
rocher ou des fleurs à la main. `python3 tools/craft3d.py` ajoute au contenu les objets, recettes et modèles de départ, sans toucher à ce qui y est déjà.

### Photos du village, village qui grandit, Animone en liberté (demandes de steve, 2026-12-21)

- **Photos du village** (`source/album.h`) : dans l'album, une photo en grand → « A : partager au village » (320 x 180, au NAS) ;
  le **panneau des photos** du Village des Joueurs et l'onglet « Photos du village » de l'album (L / R) les montrent toutes,
  avec des « j'aime ». NAS : `/api/jeu/photo_*`, `donnees/photos-village/` (les 60 dernières, 5 par heure et par joueur) ;
  atelier → Photos du village pour en retirer une. Étape 44 du scénario `enligne`, étape 79 hors ligne.
- **Le village qui grandit** (`contenu/chantiers3d.json`, vivant.h) : le Grand Chantier en cours se voit sur sa carte, un
  échafaudage qui monte avec l'avancement (on y apporte ses objets avec A) ; fini, la carte change pour tout le monde : le pont
  sur l'étang de Bourg-Trèfle, le jardin partagé et la fête au Village des Joueurs. Étape 79 du scénario.
- **L'Animone en liberté** (`source/compagnon.h`) : quand on s'arrête 2,5 s, l'Animone qui suit part tout seul : il cueille
  l'arbuste à baies le plus proche (une fois par jour, comme le joueur), il flaire la **cachette du jour** (un point brillant
  caché par carte, que lui seul trouve) ou se promène ; il revient dès qu'on repart. Étape 80 du scénario.

### Éditeur des modèles 3D (page d'admin du NAS)

Onglet **Modèles 3D** de `http://<nas>:8886/admin` : choisir un Animone, changer ses formes (forme, place, taille, rotation, couleur,
os, miroir, détail), en ajouter, dupliquer, supprimer, annuler (Ctrl+Z), avec l'aperçu 3D en direct (tourner, zoomer, vues de
face, de côté, de dessus, couleurs des os). **Enregistrer** refait le modèle 3D et son image 2D sur le NAS ; les consoles les
prennent au prochain lancement, et une nouvelle Release ne les écrase pas.

### Éditeur des meubles 3D (page d'admin du NAS)

**Modèles 3D → Meubles** de `http://<nas>:8886/admin` : les meubles des maisons (et des intérieurs des cartes) sont des formes simples
dans `contenu/meubles3d.json` (boîtes, sphères, cylindres, cônes ; place, taille, rotation, couleur, « brille », miroir), lues par
`meubleJSON()` de `source/decors.h` (une sorte absente du fichier garde le dessin écrit dans `mobilier()`). L'onglet change les formes
avec un aperçu 3D (vues de face, de côté, de dessus, teinte de chaque style), le nom et le prix de ses objets (`meuble-<sorte>[-<style>]`
d'`objets.json`) et sa vente à la boutique de Capucine ; **Nouveau meuble** en crée un (copié d'un autre, avec son objet) ;
**Supprimer** retire ses formes, ses objets et sa place à la boutique ; **Remettre comme dans la Release**. Chaque enregistrement
garde l'ancienne version (historique de l'atelier) ; les consoles prennent les meubles au prochain lancement.
`ANIMONE3D_MEUBLES_EXPORT=<fichier> ./build-pc/animone3d` réécrit le fichier depuis le dessin de `decors.h` ; l'étape 63 du scénario
vérifie que chaque meuble du jeu a ses formes, et qu'elles dessinent les mêmes triangles que `decors.h`.

**Variantes** (demande de steve, 2026-12-15) : la liste « Variante » au-dessus de l'aperçu montre chaque style (noel, asie, rustique,
moderne). Un style sans modèle propre reprend le modèle de base, teinté ; « Lui donner son propre modèle » en fait une copie à part
(couleurs teintées comprises) qu'on change librement : formes, textures, peinture (`peintures/meuble-<sorte>-<style>.png`) ou .glb importé
(`meubles3d/<sorte>-<style>.glb`). Rangé dans `"variantes": [{"id": "<style>", "formes": …, "glb": …}]` de la fiche ; le jeu le dessine
sans teinte (`varianteDe`, `MEUBLE_VARIANTE` de decors.h, `meubleAVariante` / `meubleMesh(sorte, style)` de maison.h). Étape 74 du scénario.

### Éditeur des décors 3D des cartes (page d'admin du NAS)

**Modèles 3D → Décors des cartes** : les 126 décors des cartes (arbres, sapins, palmiers, rochers, haies, barrières, fleurs, herbes, champignons, tente,
lanternes, statues, puits, cristaux… et les 38 bâtiments : maison, maison à colombages, pagode, moulin, phare, château, arène…) sont des formes simples dans `contenu/decors3d.json`, comme les meubles, posées au centre de leur case
(`decorJSON` de `source/decors.h`, appelé par `decorPiece` de carte.h et par le décor des combats). « Tourné au hasard » et
« taille au hasard ± » font varier chaque case. Changer, créer (copié d'un autre ; on le pose ensuite dans une carte avec
l'atelier → Cartes → Décor), supprimer (la carte reprend le dessin écrit dans le jeu), remettre comme dans la Release.
« Suit ses voisins » tourne la barrière comme la ligne qu'elle forme. Variantes : `<nom>@lucioles` sert dans les bois à lucioles (les champignons
qui brillent), `<nom>@foret` sur un sol de forêt (herbes plus sombres). Les bâtiments (`maison()` de carte.h, `batiment()` de decors.h) aussi :
leur place de 3 x 3 cases ne change pas. Forme « prisme » (toits, tente : `cPrisme` de rendu.h).
Un décor a aussi ses **variantes** (liste « Variante » → « Nouvelle variante… ») : d'autres modèles, chacun avec ses formes, ses textures, sa
peinture ou son .glb (`decors3d/<nom>-<variante>.glb`) ; chaque case de la carte prend au hasard le modèle de base ou une variante
(`decorJSONDessiner`), collisions comprises.
`ANIMONE3D_DECORS_EXPORT=<fichier> ./build-pc/animone3d` réécrit les formes depuis le dessin en C (les « titre » sont à remettre) ;
l'étape 63 du scénario vérifie qu'elles font les mêmes triangles (sauf les décors marqués `"seulJSON": true`, faits seulement dans ce fichier).

### Décors, sol et maisons (demande de steve, 2026-12-21)

- **Haies, barrières et murets reliés** : un décor `"relier": true` (case « relié à ses voisins » de l'admin) se raccorde à ses
  voisins du même nom : coins, T, croisements. Ses formes de `"lien": "bras"` vont du centre au bord droit de la case et sont
  refaites vers chaque voisin ; celles de `"lien": "coin"` remplissent le quart entre deux voisins quand la haie est épaisse ;
  les autres (le poteau) restent au centre (`DECOR_LIENS` posé par `decorPiece` de carte.h, `decorJSONDessiner` de decors.h ;
  `formesTriangles(…, liens)` de formes3d.js pour l'atelier). Sortes : `barriere`, `barriere-blanche`, `palissade`, `muret`,
  `haie`, `haie-fleurie`, `cloture-fer`.
- **Jointures des sols** : voir « Les sols extérieurs en textures ».
- **Nouveaux décors** : banc, fontaine, pot de fleurs, charrette, tas de bois, boîte aux lettres, ruche, arche fleurie, torii,
  lanterne japonaise.
- **Nouvelles maisons** (`"batiment": true`, proposées par l'outil Bâtiment de l'atelier) : `maison-colombages`, `maison-etage`
  (balcon), `chaumiere-ronde`, `maison-pilotis`, `maison-japonaise`, `maison-pierre` ; la `pagode` refaite à 3 toits.
- Étape 82 du scénario : la carte d'essai `essai-decors` (faite par `essaiDecorsCarte` d'autotest.h), captures `82a` à `82f`.
  `ANIMONE3D_ETAPE=<n>` saute directement à une étape (essais) ; `ANIMONE3D_JUSQUA=<n>` s'arrête après celle-là.

### Studio IA : des prompts pour d'autres IA (page d'admin du NAS, demande de steve)

Onglet **Studio IA** de la page d'admin (`serveur/studio3d.js`, données : `/api/admin/studio`). Pour chaque Animone, décor ou meuble, il écrit
un prompt à partir de sa fiche et de son modèle actuel (taille, couleurs, parties, types, évolution), en anglais ou en français, pour :
un générateur 3D (600 signes au plus), un générateur d'images (planche 4 vues), une IA qui écrit un **script Blender** (avec les os du jeu pour
un Animone) ou une **recette JSON** du jeu, à recoller dans la page. On copie le prompt, on télécharge l'image de référence (4 vues) ou tous
les prompts de la liste (.txt, .csv). Rien n'est envoyé à une IA par le NAS. Le .glb obtenu s'importe dans l'éditeur (8 Mo, 20 000 triangles au plus).

**Inventer un décor** tire 12 décors au hasard (`serveur/studio3d_idees.js` : 13 ambiances x 24 sortes x petits plus), dessinés avec les formes simples ;
on prend leur prompt, ou on les crée dans `decors3d.json` pour les poser avec l'atelier. Essai : `tools/test_studio.js` (lancé par `test_atelier.py` si Node est là).

### Textures et modèles faits dans Blender (page d'admin du NAS, demande de steve)

**Modèles 3D → Textures** : les images de `contenu/textures/<nom>.png` (carrées, 16 à 128 points ; 10 de départ écrites par
`python3 tools/textures_depart.py` : bois, pierre, brique, herbe, tuiles, tissu, métal, sable, feuillage, neige). On en crée (unie ou
copiée d'une autre), on en importe (PNG ou JPEG, réduite à 128 x 128), on les peint au pixel (crayon, pot de peinture, pipette, gomme =
trous transparents, peinture « en boucle » pour des bords qui se raccordent, grain, plus clair / sombre, teinter, retourner, décaler),
avec l'aperçu répété et sur un cube ; la page dit quels modèles s'en servent (`/api/admin/textures`).
Chaque forme d'un Animone, d'un meuble, d'un décor ou d'une pièce des personnages peut prendre une **texture** et un nombre de
**répétitions par mètre** (« texture », « rep » ; la couleur de la forme la teinte : blanc = telle quelle). Le jeu range toutes les textures
dans un atlas de 2048 x 2048 (16 x 16 cases de 128 ; `source/textures.h`) ; un sommet a 13 flottants (`VF` de rendu.h : position, normale,
couleur, lumière, u, v, case). `gen_animone3d.py` écrit la texture dans le `.glb` (image `../textures/<nom>.png`).

**Importer un .glb** (Modèles 3D → Meubles ou Décors des cartes) : un modèle fait dans Blender (Fichier → Exporter → glTF 2.0, « glTF Binary »),
envoyé dans `meubles3d/<sorte>.glb` ou `decors3d/<nom>.glb` et noté dans « glb » de la fiche ; les formes de la liste s'ajoutent
par-dessus (aucune forme permise). Le jeu (`glbAjouter` de decors.h) garde ses nœuds, couleurs, couleurs des sommets et textures (images dans
le .glb). 1 unité = 1 m, posé sur le sol, l'avant de Blender vers +z. 20 000 triangles au plus. `tools/glb_essai.py` écrit un petit .glb
« comme Blender » (étape 72 du scénario, capture `78-textures`). Les Animones faits dans Blender passent toujours par Contenu → `animones3d/<id>.glb`.

**Télécharger pour Blender (.glb)** (Modèles 3D → Animones, Meubles, Décors des cartes, Personnages ; demande de steve) : le modèle qu'on voit
dans l'aperçu, en `.glb` que Blender ouvre (Fichier → Importer → glTF 2.0). Une forme = un objet nommé (« 3 boite », « haut 2 sphere »…, la
forme d'origine dans sa propriété `animone_forme`), le .glb déjà importé = l'objet « modele-importe » ; un matériau par couleur et par
texture, les textures et la peinture **dans** le fichier (répétées, sans lissage). Meubles et décors : la variante ou le style choisi, et
« … et toutes ses variantes » (un fichier chacune). Le fichier se réimporte par « Importer un .glb » (qui propose alors d'enlever les
formes de la liste, déjà dedans). Personnages : le héros entier de l'aperçu.

**Animones dans Blender, aller et retour** (Modèles 3D → Animones, ligne « Modèle du jeu ») : « Télécharger pour Blender » donne le .glb
du jeu avec son **armature** (racine, corps, tête, bras ou ailes, jambes ou pattes, queue) et les **12 animations** de sa famille
(`pourBlender` de `tools/gen_animone3d.py` : sans les niveaux de détail, textures dans le fichier). On change le maillage, les couleurs
ou les animations dans Blender en gardant les noms des os, puis on exporte en « glTF Binary » et « Importer un .glb » le met à la place
des formes (`depuisBlender` : vérifie les triangles, l'ordre des os et donne à la peau le nom de la famille ; `"blender": true` dans la
fiche, « Enregistrer » ne le refait plus ; « Revenir aux formes » le refait avec elles). Le scénario relit
`tools/essais/animone-blender.glb` (Trèflin importé puis exporté par Blender 5.3) : mêmes os aux mêmes places en jouant ses animations.
Écrit par `glbExporter` de `serveur/formes3d.js` ; le scénario relit `tools/essais/telecharge-admin.glb`, un fichier téléchargé ainsi.

### Peindre directement sur les modèles (page d'admin du NAS, demande de steve)

**🖌 Peindre sur le modèle** (Modèles 3D → Animones, Meubles, Décors des cartes, Personnages) ouvre une fenêtre de peinture. Le modèle
est **déplié tout seul** : chaque face de chaque forme (son « îlot » : une sphère entière ; le tour d'un cylindre ou d'un cône et ses deux
fonds ; les 6 faces d'une boîte ; les 5 d'un prisme ; le tour d'une « tour » et ses fonds) reçoit sa place dans une image de **256 x 256**
propre au modèle (la texture map), rangée en rangées avec la même densité partout (`peintDeplier` de `serveur/peindre3d.js`). L'image part
des couleurs (et des textures répétées) des formes ; on peint ensuite **sur le modèle en 3D** (pinceau de 1 point à 15 cm, qui passe d'une
face à l'autre sans couture ; remplir une face ou une forme ; pipette ; gomme = la couleur de la forme) ou point par point sur l'image
dépliée, à côté. Une forme en miroir partage la peinture de l'original (on peint les deux côtés à la fois). Télécharger / importer l'image
(pour la retoucher ailleurs), repartir des couleurs, refaire le dépliage (après avoir ajouté des formes : la peinture suit chaque face).
« Terminer » envoie l'image dans `contenu/peintures/<animone|meuble|decor|piece>-<nom>.png` ; chaque forme reçoit `"peinture"` et
`"ilots"` (`[x, y, l, h]` par face, `null` : face non peinte), gardés à l'enregistrement du modèle (`forme_peinture` de serveur3d.py).
Le jeu étire chaque face sur sa place (`cIlot` / `cTriUV` de `source/rendu.h`, `texForme` de textures.h), comme `tools/gen_animone3d.py`
(image `../peintures/<nom>.png` du `.glb`) et `formesTriangles()` de `formes3d.js`. La couleur d'une forme peinte ne compte plus (elle
est dans l'image), sauf une couleur du joueur (« teinte »… des personnages) qui teinte l'image : peindre ces formes en tons clairs.
L'image prend une **grande case de 256 x 256** de l'atlas (8 x 8 grandes cases, prises depuis la fin ; case 256 + n dans `VF`) ; toute image
de 256 x 256 ou plus (aussi celles des .glb de Blender) en prend une tant qu'il en reste. L'atlas des modèles est `TEX_MODELES` (rendu.h) :
il était confondu avec celui de la police (`TEX_ATLAS` de texte.h), ce qui abîmait le texte et les textures. Étape 73 du scénario
(`tools/peinture_essai.py` : une image et un .glb peints sur le « NAS » de test ; capture `79-peinture`).

### Mon apparence : la garde-robe du héros (comme Animone 2D)

**Menu → Plus → Système → Mon apparence** : la couleur de peau, puis pour la coiffure, le haut, le bas, les chaussures, le chapeau
et l'accessoire une pièce et une couleur (gauche / droite ou A ; « Au hasard » ; Y ou toucher le héros : le voir de dos). À droite,
le héros en 3D. Les pièces sont des formes simples dans `contenu/apparence3d.json` (9 coiffures au début, 20 avec celles de décembre et 7 barbes ; 10 hauts, 4 bas,
5 chaussures, 10 chapeaux, 7 accessoires ; les couleurs proposées pour chaque partie), dessinées par `source/apparence.h` sur un corps
de base (« jambe » : sur chaque jambe, qui bouge en marchant ; couleur « teinte » = la couleur choisie). Les tenues fermées (cape,
kimono, oreilles de chat…) s'ouvrent comme dans Animone 2D : une médaille (`tenue` de `succes.json`, ou `succes` de la pièce), la
machine à coudre (`tenue` de `recettes.json`) ou en les achetant (`prix`) ; drapeau « tenue:<id> ». L'apparence est dans la sauvegarde
(« apparence ») et part avec la présence en ligne (« look ») : les autres joueurs nous voient habillés pareil. Page : `source/garde_robe.h` ;
étape 66 du scénario (captures `74a` à `74c`).

**Modèles 3D → Personnages** de la page d'admin du NAS : changer les formes d'une pièce avec un aperçu du héros entier (essayer avec
les autres pièces et les couleurs), son nom, son verrou, son prix, sa médaille ; créer une pièce (copiée d'une autre), la supprimer, la
remettre comme dans la Release ; changer les couleurs proposées et les pièces de départ (`serveur/personnages3d.js`,
`/api/admin/apparence*` de `serveur3d.py`).

**Visages, gestes et mode photo** (demande de steve, 2026-12-22) :
- **Visages** : 13 expressions (joie, fou rire, colère, surprise, larmes, clin d'œil…). Dans un dialogue, le portrait de celui qui parle apparaît au-dessus de la boîte, sa bouche
  bouge et son expression suit ce qu'il dit ; on peut la choisir en commençant la réplique par `[joie]`, `[rire]`, `[triste]`, `[pleure]`, `[colere]`, `[surprise]`, `[pensif]`,
  `[clin]`, `[gene]`, `[amour]`, `[decide]`, `[dort]` ou `[neutre]`. En combat, les têtes du héros et du dresseur réagissent aux coups, aux K.O. et aux captures.
- **Roue des gestes** : ZL ou clic du stick gauche (G au clavier, bouton au visage sous le zoom au doigt) : saluer, danser, s'asseoir, applaudir, sauter de joie, rire, pleurer, bouder,
  cœur, dormir, victoire, réfléchir. Les autres joueurs en ligne les voient. La touche se change dans Options → Touches de la manette.
- **Habitants** : quand on passe tout près, ils se tournent et disent un mot sur l'heure, le temps, la tenue ou l'Animone de tête, et ils répondent aux gestes. Les phrases :
  `contenu/reactions.json` (atelier → Tous les fichiers JSON).
- **Mode photo** : roue des gestes → Photo, ou album → Prendre une photo. 19 poses, visages, sens, Animones autour du héros, 7 filtres, 7 cadres, caméra libre ; la photo va dans
  l'album, d'où elle se partage au panneau du village.
- **Pêche** : le héros lance, attend, sursaute, mouline avec une vraie canne qui plie, puis l'Animone bondit hors de l'eau.

**Gestes des habitants et du héros** (demande de steve, 2026-12-22) : 20 gestes sur le même squelette (`gestePose` de poses.h), déclenchés par
`source/gestes.h` d'après ce qui se passe. Un habitant tourne la tête vers le héros et le salue quand il approche, parle avec les mains, ouvre les bras à une
question, tend l'objet qu'il donne, lève les mains pour soigner ; un dresseur montre le héros du doigt, vient en marchant, et baisse la tête s'il est battu ;
sans rien à faire, chacun réfléchit, croise les bras, s'étire… Le héros hoche la tête, prend l'objet, ramasse, pêche (avec une canne), câline, pioche et pousse les
rochers. Personne ne reste un pied en l'air pendant un dialogue. Étape 85 du scénario.

**Personnages articulés et modèles tout prêts** (demande de steve, 2026-12-22) : chaque personnage a un squelette de 15 os (`persoPose`,
`source/apparence.h`) : genoux, coudes, chevilles, buste, tête, mèches de cheveux et paupières bougent en marchant, en courant, au repos et assis
sur une monture ; les anciennes pièces en profitent sans changement. Le corps est refait (`corps-articule`), avec 40 pièces nouvelles (visages, yeux,
coiffures, hauts, bas, chaussures, chapeaux, accessoires) écrites par `tools/personnages3d.py`, et six modèles : Lina, Maya, Yuki, Léo, Noah et Hugo.
En jeu : première ligne de « Mon apparence » (gauche / droite ; on retrouve « Ma tenue » en faisant le tour). Dans l'atelier : boutons
« Modèle tout prêt » des Habitants et de « Sa tenue » (cartes). Étape 83 du scénario.

**Toute la garde-robe au même niveau de détail** (demande de steve, 2026-12-22) : les 80 pièces de départ (visages, yeux, coiffures, barbes, hauts, bas,
chaussures, chapeaux, accessoires) sont refaites comme celles des six modèles, et tout se mélange dans Mon apparence comme dans l'atelier : les cheveux
rentrent sous les chapeaux, la ceinture sous les hauts longs. Une pièce déjà sur le NAS prend son nouveau dessin, sauf si elle y a été changée ; son prix
et « comment l'avoir » ne bougent pas. Vus de loin, les personnages ont un maillage plus léger. Les habitants, les joueurs de cartes, les marchands et le
deuxième joueur en profitent aussi.

**Chacun sa tête** (demande de steve, 2026-12-24) : les 527 habitants et dresseurs des cartes, les joueurs de cartes, le marché et les chefs de gare ont une
apparence à eux, écrite par `tools/habitants3d.py` (`contenu/pnj3d.json`) : le genre vient du prénom, la tenue du métier ou du pays (neige, désert, îles, Sakura),
la peau est claire, et la tête est choisie pour ressembler le moins possible aux autres. Les personnages importants sont faits un par un (`MAIN`).
`python3 tools/habitants3d.py` ne complète que ceux qui n'ont rien ; `verifier` signale les oublis et les doubles. 21 pièces de plus, en vente aussi pour le héros
(blouses, tabliers, combinaison, armure, robe longue, pèlerine, képi, béret, foulards, tresses, natte…) : `tools/personnages3d_metiers.py`. Étape 68 du scénario.

**Atelier → Habitants (apparence)** (`serveur/atelier3d/habitants.js`) : l'apparence de chaque habitant et dresseur des cartes, comme
celle du héros (mêmes pièces et couleurs), avec un aperçu 3D qui tourne. On la donne à un habitant (`"<carte>:<id>"`) ou à tous ceux
du même nom (`noms`, utile pour un personnage présent sur plusieurs cartes). Écrit dans `contenu/pnj3d.json` (au format de `lookTexte`),
lu par `pnjApparence()` de `source/apparence.h` ; sans rien, un habitant garde les pièces de départ avec les couleurs `cheveux` et
`habit` de sa carte. Étape 68 du scénario (capture `75-habitants`).

**Corps de base et visage** (demande de steve, 2026-12-14) : le corps commun à tous les personnages (torse, bras, mains, cou, jambe nue)
est la pièce `corps` d'`apparence3d.json`, et le visage se choisit comme une tenue : visage (forme de la tête, couleur de la bouche),
yeux (et leur couleur), nez (ou aucun), joues (rougeurs, taches de rousseur…). Tout se change dans Admin → Modèles 3D → Personnages
(groupe « Corps de base » en tête de la liste), se choisit dans Mon apparence et dans l'atelier → Habitants. Étape 70 du scénario
(capture `76-visage`).

**Taille et bras qui bougent** (demande de steve, 2026-12-14) : chaque personnage a une taille, de 55 % (un petit enfant) à 130 %
(`taille:NN` dans le texte de l'apparence ; `lookEchelle` de `source/apparence.h` grandit ou rapetisse tout le personnage depuis ses pieds).
Elle se choisit dans Mon apparence (ligne « Taille », par 5 %), dans l'atelier → Habitants et dans « Sa tenue » de l'éditeur de cartes
(curseur, boutons Enfant / Adulte). Les bras sont des maillages à part (`PersoM` : corps, jambe, bras droit, bras gauche) qui se balancent
en marchant, à l'opposé des jambes (`dessinerPersoM`) ; une forme est sur un bras si elle est à hauteur des bras et sur le côté, ou si
« sur le bras » est coché dans Admin → Personnages (`bras` dans `apparence3d.json`). Étape 71 du scénario (capture `77-taille-bras`).

**Coiffures homme et barbes** (demande de steve, 2026-12-21) : 11 coiffures de plus (rasé, brosse, raie sur le côté, undercut, banane,
crête, afro, dreadlocks, chignon samouraï, mèche sur les yeux, dégarni) et une nouvelle partie **Barbe** (`AP_BARBE`, clé « barbe ») :
collier de barbe, barbe courte, grande barbe, bouc, moustache, moustache en guidon, favoris. Pas de barbe au départ ; sans couleur
choisie, la barbe a la couleur des cheveux (`lookCoul`). Les barbes redessinent la bouche devant elles (couleur « visage »). Elle se
choisit dans Mon apparence, l'atelier → Habitants et l'admin → Personnages ; une ancienne apparence (sans « barbe: ») se relit sans
barbe. Étape 81 du scénario (captures `99h-apparence-barbe`, `99i-coiffures`, `99j-barbes`).

**Comment avoir les pièces** (admin → Modèles 3D → Personnages, demande de steve 2026-12-21) : pour chaque pièce, « De base » (tout le
monde l'a), « À gagner » (sa médaille, ou une médaille / une recette de couture qui la donne), « En vente » (son prix, dans Mon
apparence) ou « À gagner ou en vente » ; dans la fiche de la pièce, ou pour toute une partie d'un coup dans le tableau en bas de la
page (`/api/admin/apparence_acces`, essayé par `tools/test_admin_plus.py`). Dans `apparence3d.json` : `verrou`, `prix`, `succes`.

**Tenues de saison** (idée choisie par steve, 2026-12-22) : 22 pièces vendues seulement à leur saison : Noël (1er décembre au 6 janvier), printemps
(20 mars au 31 mai), été (15 juin au 10 septembre), Nuit des Lanternes (10 octobre au 10 novembre). Pendant une saison, chaque boutique a une ligne
« Tenues » : on essaie la pièce sur le héros qui tourne, on l'achète, on la met ; « Toute la tenue » prend ce qui manque avec une remise. Une pièce achetée
reste dans la garde-robe toute l'année ; hors saison, Mon apparence dit quand elle revient. Dans l'admin (Modèles 3D → Personnages → « Tenues de saison ») :
dates, vente selon les dates / ouverte / fermée, remise, annonce, nouvelles saisons ; la saison et le prix de chaque pièce sont dans « Comment avoir les pièces ».
Dessins : `tools/personnages3d_saisons.py` ; jeu : `source/tenues.h` ; étape 86 du scénario.

### Le décor de saison (idée choisie par steve, 2026-12-22)

Les cartes s'habillent toutes seules selon la date, sans changer un seul modèle (`contenu/saisons3d.json`, `source/saisons3d.h`) :
- **Hiver** (1er décembre au 28 février) : neige sur l'herbe, couche épaisse sur les toits, arbres et rochers poudrés ; **Noël** (1er décembre au
  6 janvier) ajoute guirlandes, sapins décorés et couronnes ; **Printemps** : arbres en fleurs, pétales, petites fleurs ; **Été** : pâquerettes et
  fanions ; **Automne** : arbres roux, feuilles par terre et en l'air, tas de feuilles ; **Nuit des Lanternes** (10 octobre au 10 novembre) : lampions, citrouilles.
- **Fêtes** (demande de steve, 2026-12-23), sur tous les bâtiments : **Halloween** (24 octobre au 2 novembre : guirlandes de citrouilles et de chauves-souris, fantômes sur les toits,
  citrouilles devant les portes, chaudron de bonbons), **Pâques** (de dix jours avant le dimanche de Pâques au lundi, la date change chaque année : œufs peints, lapins, paniers) et
  **Nouvel An** (30 décembre au 2 janvier : étoiles, ballons, horloge, confettis, et des feux d'artifice la nuit ; la neige et les sapins restent). Captures `95k` à `95q`.
- L'Archipel (tropical), les déserts, les grottes et les intérieurs n'ont pas de neige. Option du jeu « Décor de saison » pour le couper.
- **Atelier → 🍂 Décor de saison** : dates, ouverte / fermée à la main, régions, lieux, couleurs, textures, quantité, décors posés, avec la carte en 3D à
  côté. Quand deux saisons se chevauchent, chaque morceau vient de la plus haute de la liste. Les textures se peignent ou se remplacent dans
  Modèles 3D → Textures. Dans **Cartes** : voir la carte avec une saison, lui donner la sienne (Réglages), ou poser un décor pour une saison (sa fiche).
- Regarder une saison sur PC : `ANIMONE3D_SAISON=hiver,noel`. Textures de départ : `python3 tools/textures_saisons.py`.

### L'Animopédia en 3D et le test de fluidité (demande de steve, 2026-12-22)

Dans l'**Animopédia**, l'Animone choisi tourne en 3D dans le panneau de droite. **A** (au doigt : « Voir en 3D ») l'ouvre en grand sur un
socle, avec la liste de toutes ses animations (repos, marche, course, attaques, câlin…) : haut / bas pour choisir, A pour rejouer,
gauche / droite pour l'Animone suivant, stick droit pour tourner et zoomer, Y pour son cri ; au doigt, on glisse sur l'Animone pour le
tourner et on pince pour zoomer. Un Animone seulement aperçu reste une silhouette (`source/apercu3d.h`).

**Options → Test de fluidité** (`source/fluidite.h`) : la console lit et dessine un par un les Animones, les meubles et les décors
(variantes comprises), et liste ceux qui sont **trop lourds**, le pire d'abord : triangles de près, sur la carte et de loin, mémoire,
temps de lecture et de dessin, chacun avec sa limite (`FLU_LIM`). Y : tous les modèles ou seulement les trop lourds. Le bilan est écrit
dans `fluidite.txt`, à côté de la sauvegarde. À lancer sur la Switch : les temps d'un PC ne disent rien de ceux de la console.
Étape 87 du scénario (captures `87a` à `87g`), et `tools/test_pc.sh tactile` (capture `98t`).

### Ombres et lumières de la nuit (idées 3 et 4 choisies par steve, 2026-12-22)

Les maisons, les arbres, les personnages et les Animones ont une **vraie ombre**, douce, qui tourne et s'allonge avec l'heure du jour (la lune
prend le relais la nuit). Le soir, **tout ce qui est lumineux éclaire autour de lui** : les vitres s'allument une à une et posent une flaque
de lumière devant la maison (vers 23 h, une partie s'éteint), les lampadaires, lanternes, feux de camp, champignons et cristaux, les lampes et
cheminées des maisons (aussi celles qu'on pose chez soi), les lucioles, et l'Animone Flamme ou Étincelle qui suit le joueur.

- **Options du jeu** : « Ombres » (Partout, Décor seulement, Simples) et « Lumières de nuit » (Oui, Non), pour alléger si la console ralentit.
  Sur Android, « Décor seulement » au départ.
- **Admin ou atelier → Ombres et lumières** (`serveur/lumieres3d.js`) : un coin de village en 3D dont on fait passer l'heure ; force et longueur des
  ombres, couleur de la nuit, heures et portée des fenêtres, lampes, lucioles, puis chaque modèle (portée, force, couleur, vacille, quand).
  Écrit `contenu/eclairage.json`, en brouillon jusqu'à « Publier ».
- **Atelier → Cartes** : la force des ombres et des lumières d'une carte (Réglages de la carte), et un habitant de type « Lumière » à poser où l'on veut.
- Dans le jeu : `source/eclairage.h`. Étape 94 du scénario (captures `94a` à `94i`), qui vérifie aussi le budget de dessin.

### Les transports : monture, barque et petit train (idée 7 choisie par steve, 2026-12-23 ; style cosy et chibi)

- **À dos d'Animone** : Menu → Monture montre ceux qui peuvent porter le héros (ceux de leur fiche, et les formes évoluées des quatre pattes, dragons, griffons, oiseaux et roulants :
  133 en tout) et six **selles** à acheter. Maintenir la course fait **galoper** tant qu'il lui reste de l'élan. Y : descendre.
- **La barque** : au ponton du nouveau **Grand Lac des Nénuphars** (sentier en bas du Lac Miroir, ou en train) et au Lac Miroir. On rame au stick, son Animone à la proue, on y pêche,
  on descend sur les îles ; elle reste où on la laisse, et la **cloche** de l'embarcadère la rappelle.
- **Le petit train** : une gare en haut de 13 villages, sur deux lignes (Vallée et Brumefer). On parle au chef de gare, on choisit un village déjà visité, et le paysage défile (A : siffler, B : passer).
- **En ligne**, on voit les autres joueurs sur leur Animone (et sa selle) ou dans leur barque.

**Tout se règle** dans l'atelier → **Transports** (`contenu/transports.json`, `serveur/atelier3d/transports.js`) : qui porte, vitesses, galop, selles et prix, embarcadères, lignes, gares, et un plan où
l'on déplace le quai, la barque et la cloche à la souris. Rien n'arrive aux joueurs avant « Publier ».
Dans le jeu : `source/transports.h`. Modèles et cartes : `tools/transports3d.py` (`--cartes` refait les cartes). Étape 110 du scénario (captures 111a à 111q). Regarder une monture : `ANIMONE3D_VOIR="monture:<id>"`.

### Les événements en ligne (idée 5 choisie par steve, 2026-12-23 ; style cosy et chibi)

Cinq fêtes dans l'année, calées sur le décor de saison : **la tournée des paquets** (décembre), **la pluie d'étoiles** (Nouvel An), **la semaine des cœurs** (8 au 16 février),
**la grande chasse aux œufs** (Pâques) et **la nuit des citrouilles** (Halloween).

- **La chasse** : chaque jour, le jeu cache cinq trouvailles sur chaque carte dehors, à de nouveaux endroits. Elles font des petits bonds ; les dorées en valent cinq. Les habitants en
  donnent aussi, une fois par jour, quand on leur parle.
- **Les récompenses** : la page « Événement ! » (menu → Village, ou l'hôte à Bourg-Trèfle) : ma chasse (objets, meubles et un chapeau de fête), tout le village, l'échoppe, mes amis.
- **Entre amis** (en ligne) : une trouvaille en donne aussi aux amis de la même carte ; on offre des **paniers surprises** (ils arrivent par lettre) ; on **cache une surprise** sous ses pieds
  et celui qui la trouve gagne, celui qui l'a cachée aussi. Les trouvailles de tous s'ajoutent : à 60, 150 et 300, chacun reçoit une lettre avec sa part. Hors ligne, la chasse marche ;
  ce qu'on a trouvé est envoyé à la prochaine connexion.
- **Tout se règle** : atelier → Activités → **Événements en ligne** (dates, modèles, combien par carte, hôte, récompenses, prix, cadeaux entre amis ; en haut, l'événement en cours, qui a trouvé
  quoi, « Remettre à zéro »). Un nouvel événement : « En faire un autre à partir de celui-ci ». Rien n'arrive aux joueurs avant « Publier ».
- Fichiers : `contenu/evenements3d.json`, `source/evenements3d.h`, `serveur/atelier3d/evenements.js`, `donnees/evenements.json` (sur le NAS) ; modèles et objets de départ : `python3 tools/evenements3d.py`.
  Essais : étape 108 du scénario (captures 110a à 110o), `tools/test_pc.sh enligne` (88, 89), au doigt (98zc, 98zd), `python3 tools/test_evenements.py`. Pour voir une fête : `ANIMONE_DATE=2027-03-28`.

### La Place des Jeux (idées 1 à 6 choisies par steve, 2026-12-23 ; style cosy et chibi)

À côté de Bourg-Trèfle (la grande arche « Jeux »), une fête foraine avec cinq jeux, chacun en trois niveaux (Facile, Normal, Expert) :

- **Course d'Animone** : un vrai circuit de trois tours. Chaque Animone court à sa façon d'après son squelette (vol, bonds, glisse, roule…). Sauter haies et souches (A),
  éviter flaques et tonneaux, attraper des baies pour foncer (Y).
- **Concours de pêche** : 90 secondes au bord de la mare contre d'autres pêcheurs, c'est le poids total qui compte.
- **Cuisine rapide** : des clients passent commande ; prendre les bons ingrédients et servir avant qu'ils ne s'impatientent.
- **Cache-cache** : dans un vrai village déjà visité. Le thermomètre dit si l'on chauffe, Y appelle les Animones, A les touche ; ceux qu'on trouve suivent en file.
- **Rythme et danse** : sur la scène, avec son Animone, au rythme de la musique choisie.
- **Tickets et échoppe** : les médailles donnent des tickets (avec un maximum par jour), échangés à l'échoppe contre des meubles, des tenues et des graines rares.
- **Classement du village** : le meilleur score de chaque joueur, gardé sur le NAS (`/api/jeu/concours_*`, un concours `fete-<jeu>` par jeu).

**Tout se règle** dans l'atelier → **Place des Jeux** (`contenu/jeux3d.json`, `serveur/atelier3d/jeux3d.js`) : durées, difficulté, médailles, tickets, lots et prix, et le plan du
circuit, dont on attrape les points et les obstacles à la souris. Rien n'arrive aux joueurs avant « Publier ».
Dans le jeu : `source/jeux3d.h` et `source/jeux_*.h`. Modèles et carte : `tools/jeux3d.py` (`--carte` refait la carte), tenues : `tools/personnages3d_jeux.py`.
Étape 104 du scénario (captures 104a à 104w) ; un seul jeu : `ANIMONE3D_ETAPE=104 ANIMONE3D_JEUX=course|peche|cuisine|cache|danse|vues|echoppe`.

### Bâtiments, intérieurs et meubles animés (idées 5, 6 et 7 choisies par steve, 2026-12-22 ; style cosy et chibi)

- **Bâtiments** : les 38 bâtiments sont redessinés, ronds et trapus : tuiles en relief, poutres, lucarnes, jardinières, cheminées qui fument, moulin qui tourne.
  Leur porte s'ouvre quand le héros est devant. 10 **enseignes** (boutique, nid, arène, laboratoire, auberge…) s'accrochent d'après ce qu'il y a derrière la porte.
- **Intérieurs** : papier peint et lambris, fenêtres à rideaux (jour et nuit), cadres, étagères et guirlandes aux murs, vrais sols (parquet, tomettes, carrelage…),
  grands tapis à franges ou ronds, paillasson à l'entrée. Les lampes et le feu éclairent les meubles le soir (`source/eclairage.h`).
- **Meubles** : 66 meubles redessinés ou ajoutés. Portes d'armoire, de frigo et de four, tiroirs, couvercles de coffre s'ouvrent devant le héros ; l'horloge donne
  l'heure du jeu, le feu vacille, lance des étincelles et **crépite** quand on est tout près (son « feu », remplaçable dans l'atelier → Sons).
- **Tout se règle** : Admin → Modèles 3D → Meubles / Décors : textures, et « Mouvement » de chaque forme (bouton « Voir bouger ») ; atelier → **Intérieurs** : murs, sols,
  tapis, fenêtres, avec une vraie pièce en 3D à côté ; atelier → Cartes : l'enseigne d'un bâtiment. La vue 3D des cartes montre les textures. Rien n'arrive aux joueurs avant « Publier ».
- Un modèle déjà changé sur le NAS n'est jamais remplacé par la Release ; les autres prennent le nouveau dessin.
- Refaire les modèles : `python3 tools/textures_maisons.py`, `python3 tools/batiments3d.py`, `python3 tools/meubles3d.py`. Les regarder sans jouer :
  `ANIMONE3D_MODELES=<dossier> ANIMONE3D_VOIR="batiments;meubles;<nom>;carte:<id>:x:z:dist:angle:hauteur"` (`ANIMONE3D_OUVERT=1` : portes ouvertes). Étape 97 du scénario (captures 97a à 97k ; 97j et 97k : le mur au-dessus des portes).

### Autres options (comme Animone 2D)

Combats rapides (x2), taille de l'interface (normale ou grande), main (gaucher : au doigt, le bouton A à gauche et le bâton à
droite), **touches de la manette** (chaque action sur le bouton de son choix), **adresse du NAS**, **Guide du joueur** (les rubriques de `contenu/guide.json`, copié d'Animone 2D) et revenir à l'écran titre. Un dresseur avec un partenaire (« duo ») se bat en **duo** : tes deux premiers Animones contre eux deux.

### Sons, musiques et vibrations (comme Animone 2D)

Les mêmes musiques et bruitages qu'Animone 2D (petit synthétiseur, ou les fichiers de l'atelier : `sons/`, `sons/cris/`,
`musiques/`) : musique du titre, des villages, des routes, des bois, de la nuit, des combats et de la victoire, ou celle choisie
pour une carte ; bruits des menus, des dialogues, des coups, des Bulles, des captures, des niveaux, des évolutions, des portes,
des herbes, des pas, de l'eau, des coffres, des achats, des quêtes et médailles ; le cri de chaque Animone. La manette (ou le
téléphone) vibre aux coups forts et aux captures. **Options** : volume de la musique et des bruitages, bruits de pas, vibrations.

### Musiques et ambiances par lieu et par saison (idée choisie par steve, 2026-12-23 ; style cosy)

- **32 musiques** composées pour le jeu : le village et la route changent à chaque saison ; la nuit, la pluie, Noël, Halloween, le Nouvel An et la Nuit
  des Lanternes ont la leur, comme la ferme, la plage, le désert, le volcan, les grottes, la mer, les nuages, Village Sakura, les maisons, les boutiques,
  l'arcade, le club de cartes et la Place des Jeux. D'une musique à l'autre, l'une s'efface pendant que l'autre arrive, et elle reprend où elle en était.
- **Les sons d'ambiance** : oiseaux du printemps, cigales, grillons et chouettes la nuit, pluie (sur le toit quand on est dans une maison), tonnerre, vent,
  vagues, ruisseau de plus en plus fort au bord de l'eau, gouttes dans les grottes… Option « Sons d'ambiance » (0 à 10) à côté de la musique et des bruitages.
- **Des sons à eux** pour la ferme (labourer, semer, arroser, récolter, les cris des animaux), l'arcade (rebonds, gelées, pince, tickets, records) et le Duel d'Animones.
- **Tout se règle** (`contenu/sons3d.json`) : atelier → Ambiances et musiques. On choisit un lieu, une saison, une heure et un temps, et on écoute ce que les joueurs
  entendront ; puis les règles, les volumes, les lieux, et chaque son (« Mettre mon son », « Remettre celui du jeu »). Les joueurs le reçoivent après « Publier ».
- Refaire les sons de départ : `CHIRP=<dossier de chirp> tools/sons3d/fabriquer.sh [nom…]`. Étape 103 du scénario.

### Les boutiques des exploits et le marchand ambulant (zone 1, étape 5)

Comme Animone 2D (`contenu/boutiques.json`) : la **Boutique des Exploits** à la Tour des défis, qui se paie en **Jetons d'Exploit**
(gagnés aux missions du jour, au raid du week-end et aux gardiens de la tour), et le **marchand ambulant**, chaque jour dans un
autre village avec quelques objets rares du jour.

## Les icônes et les menus (demande de steve, 2026-12-23)

Tous les menus ont un nouvel habillage cosy (papier crème, bord cousu, auvent, ruban), et chaque objet a son icône, partout où on le voit : sac, boutiques, cuisine, établi,
commandes, maison, combat, récompenses. Le sac est une grille : les flèches vont d'un objet à l'autre, L / R changent de poche ; au doigt, on touche ou on balaie. Un objet reçu
s'affiche un instant à l'écran. Un meuble montre son modèle 3D.

- Changer une icône : page d'admin ou atelier → **Icônes** (forme, couleurs, petit signe, visage, ou une image PNG à soi), puis « Publier ». « Dessiner celles qui manquent » s'occupe des objets nouveaux ;
  « Vérifier » dit lesquels n'en ont pas.
- Les couleurs des menus : atelier → **Thème** ; « Style : pixel » remet l'habillage pixel art d'Animone 2D.
- Fichiers : `contenu/icones/<objet>.png`, `contenu/icones3d.json`. Après avoir ajouté des objets : `node tools/icones_objets.js`.
- Regarder toutes les pages : `ANIMONE3D_MENUS=<dossier> build-pc/animone3d` (`ANIMONE3D_VOIR="sac;boutique"` : seulement celles-là ; `ANIMONE3D_DOIGT=1` : comme sur un téléphone).
