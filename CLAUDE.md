# CLAUDE.md — Animone 3D

Animone en **3D complète** (choix de steve, 2026-12-08) pour **Switch (homebrew .nro)**, **Android (.apk)** et PC (tests).
Tout est écrit **en français** : code, commentaires, noms de fichiers, messages de commit, textes du jeu.

## Règles

- C + SDL2 + **OpenGL ES 2** (le même code de dessin partout). Une seule unité de compilation : `source/main.c` inclut les `.h`.
- Le prototype **embarque son contenu** (romfs du .nro, assets de l'APK, `contenu/` sur PC) et prend au lancement ce qui a
  changé sur **son propre serveur du NAS** (`serveur/serveur3d.py`, port 8886 ; décision de steve : un 2e serveur, celui
  d'Animone 2D ne change pas). Copie gardée dans `<données>/nas/`, prioritaire sur le contenu du jeu (`source/nas.h`).
  Le scénario `tools/test_pc.sh nas` le vérifie ; installation sur le NAS : `docs/NAS.md`.
  Retour au premier plan (Android reprend le jeu sans le relancer ; steve, 2026-12-21) : `FOND_REVENU` (entrees.h), `nasRetourLancer` /
  `nasRetourFini` (synchro dans un fil, nas.h), `nasRetourMaj` (main.c) relit la carte si `nasAChange("cartes/")` ; vérifié par le scénario `nas`.
- Les données viennent d'Animone (`Setivos/animone`, dossier `contenu/`) : `tools/convertir_cartes.py` et `tools/modeles.py`.
- Le cahier des charges (Claude Doc « Animone 3D — Cahier des charges ») fixe la suite : on avance par lots (lot 1 : fondations du moteur).
- Les modèles 3D des Animones sont des `.glb` (glTF 2.0) dans `contenu/animones3d/`, écrits par `tools/gen_animone3d.py`
  à partir des formes simples (`modele` dans `contenu/animones/*.json`) ; sans `.glb`, le jeu se rabat sur ces formes.
  Après avoir changé les formes d'un Animone, relancer `python3 tools/gen_animone3d.py`.
- Les 461 Animones (lot 2) : `python3 tools/modeles.py <contenu d'Animone>` écrit les fiches ; les 10 du prototype ont des
  formes faites à la main (`MODELES`), les autres viennent du générateur `tools/dessin3d.py` (il refait en 3D le « dessin » du générateur
  de l'atelier d'Animone 2D ; pour les 41 dessinés à la main, recette relevée sur l'image dans `RELEVES`). Puis `python3 tools/gen_animone3d.py` (les .glb : sommets partagés, sans normales, couleurs en octets) et
  `tools/icones.sh`. Le jeu lit un modèle à la demande : toujours passer par `espece(i)` (contenu.h), jamais `ESP[i].modele`.
- Squelettes : un par famille (`squelette` dans la fiche), 12 animations partagées dans `contenu/squelettes3d/<famille>.glb`,
  reliées aux os par leur nom. La capture `12-animations` du scénario montre toutes les animations de tous les Animones.
- Animones détaillés (demande de steve, 2026-12-22 : « un niveau de détail égal aux premiers », « bien choisir le squelette ») : une recette par
  Animone dans `tools/recettes3d.py` (`@recette('<id>', '<squelette>')`, d'après son image d'Animone 2D), avec les morceaux de `tools/detail3d.py`
  (`yeux`, `masque`, `oreille`, `aileplumes`, `flamme`, `cristal`…) ; elle passe avant `dessin3d.py`. `python3 tools/recettes3d.py <ids>`,
  puis `gen_animone3d.py <ids>` et `tools/icones.sh`. Fiche : `"recette": true`.
  Les 461 sont faits : `recettes3d_vallee.py` (n° 1-151) et `recettes3d_brumefer.py` (152-306) d'après l'image 2D, `recettes3d_archipel.py`, `recettes3d_iles.py`,
  `recettes3d_cite.py` (307-461) d'après la « description » de la fiche (steve, 2026-12-22) ; corps et visages communs : classe `Bete` de `tools/corps3d.py`.
  Squelettes (`FAMILLES` et `poseFamille` de gen_animone3d.py) : bipede, quadrupede, oiseau, dragon, griffon (quatre pattes et des ailes), slime, poisson, serpent, insecte (aussi araignées
  et crabes), tentacules, fantome, roulant ; une nouvelle famille s'ajoute aussi à `MOD_FAMILLES` / `MOD_OS` (serveur3d.py) et `ST_FAM` (studio3d.js).
  « attache » d'une forme = la charnière de son os. De loin (LOD), les petits détails disparaissent pour tenir les budgets.
- Niveaux de détail : 3 maillages par `.glb` (extension `MSFT_lod`). Repli 2D : `contenu/animones2d/<id>.png`,
  refaites par `tools/icones.sh` après un changement de modèle. Les cartes sont découpées en blocs de 8 m (champ de vision).
- Règles de calcul : `source/regles.h` est une **copie automatique** de celui d'Animone 2D (décision de steve) ;
  ne pas le modifier ici, changer Animone 2D puis lancer `python3 tools/copier_regles.py`.
- Cartes de la Vallée (lot 2) : `python3 tools/convertir_cartes.py <contenu d'Animone> --vallee`. Les noms de sols, décors et
  bâtiments d'Animone sont dessinés par `source/decors.h` (même table de sols que `SOL_CAR` du convertisseur) ; un nouveau
  nom de décor s'y ajoute dans `decorNom` (un meuble d'intérieur dans `mobilier`). Les intérieurs (`"interieur": true`, `mur`)
  sont trouvés par les portes ; leurs murs sont cachés côté caméra (`construireMurs`, `dessinerCarte`). Les étapes 38-39 du scénario visitent toutes les cartes (`CARTES_VALLEE`).
- Régions 2 et 3, Brumefer et l'Archipel (steve, 2026-12-17) : `python3 tools/convertir_cartes.py <contenu d'Animone> --tout` (179 cartes, les 3 régions ; les apparences vont dans `pnj3d.json`
  sans toucher à celles déjà choisies). Carte : `"region"` (`C.region`, musique des routes dans audio3d.h), `"glisse"` (`glisser`, `GLI` de monde.h), ambiances `brumefer` et `abysses` (decors.h) ;
  `source/voyage.h` (action « aller » avec « voyage » : bateau, train) ; `revanche` / `revancheSi` d'un dresseur (`proposerRevanche`, histoire.h) ; un objet par terre pose son `drapeau` ;
  onglets par région (L / R) de `carte_monde.h` et de la page des badges. Étape 76 du scénario : chaque carte de ces régions.
- Combat (lot 2) : `source/effets.h` dessine les 21 effets (« anim » des attaques, même noms que `contenu/effets/` d'Animone 2D)
  et les états ; `combat.h` suit `doAttack` / `peutAgir` / `finDeTour` d'Animone 2D, avec talents (`TALENTS`, contenu.h), objets tenus
  (`tenuEffet` / `tenuBonus`, jeu.h), météo et difficulté (`combat.json`, drapeaux `diff:facile` / `diff:defi`), 5e attaque (`B_OUBLIER`),
  brillants ; les évolutions et leur scène dans `source/evolution.h` (`E_EVOLUTION`). `tools/modeles.py` copie les 150 attaques,
  les talents et les évolutions. Captures `22-effets`, `23-combat-desert`, `39` à `42` (étape 57).
- Effets et gestes des attaques (steve, 2026-12-22 : « plus diversifiés ») : `contenu/effets3d.json` = une recette par attaque (geste, charge, vol, impact, forme, c1, c2, n, taille), dessinée par
  `source/attaques3d.h` (inclus par combat.h) ; `u` de 0 à 1, le coup porte à `u = .5`. Gestes : `GESTES` / `geste()` de `gen_animone3d.py` (`python3 tools/gen_animone3d.py squelettes`) + `GESTES3D`, `gestePourFamille`
  (ce que chaque squelette sait faire), `gesteChemin` (la course vers la cible). Un nouveau nom s'ajoute dans la table (`CH_NOMS`, `VO_NOMS`, `IM_NOMS`, `FORMES3D`) et son `case`. Sans recette, ou « anim » changé
  dans l'atelier : les 21 effets d'effets.h. Durée : `B.attD`, avancement `ATT_U`. Étape 88 ; pour regarder : `ANIMONE3D_ETAPE=88 ANIMONE3D_ATTAQUES=toutes|<id>,<id>` (`ANIMONE3D_ATTAQUES_COTE=1` : l'adversaire attaque).
- Sac en combat (steve, 2026-12-17) : états `B_SAC` (poches Bulles / Soins, `SACC`) et `B_SACQUI` de combat.h ; `bulleBonus` (toutes les sortes de Bulles d'Animone 2D), `soinAppliquer`
  (soins et rappels, aussi dans le sac du menu). La Bulle simple est dans `P.bulles`, les autres sortes dans `P.sac`. Fermé en ligne (`B.pvp`). Étape 77 du scénario.
- Jour, nuit, météo (lot 2) : `heureJeu` / `estNuit` / `nuitFacteur` et `ambianceMoment` (carte.h : `C.ambBase` = l'ambiance de la carte,
  `C.amb` = avec l'heure et la météo, recalculée à chaque image) ; particules `dessinerMeteo`, `etoiles`. Les rencontres ont un `moment`
  (`RM_*`, `rencOk` dans monde.h, comme Animone 2D). Tests : `heureForcee`, `meteoForcee` (étape 58), `ANIMONE_HEURE`.
- Heure et météo à l'écran (steve, 2026-12-24) : `heureMeteoDessiner` (monde.h), en haut à gauche, seulement `enPromenade()` et pas en décorant (`heureMeteoVisible`). Une nouvelle météo s'ajoute dans la table de
  `meteoNom`, avec son icône `meteo-<nom>` dans `MENUS` de `tools/icones_objets.js`. Dehors, rien d'autre au-dessus de y = 144 à gauche (« En ligne » est à 64, la quête suivie et les tutoriels commencent là). Étape 114.
- Objets des cartes (lot 2) : `HB_OBSTACLE` (table `OBST` de carte.h = celle d'Animone 2D), `HB_SOURCE`, `HB_ROCHER` (`rocherPousser` ; A le tient, reculer le tire : `ROC`, `rocherTenirMaj`, toujours l'inverse exact de pousser, étape 117 ;
  drapeau « rocher:<carte>:<id>:x:y », `plaquesMaj` : une dalle ne réagit qu'à un rocher), `HB_MESSAGE`, `HB_SCENE` (`SC`, `sceneEtape`),
  `HB_LUMIERE`, tous dans histoire.h ; écrits par `convertir_cartes.py`. Obstacles et rochers bloquent leur case (`C.bloque`).
- Temps et météo (steve, 2026-12-20) : onglet « Temps et météo » de `/admin` (`temps_admin` / `temps_vue` de serveur3d.py, `donnees/temps.json`) :
  vitesse, heure, arrêt, temps réel, météo partout. Le jeu : `TJ` / `tempsJeuSec` / `tempsLire` / `tempsDemander` (carte.h ; `/api/temps` au lancement,
  `temps` de la présence, `EL.temps`), `heureJeu` et le tirage de `meteoMaj` en découlent (même météo pour tous). Étape 78, `tools/test_temps.py`.
- Monde, suite (lot 2) : monture et surf (`M.monture`, `M.surf`, `montureDispo` / `nageurDispo` / `eclaireur` dans jeu.h ; l'eau a
  `C.bloque = 2` et se traverse avec `PHYS_EAU`), pêche (`source/peche.h`), grottes `sombre` (la lumière de l'`eclaireur` : `lampePoser` de carte.h, `uLampe` du shader, posée avant `scene3D`), Répulsif (`P.repousse`), carte du monde
  (données `source/carte_monde.h`, écran recopié de zones.h d'Animone 2D dans `source/carte2d.h`, `contenu/monde.json` écrit par `convertir_cartes.py`). Le menu a des lignes variables : `menuListe` / `menuIdx(MN_…)`.
- Histoire (lot 2) : `source/histoire.h` (drapeaux d'Animone 2D, répliques JSON des habitants, dresseurs et leur vue, quêtes,
  badges, barrières, gardiens, coffres, arbustes) ; `tools/copier_histoire.py <contenu d'Animone>` copie quêtes, badges et objets.
  Menus : `source/menus.h` (l'état `MN`/`OPT` est déclaré dans `monde.h`). Étapes 46-56 du scénario.
- NAS : page d'admin `/admin` (`serveur/admin.html` + `/api/admin/*` dans serveur3d.py, mot de passe haché dans `admin.json` sur le NAS ;
  le jeu envoie `console` et `version` avec le manifeste). Le serveur s'installe tout seul les nouvelles Releases (jeton sur `/maj` ou `/admin`, `tools/test_maj_nas.py`) ; la CI écrit
  `contenu/version.json` dans `animone3d-nas.zip` et le jeu ignore un NAS plus ancien que lui (`nasVerifierVersion`).
  Un fichier changé sur le NAS est gardé à chaque Release ; `apparence3d.json`, `meubles3d.json`, `decors3d.json` et `pnj3d.json` reçoivent
  quand même les pièces / meubles / décors / clés que la Release ajoute (`fusionner_gardes`, aussi au démarrage du serveur).
- Éditeur des modèles 3D (page d'admin → Modèles 3D, demande de steve) : `serveur/modeles3d.js` (aperçu WebGL avec les mêmes formes
  que `gen_animone3d.py`) et `/api/admin/modeles|modele|modele_ecrire|modele_remettre` de serveur3d.py : la fiche est écrite sur le NAS
  (`genere: false`), le .glb refait par `gen_animone3d.py` (copié à côté du serveur par build.yml), l'image de repli 2D vient de l'aperçu.
- Meubles 3D (page d'admin → Meubles 3D, demande de steve 2026-12-14) : `contenu/meubles3d.json` (formes simples par « sorte »,
  lu par `meubleJSON` / `meubleFormes` de decors.h avant le dessin C de `mobilier()` ; maisons et intérieurs), `serveur/meubles3d.js`,
  `/api/admin/meubles|meuble|meuble_ecrire|meuble_nouveau|meuble_supprimer|meuble_remettre` (objets `meuble-<sorte>` d'objets.json,
  vente chez Capucine dans `cartes/boutique.json`, `meuble_sorte` = `meubleSorte` de maison.h). `ANIMONE3D_MEUBLES_EXPORT=<fichier>`
  réécrit le fichier depuis decors.h ; étape 63 du scénario : même dessin.
- Décors 3D des cartes (Modèles 3D → Décors, demande de steve 2026-12-14) : `contenu/decors3d.json` (nom = celui des cartes, titre,
  `tourner`, `varier`, formes comme les meubles), `decorJSON` / `decorJSONDessiner` (decors.h ; appelés par `decorPiece` de carte.h et
  `decorNom`) ; export `ANIMONE3D_DECORS_EXPORT` (hook `CREC` de rendu.h qui note cBoite/cTronc/cSphere) ; `/api/admin/decors|decor|
  decor_ecrire|decor_nouveau|decor_supprimer|decor_remettre`. `aligner` (barrière : tournée selon ses voisins, `estDecor`), `surleau`. Variantes `<nom>@lucioles` / `<nom>@foret` (`decorJSONIci`), bâtiments (`maison`, `batiment` : `estBatiment`), forme `prisme` (`cPrisme`) ; `decorEssai` dessine un nom comme sur une carte (export, étape 63). Même page que les meubles (`MB.genre`).
- Décors, sol et maisons (steve, 2026-12-21) : `"relier"` d'un décor (haies, barrières, murets : formes `"lien": "bras"` / `"coin"`,
  `DECOR_LIENS` de carte.h, `decorJSONDessiner`, `formesTriangles(…, liens)`), jointures herbe / chemin (voir « Sols extérieurs »),
  bâtiments faits seulement dans decors3d.json (`"batiment": true`, `estBatiment`) ; `"seulJSON"` : pas comparé au dessin en C (étape 63). Étape 82 (`essaiDecorsCarte`).
- Textures (demande de steve, 2026-12-14) : `contenu/textures/<nom>.png` (`tools/textures_depart.py`), « texture » / « rep » d'une forme
  (`texForme` / `texFin` de `source/textures.h` autour des formes : meubleFormes, apFormes, construireModele) ; atlas `TEX_ATLAS`
  2048² en cases de 128 (`texTuile`, `texTuilePNG` pour les images des .glb) ; sommet = `VF` 13 flottants (u, v, case en 10-12),
  `VFOS` 21 avec les os ; `CTEX` / `CREP` / `cPointT`, UV en mètres dans cBoite/cTronc/cSphere/cPrisme. Admin : `serveur/textures3d.js`
  (page Textures, `texChamp` / `texBrancher` dans les fiches), `TEX3D` / `apProgramme` / `glbTriangles` de formes3d.js, `/api/admin/textures`.
  « glb » d'un meuble ou décor (`glbAjouter`, decors.h ; bouton « Importer un .glb » de meubles3d.js, `glb_propre` de serveur3d.py).
  Étape 72 du scénario (`tools/glb_essai.py`, posé sur le « NAS » par test_pc.sh).
  « Télécharger pour Blender (.glb) » des 4 éditeurs (demande de steve, 2026-12-15) : `glbExporter` / `glbParties` / `glbTelecharger` de
  formes3d.js (un nœud par forme, matériau par couleur + texture, images dans le .glb) ; relu par le jeu : `tools/essais/telecharge-admin.glb`.
  Animones (steve) : `pourBlender` / `depuisBlender` de gen_animone3d.py (armature + 12 animations ; `/api/admin/modele_blender|modele_glb`),
  fiche `"blender": true` = le .glb importé est gardé par `modele_ecrire` ; relu par le jeu : `tools/essais/animone-blender.glb`.
- Variantes (demande de steve, 2026-12-15) : `"variantes": [{"id", "formes", "glb"}]` d'un meuble (id = un style : noel, asie… ; sans
  variante, le modèle de base teinté) ou d'un décor (nom libre ; chaque case en prend un au hasard, base comprise). Jeu : `varianteDe`,
  `MEUBLE_VARIANTE` (decors.h), `meubleAVariante` / `meubleMesh(sorte, style)` (maison.h) ; admin : liste `mb-var` de meubles3d.js
  (`MB.modeles`, `mbVarAller`), `variantes_propres` de serveur3d.py. Étape 74 du scénario (capture `80-variantes`).
- Studio IA (demande de steve, 2026-12-17 ; onglet de `/admin`) : `serveur/studio3d.js` (prompts pour d'autres IA : `ST_CIBLES`, `stPrompt`, depuis
  `/api/admin/studio` = `studio_liste`) et `serveur/studio3d_idees.js` (décors au hasard : `ST_AMB` x `ST_SORTES` x `ST_PLUS`, `stInventer(graine)`).
  Une nouvelle sorte ou ambiance s'ajoute dans ces tables. Essai : `tools/test_studio.js`. Nouveau .js d'admin : serveur3d.py, admin.html, build.yml et fabriquer.sh.
- Peindre sur les modèles (demande de steve, 2026-12-15) : `serveur/peindre3d.js` (bouton « Peindre sur le modèle » des 4 éditeurs) déplie
  le modèle (`peintDeplier` : une place par face dans une image 256², rangée une fois pour toutes dans `"ilots"` de chaque forme) et peint
  dessus en 3D ; image dans `contenu/peintures/<nom>.png` (« peinture » de la forme). Les îlots d'une forme : `cIlot(k, bornes u, v)` dans
  cBoite/cTronc/cSphere/cPrisme/cTour (rendu.h, contenu.h), `ilot()` de gen_animone3d.py et de formesTriangles : **garder les trois pareils**.
  Grandes cases de 256 dans l'atlas (`texGrandeLibre`, case ≥ 256 dans le shader) ; l'atlas des modèles est `TEX_MODELES` (pas `TEX_ATLAS`,
  la police). Étape 73 du scénario (`tools/peinture_essai.py`).
- Atelier 3D (choix de steve, 2026-12-14 : réécrit pour la 3D, pas une copie de l'atelier 2D) : `http://<nas>:8886/atelier`,
  pages dans `serveur/atelier3d/` (copiées par build.yml), même mot de passe que `/admin`. `/api/admin/atelier/*` de serveur3d.py :
  `lire` / `ecrire` (version lue = garde contre les conflits ; l'ancienne version va dans `donnees/historique/`, 20 par fichier), `index`
  (listes proposées), `carte_nouvelle`, `animone_nouveau` ; `/api/admin/atelier/direct` (`atelier_direct`) : parties, courrier, Maître du jeu
  (météo, événement), codes trésor, tournoi. `formulaire.js` fait un formulaire de n'importe quel JSON (`pageListe`, `pageFichier`, pour « Tous les fichiers JSON ») ;
  ses champs connus sont dans `CHAMPS` (nom `n`, aide `a`, unité `u`, curseur `min`/`max`, `choix`, `paires` « id:n, … », `periode`, `dico` ; `ctx.champs` pour une page,
  ex. `CHAMPS_TOURNOI`) : un nouveau réglage s'y décrit plutôt que d'afficher sa clé ; le JSON brut est plié sous « Avancé » (`avance`, steve 2026-12-20) ;
  onglets à part : `cartes.js` (pinceaux ; vue 3D `carte3d.js` par défaut, demande de steve 2026-12-14, ou vue de dessus),
  `direct.js`. `serveur/formes3d.js` (maths + `formesTriangles`) sert à l'admin et à l'atelier.
  Hauteurs des cartes : `hauteurNiv` (carte.h) = 30 cm par chiffre au-dessus de 1, jusqu'à 9 ; `carte3d.js` a la même formule.
  Éditeur de cartes (steve, 2026-12-14) : `"angle"` (degrés) des décors, maisons, habitants (`DECOR_ANGLE` de decors.h pendant
  `decorPiece`/`mobilier`) ; habitants : `"action"` hasard/trajet/regarde, `"rayon"` (→ `Habitant.zone`), `"trajet"`, `"boucle"`
  (`habitantAgir` de histoire.h), `"cadeau"` / `"cadeauNombre"` ; types et tenue dans `cartes.js` (`HAB_TYPES`, `ficheTenue` → pnj3d.json).
  Un décor dessiné en C est tourné après coup (`cTourner`, rendu.h) ; un objet posé (coffre, obstacle…) avec `Habitant.tourne` est
  dessiné tourné autour de sa case (`DESSIN_AUTOUR`, appliqué par `dessiner()`).
  Collisions à la forme des modèles (steve, 2026-12-14) : pendant `decorPiece` (carteCharger, `COL_NOTE`), cBoite/cTronc/cSphere/cPrisme
  notent l'empreinte au sol de ce qui touche la hauteur du corps (`COLF`, rendu.h ; sphère coupée à `COL_HAUT`) ; la case vaut alors
  `C.bloque = 3` (bloquée pour les habitants, mais le joueur ne bute que contre `COLDEB`/`COLNB` : `physForme`, physique.h). Sans forme
  notée, toute la case bloque. `"traversable"` : sur le modèle (decors3d.json, admin) ou sur l'objet de la carte (atelier) ;
  `colNoterSommets` pour un modèle fait de sommets (.glb).
  Étape 69 du scénario.
- Atelier, repris d'Animone 2D (steve, 2026-12-17) : `serveur/atelier3d/outils.js` (Ctrl+K, récents, Où faire quoi, À faire, Vérifier,
  Historique, Tests, Thème), `monde.js`, `calendrier.js`, `schema.js`, `equilibre.js`, `sons.js` ; serveur : `atelier_tout`, `contenu_verifier`
  (+ `atelier_corriger`), `atelier_afaire`, `atelier_historiques`, `atelier_sons` (`BRUITAGES` / `EMPLACEMENTS_MUSIQUE` = `SONS_NOMS` / `MOM` d'audio.h).
  Chaque page a sa zone (`onglet` de commun.js) ; `#onglet/<id>` choisit la fiche (`pageListe`). Essai : `python3 tools/test_atelier.py`.
- Pages du contenu de l'atelier, celles d'Animone 2D (steve, 2026-12-17) : `serveur/atelier3d/fiches*.js` (objet commun `D2` de fiches.js : `page(nom, fichiers, f)`,
  `listeFiche`, `pageReglages`, `D` = tout le contenu) et `fiches.py` (`f_<quoi>` → `/api/admin/atelier/fiches/<quoi>` ; `_ecrire` garde les champs inconnus de la page :
  un champ facultatif qu'une page gère se déclare dans `GARDER`). Enregistrer une page sans rien changer ne doit rien changer au fichier (tools/test_atelier.py). Les villes pas encore en 3D restent dans les choix (`absente`).
- Partie d'Animone 2D → 3D (steve, 2026-12-17) : `serveur/atelier3d/convertir2d.py` (`convertir`, `FORMES`, `DRAPEAUX`), atelier → Parties (`import2d` de direct.js, `atelier_import2d` de
  serveur3d.py) ; un nouveau champ de la sauvegarde (jeu.h, vie.h…) s'y ajoute. Drapeaux : `MAX_DRAP` 5000, table de hachage (`ajouterDrap`, `drapChange` après un changement direct de `P.drap`). Étape 75, `tools/sauvegarde2d_essai.py`.
- En ligne (zone 1, étape 3) : `source/en_ligne.h` (un fil réseau, `httpRequete` en POST dans plat.h, `httpPost` côté Java) et
  `/api/jeu/*` de serveur3d.py (parties dans `donnees/parties/` sur le NAS, jamais dans le dépôt ; `ANIMONE3D_DONNEES`).
  `sauvegarder()` envoie au NAS quand `EN_LIGNE`. Scénario `tools/test_pc.sh enligne` (faux joueur `tools/faux_joueur.py`, et une
  2e console `ANIMONE3D_TEST=enligne-zoe`). Entre joueurs : `RC` (invitations, échange) et le combat `B.pvp` (1 = on calcule les
  tours avec `pvpTour`, 2 = on rejoue `pvpRejouer` côtés inversés) ; le serveur ne fait que passer `defi`, `combat`, `troc`.
  À deux contre un : `B.coop` (l'allié est le côté 2 : `bMon(2)`, `B.allies`, `ADV(c)` = la cible, `bPos`), `coopTour`,
  proposé par `combatHistoire` (histoire.h) via `enligneProposerCoop`.
- Vie au village (zone 1, étape 4) : `source/vie.h` (inclus après carte_monde.h) : réserve (`P.reserve`, `accueillir()` pour tout nouvel
  Animone), câlins (`V.calin`, A devant l'Animone qui suit), ranch (`C.ranch`, `Mon.ranch`, promeneurs avec `PROM[].res`), pension et
  œufs (`vieCase` à chaque case), ateliers `HB_ATELIER` et filons `HB_FILON`, plats (`platBonus(EP_…)` dans combat.h et la marche),
  compétences, collections ; pages du menu `PG_VIE`… (`vieLignes` / `vieMajPage` / `vieDessinerPage`). Rôle d'un habitant : `role`.
  Étape 61 du scénario.
- Village des Joueurs et domaine (steve, 2026-12-23 : « ferme et village, c'est doublon », « dans le domaine on doit pouvoir tout réaménager ») : un seul domaine par joueur = la carte `ferme` (l'identifiant reste), derrière son portail
  de la rue `village-joueurs` ; cartes : `tools/domaine3d.py` (à relancer après `convertir_cartes.py` ; `"plan"` : un plan plus récent remplace la carte gardée sur le NAS, `cartes_refaites` de serveur3d.py).
  `source/village.h` : terrains (`VQ.t`, vus du NAS par `/api/jeu/quartier*`, `donnees/quartier.json`), portails (`villagePassage`, `portailDe`, `domaineEntrer`), boîtes, jardin `P.jardin` (« <carte>:<id> »), enclos
  (`enclosDe(1)` = les Animones, écran du ranch avec `RVAL = 2` ; `enclosDe(0)` = les animaux de la ferme). `source/domaine.h` (après maison.h) : `"pieces"` de la carte = ce qui bouge d'un bloc (`"deco"` : se range,
  `"sol"` : emporte son sol), tout autre objet = une pièce d'une case ; `domaineCarte` (carteCharger) déplace le JSON avant de construire la carte, donc le reste du jeu n'a rien à savoir ; `P.dom` / `VQ.t[].dom`
  (« domaine » de la sauvegarde, `_domaine_vue`), sols `DOM_SOLS` = `DOMAINE_SOLS` de serveur3d.py ; `domaineMigrer` : les parties d'avant. Un objet ajouté à la carte : un `id` neuf, jamais réutilisé. Présence :
  « ferme#<terrain> » (`domaineOu`). Sans NAS : `VQ.essai` (tests). Étapes 62, 64 et 113 (`domaine_essai.h`), au doigt 129 à 131, et `tools/test_pc.sh enligne` (Zoé au terrain 2, une partie d'avant).
- Maison (zone 1, étape 4) : `source/maison.h` (inclus après village.h) : meubles `P.meubles` (sorte et style tirés de l'id,
  maillage par sorte `meubleMesh`, `mobilier()` de decors.h), sol et murs (`maisonStyleCarte`, appelé par carte.h avant de construire
  le terrain ; `C.mur2`, `C.murMotif`), Décorer (`DEC`, `decorMaj`), vitrines `HB_VITRINE`. En visite : `VQ.visiteT`, et
  `maison` de chaque terrain dans `/api/jeu/quartier`. `mondeEntrer` ne relit pas la carte où l'on est : vider `C.id` d'abord.
  Étape 63 du scénario.
- Mini-jeux (zone 1, étape 4) : `source/minijeux.h` (inclus après maison.h) : bornes `HB_MINIJEU` (role = le jeu) et pupitres
  `HB_CONCOURS` (écrits par `convertir_cartes.py`), `contenu/minijeux.json` ; l'écran du jeu est une toile 2D de 1280 x 720 (`vx`/`vy`)
  par-dessus le monde (`minijeuMaj` / `minijeuDessiner2D`, monde.h) ; deux joueurs : `JI[2]` (`mjEntrees`, 2e manette `MANETTE2`) ;
  les tests jouent par `MJT`. Concours : `/api/jeu/concours_*` de serveur3d.py. Étape 65 du scénario.
- Album et couleurs (zone 1, étape 4) : `source/album.h` (photo prise par `albumApres3D` à la fin de mondeDessiner3D, BMP dans
  `<données>/photos/`) et `source/couleurs.h` (`Mon.teinte` / `lignee`, dessin par `monTeinteRGB` de jeu.h, `couleurs.json`,
  `/api/jeu/couleur_*`). Pas encore d'étape au scénario (steve, 2026-12-13 : un seul test quand tout sera fait).
- Missions et médailles (zone 1, étape 5) : `source/succes.h` (inclus après couleurs.h) : `compter()` / `cptVal()` (noms `CPT_NOMS`
  d'Animone 2D), `missionEvent(MI_…)` appelé là où les choses arrivent (combat.h, peche.h, vie.h, village.h, minijeux.h), tableau
  `HB_MISSIONS` (`missionsMaj` / `missionsDessiner2D`, monde.h), médailles `succesVerifier` et page `PG_SUCCES` ; `missions.json`,
  `succes.json` copiés par `copier_histoire.py`.
- Fêtes, calendrier, raid, tour (zone 1, étape 5) : `source/fetes.h` (`feteMult` / `calMult` dans combat.h, `prixBoutique`,
  `feteRencontre` dans `tirerRencontre`), `source/raid.h` (`HB_RAID`, toile 2D, `B.geant`, `/api/jeu/raid*`), `source/tour.h`
  (`tourGenerer` écrit l'étage au format des cartes 3D, lu par `carteCharger` ; un passage `vx < 0` arrive au départ de la carte).
- Progression et tutoriels (zone 1, étape 5) : `source/progression.h` (`saisonGagner`, titres `titre:<nom>` et `P.titre`
  envoyé dans la présence, Nouvelle partie+ : `ngConfirme` garde la partie dans `NG_ANCIENNE`, `ngReprendre` après le choix du
  compagnon dans `commencer`, `ngBonus` aux niveaux) ; `source/tutos.h` : les tutoriels sont des quêtes (`Quete.tuto`, étapes
  `QO_COMPTEUR` = `cptVal`), chargés par `histoireCharger` ; dorment pendant les autotests sauf `tutoForce`.
- Monde vivant (zone 1, étape 5) : `source/vivant_donnees.h` (après contenu.h : `VIV`, `carStat` dans `calculerStats`) et
  `source/vivant.h` (après tutos.h) : `Mon.car` / `vict` / `nee` / `lieu` / `ami5` / `rub` (clés car, vic, nee, lieu, ami5, rub
  comme Animone 2D), `monArriveTous` chaque seconde, `rubansDrapeau` dans `poserDrap`, `vivantApresCombat`, `carnetDessiner`
  (fiche), `evoBranche` dans `evoCible` (evolution.h), Éveil / Approcher / `styleDebut` / `dresseurSoin` dans combat.h,
  `carteVariante` dans `carteCharger` (variantes converties par `convertir_cartes.py`, hors liste.json), expéditions `PG_EXPED`
  (réserve `ranch = 3`). Le monde partagé : serveur3d.py « le monde vivant partagé » (`donnees/vivant-etat.json`, `vivant_vue` dans la
  présence, `courrier` des parties, `/api/jeu/` courrier_lu, vivant_*, chantier_*, marche_*, tresor_code, legendaire_*, page `/tresor/<code>`) ;
  côté jeu (vivant.h) `EL.vivTxt` / `EL.courTxt` (en_ligne.h) lus par `vsLire` / `courrierMaj`, `rencPoids` / `tauxIci` / `brillantsIci`
  (monde.h, combat.h), fantômes = habitants `HB_DRESSEUR` de rôle « fantome », Légendaire `B.leg` (`legRencontre`, `legFuite`),
  page Aventures `PG_AVENTURES` (marché `PG_MARCHE`, code trésor `PG_TRESOR`, `PG_RELACHER`), petites demandes sans attendre `vivPousser`.
- Duel d'Animones (zone 1, étape 5) : `duel.h`, `route.h`, `duel_ligue.h` sont **recopiés d'Animone 2D** (renommés : `IN.`→`DIN.`,
  `H`→`DH`, `Pose`→`PoseD`, `TYP[x].col`→`typeCol(x)`, `P.nequipe`→`P.n`, `P.nasJeton`→`EL.jeton`…) et tournent sur `source/ecran2d.h`
  (l'API de dessin 2D d'Animone 2D sur une toile de 1280 x 720 : `e2Toile`, `DIN`, `dlgStart`, `listeOuvrir`, `saisieStart`, `toast`,
  `netCall` vers `/api/jeu/cartes/<chemin>`, `sub = SUB_…`). `source/cartes.h` les branche au monde : `cartesMaj` / `cartesDessiner2D`
  (monde.h), joueurs de cartes = habitants `HB_PNJ` de rôle « cartes… », id 90000 + n (`duelPnjAjouter` dans `carteCharger`,
  `duelDresseur` dans `histoireParler`). En ligne : genres `G_DUEL` / `G_TROC_CARTES` des invitations (en_ligne.h) et `_cartes_api`
  de serveur3d.py (cartes/combat/<id>, cartes/troc/<id> comme Animone 2D) ; tournoi scellé, draft et classements : `CARTES_NAS`
  (recopiés du serveur d'Animone 2D avec des raccords : `session`, `_parties`, `_c_courrier` ; `donnees/tournoi/` sur le NAS). Sauvegarde : `cartesDuel`, `deckDuel`, `decksDuel` et `vivant`
  (vie.h). Images : `contenu/duel/`.
- Boutiques (zone 1, étape 5) : `source/boutiques.h` (après cartes.h) : Boutique des Exploits (habitant rôle « exploits », payée en
  Jetons d'Exploit : `jetonsGagner` aux missions, au raid, aux gardiens de la tour ; macros `BTQ_J…` déclarées en tête de succes.h) et
  marchand ambulant (rôle « ambulant », une carte par jour) ; posés par `boutiquesPlacer` dans `carteCharger` ; prix et monnaie de la
  page Boutique par `btqPrix` / `btqJeton` (menus.h). `boutiques.json` copié en entier par `copier_histoire.py`.
- Boîte noire et santé (comme Animone 2D) : `source/sante.h` (après boutiques.h) : `santeInit` / `santeApresSynchro` / `santeImage`
  (main.c), plantage → `<données>/plantage.txt` (signaux sur PC/Android, `__libnx_exception_handler` sur Switch : « jeu+0x… » à lire
  avec addr2line sur l'elf de la même Release), envoyé au lancement suivant ; bilans toutes les 5 min. NAS : `/api/jeu/sante_rapport`,
  `sante_plantage` (sans partie), `donnees/sante.json`, lu par `/api/admin/sante`. `ANIMONE_PLANTER=<n>` : un vrai plantage (essais).
- Mise à jour du jeu (comme Animone 2D) : `source/maj.h` (après sante.h) : `majVerifier` après la synchro demande `/api/maj` au NAS,
  l'écran titre propose (`majTitreMaj` / `majTitreDessiner`, ecrans.h) ; Switch : `/jeu/animone3d.nro` remplace le .nro (argv[0]) puis
  `envSetNextLoad` ; Android : `Animone3DActivity.majApk` + `MajFichiers` (installeur, manifeste par `android/preparer.py`). NAS : `maj_jeux`
  (serveur3d.py) garde le .nro et l'APK de la dernière Release dans `donnees/mises-a-jour/` (l'APK arrive après : nouvel essai 15 min plus tard).
- Sons et musiques (comme Animone 2D) : `source/audio.h` est **recopié d'Animone 2D** (synthétiseur, `sfx_*`, `setSong`, fichiers
  `sons/`, `sons/cris/`, `musiques/` de l'atelier, `jeu.json` → `musiques`, copiés par `copier_histoire.py` ; seuls changements :
  `lireContenu`/`lireJSON`, `V` → `AV`, sans la voix du talkie-walkie `VOIX`). `source/audio3d.h` : musique de la carte (`toWorldSong`, champ `musique` des cartes écrit
  par `convertir_cartes.py`), vibrations (`vibrer`). `source/sons3d.h` (le dernier inclus) branche les sons sans toucher à chaque
  écran : `sonsInterface` (touches dans un menu ouvert, `uiOuverte`), `sonsApres` (porte, musique, combat, victoire, pas, herbes),
  `combatSon` (événements du combat), `sonDrapeau` (appelé par `poserDrap` : quête, médaille, coffre, objet). Volumes, pas et
  vibrations dans les options (`options.json`). Les écrans recopiés d'Animone 2D (Duel, `ecran2d.h`) jouent leurs sons eux-mêmes.
- Musiques et ambiances par lieu, saison, heure et temps (steve, 2026-12-23 ; style cosy) : réglages `contenu/sons3d.json` (atelier → Ambiances et musiques, `serveur/atelier3d/ambiances.js` : `AMBI.va` = `regleVa`
  de `source/ambiance3d.h`, **garder les deux pareils**). `lieux` et `musiques` : la première règle qui va ; `ambiances` : toutes celles qui vont. Une musique passe dans cet ordre : celle de la carte, jeu.json → `musiques`, sons3d.json, le synthétiseur.
  `source/bruits.h` : `BRUIT("<nom>", ancien_sfx())` pour un son (fiche dans `bruits` + `contenu/sons/<nom>.ogg` ; `sons/perso/<nom>` de l'atelier passe avant), `bruitPlace` (volume, gauche / droite), `boucleRegler` ; `musiqueMoment("<clé>", …)` pour la
  musique d'un jeu (clé dans `moments` et `MOM` de la page). audio.h n'est donc plus une copie telle quelle d'Animone 2D : sortie en stéréo, fondu entre deux musiques, reprise (`REPRISE`). Dort pendant les tests sauf `AMB.force` ; jamais `rand()` : `natAlea()`.
  Sons de départ : `tools/sons3d/` (`musiques.cx.js`, `bruits.cx.js` en chirp, `fabriquer.sh`, `niveaux.py`). Une musique ou un son nouveau du jeu : son nom dans `musiquesDuJeu` ou `bruits`. Étape 103 (`ambiance_essai.h`).
- Jouer ensemble (comme multi.h d'Animone 2D) : `source/multi.h` (après maj.h) : réglages `MU` reçus avec la présence (`EL.multi`,
  `multi` de serveur3d.py, `donnees/multijoueur/reglages.json`), arrivées (`multiArrivees`, ids `EL.vTousId`), rejoindre un ami
  (« Qui joue ? » → `/api/jeu/rejoindre`), renfort (`B.rf`, `B_RENFORT`, `renfortTour` dans `tour()`, `/api/jeu/renfort_liste|renfort_appel`,
  cadeau par courrier), à deux sur la même console (`DUO`, `duoMon` hors de l'équipe, rangé dans la réserve à la sauvegarde ; 2e manette
  `MANETTE2` ou I J K L + O ; combat `B.duo` = `B.coop` sans réseau : `coopTour`, `B_DUO`, `duoApresKO`). Page `PG_DUO` (menu « Jouer à deux »).
- Pas de talkie-walkie (retiré, demande de steve 2026-12-15) : ni vocal.h, ni `/api/jeu/vocal_*`, ni micro Android ;
  `copier_histoire.py` (`sans_talkie`) enlève son tutoriel et ses lignes du guide. Ne pas le recopier d'Animone 2D.
- Rendu sur la télé (steve, 2026-12-15) : `platFenetre` (plat.h) ouvre en 1920 x 1080 si la Switch est au dock au lancement
  (le SDL de la Switch ne change la taille qu'à la pose / au retrait du dock) ; lissage MSAA `LISSAGE` (4, 2, 0 ; « lissage » de
  options.json lu avant la fenêtre, `OPT_LISSAGE`, au prochain lancement ; `ANIMONE3D_LISSAGE`), repli sans lissage si refusé
  (`LISSAGE_OBTENU`) ; `TEX_MODELES` en GL_LINEAR (le shader ne lit qu'entre les centres des pixels de la case). Étape 4 du scénario.
- Options en plus (comme Animone 2D) : `OPT.rapide` (combat.h double `dt`), `OPT.grand` → `UI_GRAND`, `GAUCHER_OPT` → `GAUCHER`
  (entrees.h, bouton A de monde.h), guide du joueur `PG_GUIDE` (`guideCharger`, `contenu/guide.json` copié par `copier_histoire.py`).
  Touches de la manette : `touches[ACT_…]` / `BT_…` (entrees.h : `entreesBouton`, `btTenu` ; `padLab` d'ecran2d.h), page `PG_TOUCHES`,
  et adresse du NAS `PG_NAS` (`<données>/serveur.txt`) dans `source/options3d.h` (après ecran2d.h : la saisie `SAI`).
  Combat en duo contre deux dresseurs (`duo` d'un dresseur, copié par `convertir_cartes.py`) : `combatEnDuo` (multi.h) = `B.coop`/`B.duo`
  avec mon 2e Animone (`B.duoEquipe`), et `B.foeDouble` : le dresseur attaque deux fois par tour (`coopTour`).
- Menus en jeu (steve, 2026-12-14 : « reprend l'interface des menus d'Animone 2D ») : `source/menus2d.h` (après options3d.h) dessine
  sur la toile d'ecran2d.h le menu d'Animone 2D (barre `MENU_BARRE` + tiroir `menuOngletListe`, MN.sel = une ligne de `menuListe`),
  et les pièces communes des pages (`cadre`, `ligneListe`, `listeZone`, `dxEcart`, `monDetail`) ; la logique reste dans menus.h.
  Sac : poches `SAC_CATS` (`sacCat`, `sacCatDe`, `sacOngletsMaj` ; MN.sel reste la ligne du sac), capture `32b-sac-soins`.
  `ecran2d.h` a le thème (`theme.json`) et l'habillage pixel art (`duel/habillage-ui.png`) d'Animone 2D, copiés par `copier_histoire.py`.
  PG_VIE n'est plus une page : `menuDepuisVie` renvoie au menu ; Saison et Titres : L/R depuis Succès ; NG+ dans les options.
- Icônes et menus cosy (steve, 2026-12-23 : « refonte des menus et des icônes, voir l'icône des objets dans les sacs et les menus ») : `contenu/icones/<id>.png` (128², un par objet ; `ui-<nom>` : menus,
  `type-<type>` : le repli), recettes `contenu/icones3d.json` (forme, couleurs, petit signe, visage), dessinées en SVG par `serveur/icones3d.js` (`IC_FORMES`, `IC_NOMS`, `icDeviner`). **Après avoir ajouté des objets :
  `node tools/icones_objets.js`** (ne dessine que ce qui manque ; `tout` refait, `planche <png>` pour regarder ; un dessin choisi à la main va dans `OBJETS` de ce script). Un meuble n'a pas d'image : son modèle 3D (`meubleIconeRendre`, maison.h).
  Jeu : `source/icones.h` (après jeu.h) : `iconeObjet(id, …)` (écran), `objIco` / `uiNom` (toile d'ecran2d.h) ; une page nouvelle : `ligneIco(id)` (« ui:<nom> » : icône de menu) ou `ligneEsp(esp)` juste avant `ligneListe` (sinon l'objet
  est cherché dans le texte de la ligne), `pageObjet` / `pageBesoins` / `pageLigneIco` dans le panneau, sa couleur dans `pageCoul`. `sacAjouter` montre l'objet reçu (`objetRecu`, `RECUS_OFF` pour se taire).
  Sac = grille `SAC_COLS` x `SAC_RANGS` (les flèches bougent dans la grille, L / R changent de poche, `sacHaut` = le premier **rang**). Thème : `"style"` cosy (défaut) ou pixel (l'habillage d'Animone 2D) dans theme.json, qui est
  maintenant propre à la 3D. Admin et atelier → Icônes : `serveur/page_icones3d.js`. Étape 101 (captures 101a, 101b), au doigt 107 à 109. Regarder toutes les pages : `ANIMONE3D_MENUS=<dossier>`
  (`ANIMONE3D_VOIR="sac;boutique"`, `ANIMONE3D_DOIGT=1` ; une page nouvelle s'ajoute dans `menusEcrire`, ecrans.h). Scénario en morceaux : `ANIMONE3D_ETAPE=<n> ANIMONE3D_JUSQUA=<n>`.
- Petits objets sur les meubles (steve, 2026-12-21) : `"petit": true` et `"dessus"` (plateau : haut, centre, place, places) dans
  meubles3d.json ; maison.h : `meublePetit`, `meubleDessus`, `petitRepere`, `meublesDessinerListe`, `decorAction` (DA_DESSUS, DA_PLEIN…),
  main vide `DEC.vide`. Objets propres à la 3D : `"seul3d": true` (objets.json ; `copier_histoire.py` les garde, `convertir_cartes.py`
  les met en vente chez Capucine). Étape 63 du scénario (capture `71e-petits-objets`).
- Agrandir et aménager la maison (steve, 2026-12-23, idées 11 à 15 ; cosy et chibi) : `source/maison_plus.h` (avant boutiques.h) + `contenu/maison3d.json` (atelier → Maison, `serveur/atelier3d/maison.js`) :
  travaux (`P.travaux`, drapeaux `maison-<id>`, portes ajoutées par `maison3dCarte` dans `carteCharger`), ensembles (`MAISON_BONUS[EP_…]` dans `platBonus`), note et paliers (drapeaux `deco:<id>`), visites (`_visites_api` de
  serveur3d.py, `donnees/visites.json`), page `PG_MAISON`. Une pièce de plus = une carte `ma-maison-…` + un agrandissement + `MULTI_CARTES_JAMAIS`. `Meuble.r` = le tour choisi (`meubleTour`) ; champs de meubles3d.json : `plat` (on marche dessus),
  `relier` (clôture, haie), `jardin` (rangé d'abord dehors). Un style de meuble de plus : `STYLES_MEUBLE` / `TEINTES` (maison.h), `MEUB_STYLES` (serveur3d.py), `MB_TEINTES` (meubles3d.js), `STYLES_MEUBLES` (maison.js).
  Objets de Fantine : `"marchand": "Fantine"` (objets.json). Domaine d'un voisin : `domaineEntrer` (son portail ou son panneau), `fermeVisite()` / `fermeVue()` (village.h ; dessiner ou regarder la ferme passe par `fermeVue()`, jamais `P.ferme`), `_ferme_vue` de serveur3d.py. Un atelier (cuisinière, établi) est toujours droit : `meubleAngle`, pareil dans `dosAuMur` de carte3d.js. Étape 100.
- Apparence du héros (demande de steve, 2026-12-14 ; comme « Mon apparence » d'Animone 2D) : `source/apparence.h` (après carte.h :
  `contenu/apparence3d.json`, `P.look` = une pièce et une couleur par partie `AP_*`, `persoConstruire` / `joueurMaillage`, `lookTexte` dans
  la sauvegarde « apparence » et la présence « look », `apMaillageDe` pour les autres joueurs ; tenues fermées : drapeau « tenue:<id> »
  par `apTenueDonner` (médailles, couture de vie.h) ou achat) et `source/garde_robe.h` (après menus2d.h : page `PG_APPARENCE`, menu
  `MN_APPARENCE`). Admin → Modèles 3D → Personnages : `serveur/personnages3d.js`, `/api/admin/apparence*`. Étape 66 du scénario.
- Apparence des habitants (demande de steve, 2026-12-14) : atelier → Habitants (`serveur/atelier3d/habitants.js`, `/api/admin/atelier/habitants`),
  `contenu/pnj3d.json` (`habitants` : "<carte>:<id>", `noms` : "<nom>" -> texte de `lookTexte`) ; `pnjApparence` / `pnjSiNomme` (apparence.h)
  donnent à `Habitant.corps` + `Habitant.jambe` le dessin du héros (`dessinerPersoJ`). Étape 68 du scénario.
  Chacun sa tête (steve, 2026-12-24 : pas deux PNJ pareils, peaux claires, genre d'après le prénom) : `tools/habitants3d.py` écrit pnj3d.json (`auto` = les clés qu'il a données ; `MAIN` à la main, `METIERS`, `FILLES` / `GARCONS`).
  **Après avoir ajouté un habitant ou une carte : `python3 tools/habitants3d.py`** (il ne complète que ceux qui n'ont rien ; `verifier` : oublis et doubles). « noms » accepte « <nom>@<carte> » (`pnjSiNomme` : « Champion des cartes »).
  Pièces des métiers : `tools/personnages3d_metiers.py`.
  Corps de base et visage (steve, 2026-12-14) : parties `AP_VISAGE`, `AP_YEUX`, `AP_NEZ`, `AP_JOUES` (jeu.h, juste après la peau) ; le corps commun
  = la pièce de partie « corps » d'apparence3d.json (`AP_CORPS`, couleurs « haut » / « peau ») ; sans pièce « visage », l'ancienne tête (`AP_AVEC_VISAGE`).
  `habFormes(AP, l)` de habitants.js fait le même dessin (sert aussi à carte3d.js). Étape 70 du scénario.
  Barbe (steve, 2026-12-21) : partie `AP_BARBE` (« barbe », après les cheveux ; sans couleur, celle des cheveux), aussi dans `AP_PARTIES` (serveur3d.py),
  `HAB_PARTIES` (habitants.js), `PJ_NOMS` (personnages3d.js) : une nouvelle partie s'ajoute dans ces quatre listes. « Comment avoir » une pièce
  (de base / à gagner / en vente) : `pjAcces` / `pjAccesChamps` de personnages3d.js, `apparence_acces` de serveur3d.py. Étape 81 du scénario.
  Taille (steve, 2026-12-14) : `Look.taille` (%, 0 = 100 ; `taille:NN` dans `lookTexte`, `lookEchelle`), ligne `GR_TAILLE` de garde_robe.h,
  `habTailleChamp` (habitants.js, aussi dans « Sa tenue » de cartes.js). Bras qui bougent : `PersoM` (c, j, b[2], e) fait par `persoConstruire`
  (`apSurBras` : clé `bras` ou la place), dessiné par `dessinerPersoM` ; toujours passer par `PersoM` pour un personnage. Étape 71 du scénario.
  Squelette (steve, 2026-12-22 : « plus d'articulations ») : `PersoM` = un seul maillage à 15 os (`OSP_*`, apparence.h) ; `apPoids` donne les os d'un sommet d'après
  sa place (`apZone` : tête, bras, jambe, tronc), donc une pièce n'a rien à écrire pour plier ; `persoPose` = marche, course, repos (respiration, regard, paupières),
  assis (`PERSO_ASSIS`, monture). Proportions `PM_*` = `habMorpho` de habitants.js (garder pareils). `apArrondir` : normales lissées ; couleur « teinte-vive », forme « tour » (profil).
  Modèles tout prêts (3 filles, 3 garçons) : `"modeles"` d'apparence3d.json (`apModele`, ligne `GR_MODELE` de Mon apparence, boutons des Habitants et de « Sa tenue »).
  Toutes les pièces : `python3 tools/personnages3d.py` (une fonction `@piece` par pièce ; la garde-robe de départ dans `tools/personnages3d_base.py`, refaite au même niveau,
  steve, 2026-12-22 : « ce niveau de détails, mais en adaptable »). Une pièce redessinée garde sa place, son nom et « comment l'avoir » ; l'empreinte de son ancien dessin va dans
  `"avant"` d'apparence3d.json : `redessiner_pieces` (serveur3d.py) la remplace sur le NAS si personne ne l'y a changée. `"couvre"` (une hauteur) : un chapeau rentre les cheveux
  au-dessus (`apCouvrir`), un haut rentre la taille du bas (`apCouvrirBas`) ; pareil dans `habCouvrir` de habitants.js. `PersoM.loin` = le maillage vu à plus de `PERSO_LOIN` m, `PersoM.fond` = au-delà de `PERSO_FOND` m
  (`AP_LOIN`, moitié moins de triangles : budget des cartes). Habitants ajoutés par le jeu : leur tenue par défaut dans `pnjSiNomme(h, tenue)`. Étape 84 du scénario. Pour regarder :
  `ANIMONE3D_PERSOS=<dossier>` (face, dos, marche, course, assis ; `ANIMONE3D_PERSO=<apparence>;<apparence>…` en ajoute, `ANIMONE3D_PERSO_SEUL=1` sans les modèles, `T_LOIN=1` vus de loin, `2` au fond). Étape 83 du scénario.
  Gestes (steve, 2026-12-22 : « donne aux PNJ les mêmes mouvements pour leurs actions ») : `GE_*` / `GST_*` / `gestePose` (`source/poses.h`), les mêmes pour le héros et les habitants ;
  `persoGeste(m, geste, durée)` = une fois (0 : sa durée à lui, `GESTES`), `persoTenir(m, geste)` = tant qu'on le redemande à chaque image. Qui fait quoi : `source/gestes.h` (`gestesMaj` à chaque image,
  d'après la réplique affichée : « Nom : … », « Tu reçois… » ; `gestesDebut` quand on parle à quelqu'un). Une nouvelle action d'habitant ou du héros y ajoute son geste.
  `ANIMONE3D_GESTES=1` avec `ANIMONE3D_PERSOS` montre tous les gestes et tous les visages. Étape 85 du scénario.
  Tenues de saison (steve, 2026-12-22) : `"saisons"` d'apparence3d.json (`{id: {nom, du, au, etat, remise, texte}}`, dates « MM-JJ ») et, sur une pièce, `"saison"` (en vente
  seulement entre ses dates : `apEnVente`, toujours passer par lui pour vendre une pièce) et `"conseil"` (couleur à l'essayage) ; dessins `tools/personnages3d_saisons.py` ;
  `source/tenues.h` (après garde_robe.h) : ligne `TENUES_LIGNE` des boutiques, page `PG_TENUES` ; admin : `pjSaisons` de personnages3d.js, `/api/admin/apparence_saisons`. Étape 86.
- Visages, gestes, photo (steve, 2026-12-22) : expressions `EX_*` / `visageDe` (poses.h : sourcils, yeux, bouche ; os `OSP_YEUX`, `OSP_BOUCHE`, `OSP_SOURCIL`), bouches et yeux de
  remplacement, larmes, `portraitDessiner` et `exprDuTexte` (visage.h). Une réplique choisit son expression par une étiquette (« [colere] … », clés `EX_CLE`), sinon par ses mots ;
  `source/voix.h` : portrait de celui qui parle (`dialogueDessiner`, appelé par `boiteDialogue`) et visages en combat (`combatVisages`, appelé par `combatSon`).
  `source/emotes.h` : la roue des gestes (`IN.geste` : ZL, clic du stick gauche, G, bouton au visage ; `ACT_GESTE`), « geste » de la présence (`joueurEnLigne`, en_ligne.h).
  `source/reactions.h` + `contenu/reactions.json` : les habitants tout près disent un mot et répondent aux gestes ; dort pendant les tests sauf `RE.force`.
  `source/mode_photo.h` (`PHO`, `PL_*`) : filtres `PF_*` (`FSPHOTO`), cadres `PC_*` (`photoCadre`), zone 16:9 `photoZone` (album.h). Pêche : gestes `GE_LANCE_LIGNE`…`GE_RATE`,
  canne `peCanne`, `PE_SORT` (l'Animone bondit avant le combat). Étapes 89 à 92, captures 98u-98v.
- Brouillon et publication (steve, 2026-12-21 : « je dois valider les modifications pour que ça déclenche une update aux joueurs ») :
  serveur3d.py « le brouillon et la publication » : `RACINE` = le brouillon (atelier, admin), `publie_dossier()` = `donnees/contenu-publie/`
  = ce que reçoivent les joueurs (`racine_joueur(ip)` : une console « aperçu » reçoit le brouillon ; une session d'admin aussi).
  `publier`, `brouillon_annuler`, `brouillon_diff`, `publier_release` (une Release publie ses fichiers). Un nouvel endroit qui sert du
  contenu aux joueurs passe par `racine_joueur`. Tableau de bord `tableau_direct`, programme du Maître du jeu (`mj_programme_boucle`),
  assistant de contenu (`assistant_api`, `serveur/atelier3d/assistant.js`). Les pages de l'admin s'ouvrent aussi dans l'atelier
  (`pageAdmin`, admin.html `?seul=1`). Essai : `tools/test_admin_plus.py`. Tout `serveur/*.js` est copié par build.yml et fabriquer.sh.
- Photos du village (album.h : `albumPartager`, `ALV`, panneau `HB_PHOTOS` posé par `albumPanneauPlacer`), `_photos_api` de serveur3d.py.
  Village qui grandit : `contenu/chantiers3d.json` (lieu et `fini` de chaque chantier de vivant.json, qui reste la copie d'Animone 2D),
  `HB_CHANTIER`, `chantier3dCarte` (appelé par carteCharger), « chantier » de `vivant_vue`. Animone en liberté : `source/compagnon.h`
  (`compagnonMaj` dans monde.h ; dort pendant les tests sauf `CP.force`) ; `arbusteCueillir` (histoire.h) sert au joueur et à lui.
- Tests GitHub (steve, 2026-12-13) : `tests.yml` ne tourne plus sur les PR, et on ne fusionne plus sur `main` tant que la
  zone 1 n'est pas refaite à l'identique d'Animone 2D (chaque fusion = compilation + Release).
- Zoom libre (steve, 2026-12-20) : `CAMERA.voulu` (2,5 à 14 m, camera.h), `IN.zoomPlus` (molette, pincement : `DOIGTS[].pince`) et
  `IN.zoomTenu` (+ / -, stick droit vertical, boutons tactiles `zoomBoutons` de monde.h) ; seulement `enPromenade()`. Un cran (R) remet `voulu`.
  Un coffre ouvert disparaît après son texte (`H.coffre` / `H.coffreT`, histoire.h). Étapes 23 et 56 du scénario.
- Au doigt (steve, 2026-12-22) : `source/tactile.h` (après multi.h) : `tacBoutons` = les boutons de chaque page du menu, `tacAgir`, `tacBoutonSeul` (pages où seul le
  bouton agit), balayer `IN.balaye`, glisser `glisseLignes` (entrees.h). **Toute action d'une page faite avec A, Y, L / R ou gauche / droite doit avoir son bouton dans
  `tacBoutons`** (ou un `vBouton` / `touche` sur les écrans hors menu) et une étape dans `autotestTactile` (`attBouton`, `attBalaye`, `attGlisse` ; captures 98).
- Animopédia en 3D et test de fluidité (steve, 2026-12-22) : `source/apercu3d.h` (après garde_robe.h ; `dexApercu` = le panneau de l'Animopédia, page `PG_APERCU`,
  `apercuEntrees` prend le stick droit et le doigt avant la caméra du monde, `apercuDebut` / `apercuFin` = une scène 3D dans un rectangle de la toile ; une nouvelle animation
  reçoit son nom français dans `apercuAnimNom`) et `source/fluidite.h` (page `PG_FLUIDITE`, option `OPT_FLUIDITE` : `fluMesurer`, limites par genre `FLU_LIM`,
  bilan `<données>/fluidite.txt`). Étape 87 du scénario (captures 87a à 87g).
- Sauvages visibles (steve, 2026-12-22) : `source/sauvages.h` (`SVG`, tirés par `tirerRencontre`, un à la fois) : habitat d'après le squelette (`habitatDe` ; `"habitat"` de la fiche :
  sol, eau, arbre, nuit, gardé par modeles.py), arbres = `C.cime` (hauteur vraie du décor), « ! » puis fuite (`SV_*`), toucher = combat (`sauvageAttaquer`, `sauvageRarete` : le même brillant /
  couleur / variante). Sur une carte à rencontres ils remplacent les `promeneurs` ; au village, A défie un promeneur (`promeneurParler`). Dorment pendant les tests sauf `SVG.force`. Étape 93.
  `source/allures.h` : le déplacement du corps par squelette (vol, bonds, ondulation), pour celui qui suit, les promeneurs et les sauvages ; celui qui suit : `suiveurVisible` (aussi à dos de monture et sur l'eau).
- Nature qui vit (steve, 2026-12-22 ; style cosy et chibi) : `source/nature.h` (inclus par carte.h : vent, touffes, eau `PEAU`, flaques, traces, nuages, collines, brouillard) et
  `source/vie_nature.h` (avant multi.h : oiseaux, papillons, poissons, reflet `natureMiroir`, qualité automatique) ; réglages `contenu/nature3d.json` (`natN` / `natOui` / `natTuile`), page atelier → Nature
  (`NATURE_PARTIES` de `serveur/atelier3d/nature.js` : un nouveau réglage s'y décrit). La souplesse d'un sommet est rangée avec sa lumière (`aC.a = lumière + 2 * floor(souplesse * 50)`, `natureSommet`, lue par VS3D) ;
  d'après le nom du décor (`vent.souples`) ou son champ `"souple"`. Carte : `"vent"` (0-3), `"brouillard"` (0,2-4). Options `OPT_VENT`, `OPT_NATURE`, `OPT_BRUME`. Jamais `rand()` ici : `natAlea()`. Étape 96.
- Sols extérieurs (steve, 2026-12-23 ; style cosy et chibi) : `contenu/sols3d.json` (chaque sol : ses `lettres` dans les cartes, `texture`, `metres` (entier : une image couvre n x n cases), `couleur` (vide = celle de l'image),
  `niveau` = le plus haut déborde sur l'autre, 11 et plus retombe aussi sur les talus, 0 = bord net ; `bords`, `talus`), `source/sols.h` (inclus par carte.h : `solT`, `solCarre`, `solJointures`, `solTalus`) et `SOLS3D` de
  `serveur/atelier3d/sols.js` pour carte3d.js : **garder les deux pareils**. Atlas à part `SOLA` / `uSols` (49 cases de 256, vidé quand il est presque plein ; code de case >= `SOL_CASE` dans FS3D). Images `contenu/textures/terrain-<nom>.png` (256²),
  dessinées par `python3 tools/textures_sols.py` (`planche <png>` pour regarder). Atelier → Sols extérieurs. Un nouveau sol : une image, une entrée dans sols3d.json. Étape 106.
- Variantes rares (steve, 2026-12-22) : `contenu/variantes_rares.json`, `source/variantes.h`, `Mon.variante` (« va » en JSON et dans la présence) ; couleurs = `uCouleur` du shader à squelette, accessoire posé sur
  `Modele.coiffe` (modele.h). **Dessiner un Animone qui appartient à quelqu'un avec `dessinerMon`** (jeu.h), pas `dessinerEspece`.
- Ombres et lumières (steve, 2026-12-22, idées 3 et 4 ; style cosy et chibi) : `source/eclairage.h` (inclus par carte.h), réglages `contenu/eclairage.json` (`EC`), page « Ombres et lumières »
  (`serveur/lumieres3d.js`, admin et atelier ; **mêmes calculs que le jeu** : `soleilDirection`, `allumeHeure`, `lumNoter`, FS3D : garder pareils), « eclairage » d'une carte (%), habitant « Lumière ».
  Ombres : `ombresPreparer` (carte du décor gardée tant que `EG.cle` ne change pas ; ce qui bouge est retenu par `ombreNoter` dans `dessiner` / `dessinerOs` et redessiné vu du soleil à l'image suivante).
  Un maillage refait sur place (façade) doit faire `EG.refaits++`. Lumières : pendant `lumDebut` … `lumFin`, le hook `LUMN` des formes de base note tout « lum » >= 0,5 (`LUMI`) et renvoie un « lumineux » **négatif** =
  s'allume le soir (−seuil, lu par FS3D) ; toute nouvelle façon de construire une forme lumineuse passe par `LUMN`. Meubles posés : `meubleLumiere` (maison.h, `LUMP`). `eclairagePreparer` avant `ciel` / `scene3D`,
  `halosDessiner` après. Options `OPT_OMBRES` / `OPT_LUMIERES`. Étape 94 du scénario.
- Bâtiments, intérieurs, meubles animés (steve, 2026-12-22, idées 5 à 7 ; style cosy et chibi) : modèles écrits par `tools/batiments3d.py` et `tools/meubles3d.py` (textures : `tools/textures_maisons.py`) ;
  `tools/modeles_ecrire.py` note dans `"avant"` l'empreinte de l'ancien dessin (`modele_empreinte`, serveur3d.py ; `redessiner_modeles` ne remplace sur le NAS que ce que personne n'a changé). `"seulJSON"` : plus de dessin en C comparé.
  `source/anime3d.h` : champs d'une forme `anim` (ouvre, coulisse, tourne, balance, heures, minutes, flamme, fumee, etincelles), `pivot`, `axe`, `angle`, `vitesse`, `rayon`. Un nouveau mouvement s'ajoute dans `AN_NOMS`,
  `ANIMS` (serveur3d.py), `MB_ANIMS` (meubles3d.js) et `animPoint` (formes3d.js, l'aperçu). `role: "toit"` sur chaque forme du toit, `guirlande` d'un bâtiment = ses bords de toit `[x1,y1,z1,x2,y2,z2]` (neige et guirlandes des saisons).
  `source/interieurs.h` + `contenu/interieurs3d.json` : sols, tapis, murs, fenêtres (`murPoser`), enseignes (`enseigneDe`, pareil dans carte3d.js : garder pareils) ; atelier → Intérieurs (`interieurs.js`, `CHAMPS_INTERIEURS`).
  Regarder un modèle : `ANIMONE3D_MODELES` / `ANIMONE3D_VOIR` (README). Étape 97.
  Petits détails des bâtiments (moins de 20 cm) : `DETAILS` (decors.h) les range dans `C.details`, dessinés à moins de `DETAIL_LOIN` m.
- Décor de saison (steve, 2026-12-22) : `contenu/saisons3d.json` (liste par priorité : chaque morceau — sol, neige, feuillage, parterre, guirlandes, particules — vient de la première saison
  ouverte qui le donne) et `source/saisons3d.h` (inclus par carte.h après decors.h) : tout se fait sur les triangles déjà construits, à la lecture de la carte (`saisonDecor`, `saisonBatiment`,
  `saisonTerrain`), aucun modèle n'est changé. `saisonNeigeAu(x, y)` = il y a de la neige sur la case. Fiche d'un bâtiment : `"guirlande": [x1, y, z1, x2, z2]` (ou une liste) = où l'accrocher, sinon le bord
  du toit est cherché. Carte : `"saison"` (« non » ou un id) ; un décor de la carte avec `"saison"` n'est là que pendant elle. Option `SAISON_OPT` / `OPT_SAISON`. Dort pendant les tests sauf `SD.force`.
  Fêtes (steve, 2026-12-23 : Halloween, Pâques, Nouvel An) : guirlandes `citrouilles` / `oeufs` / `etoiles` (`sdAccrocher` = `SAI.pendus`), `"facades"` = petits décors de decors3d.json de chaque côté de la porte et sur le
  faîte de chaque bâtiment (`sdFacade` = `SAI.facade`), `"feux"` = feux d'artifice la nuit (`saisonFeux`), `"paques": [-10, 1]` = jours autour du dimanche de Pâques (`paquesJour` de carte.h = `SAI.paques`) à la place de du / au.
  Atelier : `serveur/atelier3d/saisons.js` (`SAI` refait les mêmes calculs pour carte3d.js : **garder les deux pareils** ; la page `PAGES.saisons`). Étape 95 du scénario.
- Craft et cuisine (steve, 2026-12-23, idées 6 à 10 ; style cosy et chibi) : réglages `contenu/craft3d.json` (atelier → Craft et cuisine, `CRAFT_PARTIES` de `serveur/atelier3d/craft.js` : un nouveau réglage s'y décrit) ;
  contenu de départ `tools/craft3d.py` (objets et recettes `"seul3d"`, gardés par `copier_histoire.py` ; modèles `recolte-…`, `outil-…`, `tableau-commandes` ; à relancer : il n'ajoute que ce qui manque).
  `source/outils.h` (inclus par vie.h) : `outilNiveau(id)` / `outilVal(id, réglage, défaut)` (hache, pioche, arrosoir, canne ; `P.outil`), améliorations = recettes ajoutées à `REC` (`Recette.outil`), `recetteConnue` (drapeaux
  `plan:<id>` pour l'établi et la couture, `recette:<id>` pour la cuisine), `planDonner(id)` pour en donner une, marmite `MX` (ligne `MEL`), carnet `V.carnet` (`MN_RECETTES`). `source/recolte.h` (`RCO`) : points tirés du nom de la carte
  (jamais du jour ni de la place du héros : leur case est leur nom dans `P.recolte`), dort pendant les tests sauf `RCO.force` ; habitant `"recolte": "<sorte>"` = `HB_RECOLTE`. `source/commandes.h` : `HB_COMMANDES`, page `PG_COMMANDES`, `P.cmd`,
  sauvegarde du craft. Étape 98 (captures 99o, 99p), au doigt 98w à 98y.
- La ferme (steve, 2026-12-23, idées 1 à 5 ; style cosy et chibi) : `source/ferme_donnees.h` (avant village.h : `FE` = `contenu/ferme3d.json`, rôles des aidants `RA_*`, `labourer`, `arrosoirNiveau`) et `source/ferme.h`
  (après apercu3d.h ; dans le domaine du joueur, voir « Village des Joueurs et domaine » : aidants, verger, ruches, animaux, concours, page `PG_FERME` et ses modes `FP_*`) ; les parcelles restent dans village.h (`P.jardin` : `q` 2 dorée / 3 géante, `nuis` ; `P.laboure`). Carte « ferme » (objets
  `"ferme": "<rôle>"`, `HB_FERME`), reliée au ranch en jeu par `fermeAcces`. Le temps d'absence : `fermeAbsence` (`P.ferme.vu`). Modèles, objets : `tools/ferme3d.py` (`jardin.json` reste la copie d'Animone 2D :
  une plante propre à la 3D, ou changée, va dans `plantes` de ferme3d.json). Atelier : `serveur/atelier3d/ferme.js` (`CHAMPS_FERME` : un nouveau réglage s'y décrit). Une Release ajoute ses objets, ses cartes (liste.json) et ses zones aux
  fichiers gardés sur le NAS (`FUSION_LISTES`). Étape 99 (captures 101a à 101q), au doigt 98z.
  Gestes du jardinier : `jardinGeste` (village.h ; toujours bref, `gesteMarche` l'arrête), `jardinGesteMaj`, houe `outil-houe` et arrosoir dans la main (`jardinOutil`), `GST_LABOURE` / `houeLeve` (poses.h). Une action (`GST_PARLE` et après) finit toujours (`ACTION_T` sans durée à elle, `persoTenir` pour la garder) et marcher arrête tout geste non tenu : étape 85.
- Pêche, insectes et musée (steve, 2026-12-23, idée 4 ; style cosy et chibi) : `contenu/musee3d.json` (« especes » : une espèce = un objet du même id, type `faune`, dans objets.json) ; atelier → Pêche, insectes et musée
  (`serveur/atelier3d/musee.js`, `CHAMPS_MUSEE` : un nouveau réglage s'y décrit). `source/faune.h` (après commandes.h : `fauneMaintenant`, `fauneTirer`, `faunePrendre`, insectes `FA.i`, dessin groupé `faAjouter` puis `faVider`) et
  `source/musee.h` (après boutiques.h : `museeAcces` pose le bâtiment avec `clubPlace`, bassins `HB_MUSEE`, conservateur, page `PG_MUSEE`). Carnet : `P.faune` (attrapés, record, offert). Pêche : `PE.fa` = le poisson qui va mordre.
  Modèles, objets, cartes : `tools/musee3d.py` (« faune-<famille> », « -queue », « -aile » ; blanc, #cccccc, #999999 = les couleurs de l'espèce ; pas d'icône à dessiner, le jeu photographie le modèle).
  Hasard : `natAlea`. Dort pendant les tests sauf `FA.force`. Étape 109 (`source/musee_essai.h`), au doigt 109s.
- Duel enrichi (steve, 2026-12-23, idées 7 à 15 ; style cosy et chibi) : réglages `contenu/duel3d.json` (`D3`, `duel3dCharger`), atelier → « Cartes 3D, club et classé » (`page('duel3d')` de fiches_duel.js : un nouveau
  réglage s'y décrit ; `_duel3d_verifier` de fiches.py). `source/duel3d.h` (scènes 3D `DS`, variantes et cadres, boosters gardés `P.boosters`, défis `defiEvent`), `source/duel_plus.h` (réserve de boosters, decks conseillés et de départ,
  choix d'une carte), `source/duel_club.h` (classé et coupe `CL`, bourse `BO`, club). `DU.special` : 1 club, 2 classé, 3 coupe ; `dIAType` = le type d'un deck tiré. Hasard : `varAlea`, jamais `rand()`. Édition « cocon » (`"seul3d"`) :
  `tools/cartes3d_duel.py`. Un nouvel effet de carte s'ajoute dans `CE_*` et sa table de noms (duel.h), l'ordinateur (valeur d'un coup), `DUEL_EFFETS` de fiches.py **et** de fiches_duel.js. `MAXCD` = 900 (aussi dans ces deux fichiers).
  NAS : `_api_classe_*` / `_api_bourse_*` (`donnees/duel-classe.json`, `duel-bourse.json`), réglages lus dans le contenu **publié** (`_dc_reglages`). Un corps de `netCall` ne doit pas avoir de clé « id » à lui : c'est celle de la partie.
  Une rencontre « classe » n'est pas envoyée par la présence (c'est la recherche qui la lance). Étape 102 (captures 100a à 100w), `enligne` (86, 87), `tools/test_duel_club.py`.
- Salle d'arcade (steve, 2026-12-23 ; style cosy et chibi) : réglages `contenu/arcade3d.json` (atelier → Salle d'arcade, `ARCADE_CHAMPS` de `serveur/atelier3d/arcade.js` : un nouveau réglage s'y décrit) ; `minijeux.json` reste la copie
  d'Animone 2D, `minijeuxCharger` (minijeux.h) réunit les deux (ordre et « cache » d'arcade3d.json). `source/arcade.h` (après minijeux.h) : menu de choix du jeu ouvert par toute borne (`arcadeMenuMaj`), médailles (« paliers »), tickets (`arcadeTickets` →
  `jeux3dTickets`), et cinq jeux (`AR_ID` : briques, labyrinthe, etoiles, gelees, pince ; état `AR`) ; un nouveau jeu s'ajoute dans `AR_ID` et les trois `switch` d'`arcadeDebut` / `Maj` / `Dessiner`. Affiches, bornes, néons et salles 13 x 10 :
  `tools/arcade3d.py` (appelé aussi par `convertir_cartes.py`) ; l'écran d'une borne = `textures/arcade-<jeu>.png` (`borneEcran`). Classement de la semaine « arcade-<jeu> » (`_concours_arcade`, serveur3d.py). Étape 105 : des robots jouent chaque jeu
  (`source/autotest_arcade.h` ; `ANIMONE3D_BANC=<n>` avec `ANIMONE3D_ETAPE=105` : n parties par niveau, pour régler les paliers), au doigt 105s à 105u.
- Transports (steve, 2026-12-23, idée 7 ; style cosy et chibi) : réglages `contenu/transports.json` (atelier → Transports, `TR_PARTIES` de `serveur/atelier3d/transports.js` : un nouveau réglage s'y décrit). `source/transports_donnees.h` (avant jeu.h :
  `monturePeut`, `montureTaille`, `selleDe`) et `source/transports.h` : `montureDessiner` (la selle se pose sur `Modele.assise`, mesurée sur le modèle ; un cas raté se corrige dans `reglages`), galop `GAL`, barque `BQ` / `P.barque`, train `TR`
  (`TE_*` : le train de la gare, `TM_*` : notre voyage), page `PG_TRANSPORT`. Une gare n'est pas dans la carte : `gareCarte` l'ajoute à la lecture (rangée 0, 6 à 12 cases sans passage ni maison dessous). Le trajet = une carte `trajet-…` dont la voie
  suit `voieZ` ; on y est « déjà arrivé » pour la sauvegarde. Présence : `monture` 1 à dos, 2 sur l'eau, 3 en barque, et `selle` (`transportsAutre`). cBoite : les tailles sont des demi-côtés. Modèles et cartes : `tools/transports3d.py`. Étape 110, au doigt case 118.
- Place des Jeux (steve, 2026-12-23, idées 1 à 6 des mini-jeux ; style cosy et chibi) : réglages `contenu/jeux3d.json` (se change directement ; atelier → Place des Jeux, `serveur/atelier3d/jeux3d.js` : un nouveau réglage
  s'y décrit), carte `place-des-jeux`. `source/jeux3d.h` = le cadre commun (`JX` : accueil, jeu, pause, fin ; `JE` = les touches du jeu ; caméra `jxCamera` ; classement `fete-<jeu>`, `_concours_connus` de serveur3d.py),
  un fichier par jeu : `jeux_course.h` (`CR`), `jeux_peche.h`, `jeux_cuisine.h` (`CUI`), `jeux_cache.h` (`KC`), `jeux_danse.h`, et `jeux_echoppe.h`. Un jeu = `<jeu>Debut`, `<jeu>Maj` (1 = fini), `<jeu>Dessiner3D`, `<jeu>Dessiner2D`.
  Des tickets depuis un autre jeu : `jeux3dTickets(médaille, niveau, bit)` (objet `ticket-fete`). Habitants de rôle « fete-<jeu> » (`jeux3dParler`), arche de Bourg-Trèfle `jeux3dPlacer`.
  Budget : `PERSO_PRES` (apparence.h) rapproche les personnages simples pendant un jeu, `jxAniDessiner` ceux des Animones. Modèles et carte : `tools/jeux3d.py`. Étape 104 et case 107 du tactile (`source/jeux3d_essai.h`, un robot joue ; `ANIMONE3D_JEUX`).
- Vie du village (steve, 2026-12-23, idée 8 ; style cosy et chibi) : réglages `contenu/vie3d.json` (atelier → Vie du village, `VIE_PARTIES` de `serveur/atelier3d/vie.js` : un nouveau réglage s'y décrit), quartiers et maisons
  `chez-<village>-<nom>` écrits par `tools/vie3d.py` (idempotent ; après `convertir_cartes.py` ou `aquarelle3d.py`, qui remettent les villages d'avant, le relancer ; un identifiant de carte : 39 lettres au plus). `source/vie_village.h` (avant mode_photo.h) :
  `VV` / `VHB[i]` (un par habitant de la carte : `VE_*` où il en est, `VA_*` ce qu'il fait), `vvMaj` (habitantsMaj ; 0 = le comportement de la carte), `vvChoisir` / `vvEssayer` (une activité de plus : `VA_*`, `VA_CLE`, son `case`, son geste dans `vvGestes`,
  son objet dans `vvDessiner`, sa ligne dans `activites`). Un habitant sans porte vers son `chez` vit comme avant. Dans sa maison c'est le même (copié de son village à la lecture de la carte) : `Habitant.orig` = son village ; toute clé
  « <carte>:<id> » d'un habitant s'écrit avec `h->orig[0] ? h->orig : C.id`. Marché et fêtes : habitants ajoutés 97100 et plus (cachés quand c'est fermé : aucun autre habitant ne prend ces numéros ; chefs de gare : `GARE_ID`, 97060 à 97099), rôles « vv-marche » / « vv-fete ». Gestes qui laissent marcher les jambes : `GST_PARAPLUIE` et après.
  Dort pendant les tests sauf `VV.force`. Étape 111 (captures 112a à 112f).
- Entrées des bâtiments (steve, 2026-12-25 : « éviter de rentrer par erreur ») : dans les cartes, le passage reste sur la case devant la façade (bâtiment en y - 2), mais le jeu n'entre que sous la porte dessinée :
  `portePoser` (carte.h) lit la place de la porte sur le modèle (formes « ouvre » / « coulisse »), `portePasse` (physique.h) ouvre le mur là, `porteMaj` (monde.h) change de carte. Bords de carte, grottes, portails et sorties : la case, comme avant.
- Le grand Bourg-Trèfle (steve, 2026-12-24 : « plus grande et mieux disposée entre les portails, je veux plus d'espace ») : `tools/bourg3d.py` écrit `bourg-trefle` et `bourg-trefle-fete` (`--neuf` les refait ; à relancer après `convertir_cartes.py`
  ou `vie3d.py`). « plan » et « deplace » (où est passée chaque case d'avant) : `cartes_refaites` (serveur3d.py) et `serveur/atelier3d/plans.py` remettent sur le nouveau plan la carte changée sur le NAS, avec ses ajouts, et tout ce qui montre
  une de ses cases ; `plans_avant.json` = les cartes des Releases d'avant. Un autre village refait : le même chemin. Portail du raid : `portailConstruire` (raid.h). Étape 115.
- Détail des personnages et qualité (steve, 2026-12-24 : « que les personnages soient au niveau de détail max », « de base tous au max ») : `PERSO_DETAIL` (rendu.h : `PD_MAX` au départ, toujours le maillage entier ; `PERSO_PRES` / `PERSO_FOND` et
  les LOD des Animones ne servent que pour « Équilibrés » et « Légers »). **Ne jamais simplifier un personnage pour tenir un budget** quand le détail est au maximum. Ce que le maximum ajoute est compté à part (`STATS.detail`, jamais dans `STATS.triangles`,
  qui règle l'herbe et les reflets) ; 400 000 triangles au plus en tout. `envoyerOs` partage les sommets des maillages à squelette (`Mesh.ibo`, `dessinerTriangles`). Page `PG_QUALITE` (menus.h) : `QUALITE` = ses lignes (des options `OPT_…`, `optDe`),
  `PREREGLAGES` ; un nouveau réglage graphique s'ajoute dans les deux, et son choix de départ est le maximum. Un écran ouvert depuis « Plus » hors des pages du menu revient avec `menuRevenir(MN_…)`. Étape 116 (`qualite_essai.h`).
- Quêtes 3D et Val d'Aquarelle (steve, 2026-12-23 ; style cosy et chibi) : `source/quetes3d.h` + `contenu/quetes3d.json` (`quetes` nouvelles, `ameliorations` posées sur celles d'Animone 2D : `quetes.json` et
  les cartes d'Animone 2D ne changent pas, `acteurs` et `acces` ajoutés par `carteCharger`, `chapitres`, `couleurs`, `niveaux`). Une étape finie = drapeau `etape:<quête>:<k>` ; ce qui se compte = `et:<quête>:<k>:<i>`. Quelque chose
  arrive dans le jeu : `q3Fait("<quoi>", animone)` (et tout `compter()`) ; un nouveau « quoi » s'ajoute dans `Q3_FAIRE` de `serveur/atelier3d/quetes3d.js`, une nouvelle sorte d'étape dans `QO_*`, `Q3_ETAPES`, `_verifier_quetes3d` (serveur3d.py)
  et le robot de `source/quetes3d_essai.h`. Dort pendant les tests sauf `q3Recharger(1)`. Région 4 : `tools/aquarelle3d.py` (`"seul3d"` dans monde.json, badges.json, objets.json : gardés par les copieurs) ; monde pâle = `PEINT` / `uPeint`
  (rien que le décor). Variantes de zone : `"commune"` dans variantes_rares.json et `"variantes": {"chance", "liste"}` d'une carte. Les listes ajoutées par une Release : `FUSION_LISTES` et `FUSION_PLUS`. Étape 107 (captures 107a à 107v), au doigt 98za.
- Événements en ligne (steve, 2026-12-23, idée 5 ; style cosy et chibi) : réglages `contenu/evenements3d.json` (atelier → Événements en ligne, `EVT_PARTIES` / `EVT_AMIS` de `serveur/atelier3d/evenements.js` : un nouveau réglage s'y décrit),
  le premier événement ouvert de la liste est celui du jour ; `saison` = les dates du décor de saisons3d.json, sinon `du` / `au`. Dates : `evtOuvert` (`source/evenements3d.h`, après jeux3d.h) et `evt_periode` (serveur3d.py) : **garder les deux
  pareils** (clé « <id>:<année du début> »). Jeu : `EV` (état), `P.evt` (sauvegarde), `evtPlacerCarte` (cachettes du jour, tirées de la carte et de la date, jamais `rand()`), hôte et étal de rôle « evenement », page `PG_EVENEMENT` (`EO_*`) ; dort pendant
  les tests sauf `EV.force`. NAS : `evt_*` (`donnees/evenements.json`, présence « fete », contenu **publié** seulement). Devant l'étal, `evtFoule` baisse le budget d'herbe et de détails (jeux3dMaj). Modèles `chasse-…`, meubles, objets : `tools/evenements3d.py`
  (à relancer après avoir changé un dessin) ; chapeaux : `tools/personnages3d_evenements.py`. Étape 108 (110a à 110o), `enligne` (49 à 53), au doigt (124 à 128), `tools/test_evenements.py`.
- Manettes (bug signalé par steve, 2026-12-23) : `source/manette.h` (avant entrees.h). Le SDL de la Switch inverse A / B et X / Y : `MANETTE_SWITCH` remet les vrais noms (`manetteNommer`), donc **ne jamais inverser de bouton ailleurs**.
  `MANETTES[]` = toutes les manettes, ouvertes et fermées là seulement ; `MANETTE` (joueur 1, la dernière touchée), `MANETTE2` (`manette2Chercher`), `A_DEUX` (posé par main.c : un nouvel écran à deux s'y ajoute). Le stick choisit dans les menus
  par `entreesStick` ; un écran qui lit lui-même `IN.mx` / `IN.my` s'ajoute dans `stickMenu` (sons3d.h). Une touche affichée à l'écran doit faire ce qu'elle dit ; le guide a ses boutons dans `BOUTONS_3D` (copier_histoire.py). Étape 112 (`autotest_manette.h`).
- Écran titre (steve, 2026-12-26 : « un beau titre », sans le mot « prototype », Jouer / Nouvelle partie / Réglages / Quitter) : `source/titre.h` (`TI`, pages `TP_*`, boutons `TB_*`), logo `contenu/titre/logo.png` (`tools/logo_titre.js`).
  Parties : `PARTIE_FICHIER` (jeu.h) = le fichier de la partie ouverte ; `NLOCAL` parties par appareil, `enligne-<id>.json` = la copie d'une partie en ligne. `"sauvee"` = la date d'une sauvegarde, `envoyees` d'enligne.json = celle que le
  serveur a reçue : différentes, la copie a été jouée sans lui (`eluSansNas`) et `eluOuvert` demande laquelle garder (`TP_CONFLIT`). La liste du serveur vient d'un fil (`serveurDemander` / `serveurMaj`) : jamais de `elDemande` à l'image près ici.
  Partie de cet appareil (steve, 2026-12-26) : `TP_PARTIE`, son nom « nomPartie » (`PARTIE_NOM`), l'envoyer sur le serveur = « creer » puis `eluEnvoyer` ; le clavier du nom sert aux quatre cas `ELB_*` (en_ligne.h).
  Réglages de l'écran titre : `REGLAGES` (menus.h) ; une option qui n'a pas besoin d'une partie s'y ajoute. Étape 0 du scénario (captures 1 à 1i, `source/titre_essai.h`), au doigt 90 à 90e, `enligne` (74b à 74d).
- Animones en liberté : `promeneurs` dans `contenu/cartes/<id>.json` (écrit par `tools/convertir_cartes.py`, `PROMENEURS`).
  Porte A : capture `14-porte-a` et budget (300 appels, 150 000 triangles) ; bouton « − » / F3 : images par seconde à l'écran.
- Tests et fabrication du .nro, de l'APK et du zip du NAS : **sur le PC de steve, pas sur GitHub** (steve, 2026-12-17).
  `tools\fabriquer.bat installer|tests|nro|apk|nas|tout` (WSL Ubuntu-24.04 en root : `tools/installer_outils.sh`, `tools/fabriquer.sh` ; sortie `dist/v0.1.<n>/`).
- Releases (steve, 2026-12-17) : `tools\fabriquer.bat publier` (tests, .nro, APK, zip du NAS, puis `gh release create v0.1.<n>` avec `tools/notes_release.md`) ;
  un push sur `main` ne lance plus rien. Le NAS s'installe tout seul la dernière Release : ne publier que si les tests passent.
- L'APK est signée avec `android/debug.keystore` (clé de test, mot de passe « android ») pour s'installer par-dessus l'ancienne.

## Après une modification

1. `tools/test_pc.sh base` : compile la version PC et joue le scénario (doit finir par « 0 erreur(s) ») ; regarder les captures dans `/tmp/animone3d`.
2. Ajouter une étape au scénario (`source/autotest.h`) pour toute nouvelle fonction.
3. Mettre à jour `README.md`.
