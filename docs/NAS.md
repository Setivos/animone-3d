# Le serveur d'Animone 3D sur le NAS

Animone 3D a **son propre serveur**, à côté de celui d'Animone 2D (qui ne change pas et reste sur le port 8095).
Il distribue le dossier `contenu/` sur le port **8886**. Au lancement, le jeu lui demande la liste des fichiers et
ne télécharge que ce qui a changé ; il en garde une copie, et sans NAS il joue avec cette copie (ou avec le contenu
rangé dans le jeu).

## Installer (une fois)

1. Télécharger `animone3d-nas.zip` dans la dernière Release du dépôt `animone-3d`.
2. Le dézipper sur le NAS, par exemple dans `/volume1/docker/animone3d/` (le dossier contient `serveur3d.py`,
   `admin.html`, `docker-compose.yml` et `contenu/`).
3. Dans **Container Manager** → **Projet** → **Créer** : nom `animone3d`, chemin `/volume1/docker/animone3d`,
   « Utiliser le docker-compose.yml existant », puis **Suivant** jusqu'à **Terminé**.
4. Vérifier dans un navigateur : `http://192.168.1.169:8886/` affiche « Serveur d'Animone 3D » et le nombre de fichiers.
5. Ouvrir la **page d'admin** `http://192.168.1.169:8886/admin` et choisir son mot de passe (première visite).

## La page d'admin (`/admin`)

- **État** : la Release installée, le nombre de fichiers, ceux changés sur le NAS, les consoles vues, les alertes (jeton manquant…).
- **Mises à jour** : regarder sur GitHub, installer (ou réinstaller) la dernière Release, le jeton GitHub, la fréquence.
- **Contenu** : tous les fichiers avec leur état (comme la Release, changé sur le NAS, ajouté sur le NAS) ; **envoyer** un fichier
  (un `.glb` refait dans Blender…), **remettre** celui de la Release (copie gardée dans `release.zip`), supprimer un fichier ajouté.
  Un JSON invalide est refusé.
- **Consoles** : chaque jeu qui a demandé le contenu (Switch, Android, PC), son adresse, sa version et quand.
- **Modèles 3D** : changer les formes de chaque Animone avec l'aperçu 3D en direct ; « Enregistrer » refait le `.glb` et l'image 2D.
- **Modèles 3D → Meubles** : changer les formes des meubles (maisons et intérieurs) avec un aperçu 3D, leur nom, leur prix, leur vente à la
  boutique ; en créer un nouveau, en supprimer un (`meubles3d.json`, `objets.json`, `cartes/boutique.json`).
- **Modèles 3D → Décors des cartes** : pareil pour les arbres, rochers, fleurs, champignons, lanternes… et les bâtiments des cartes (`decors3d.json`).
- **Modèles 3D → Textures** : créer, importer et peindre les textures (`textures/*.png`), puis les poser sur les formes (« Texture » dans la
  fiche d'une forme des Animones, meubles, décors, personnages). Meubles et décors : **Importer un .glb** fait dans Blender (glTF Binary).
- **Journal** et **Réglages** (changer le mot de passe).

## L'atelier (`/atelier`)

Avec le même mot de passe : les fiches des Animones, toutes les données du jeu (attaques, objets, quêtes, boutiques, fêtes…),
l'éditeur de cartes, et les pages en direct (parties, Maître du jeu, codes trésor, tournoi, jouer ensemble, santé).
Chaque fichier enregistré garde ses 20 versions précédentes dans `donnees/historique/` (bouton « Versions »).

Le mot de passe est gardé haché dans `admin.json`, à côté de `serveur3d.py` ; oublié, supprimer ce fichier et la page en redemande un.
Une fois le mot de passe choisi, les boutons de `/maj` le demandent aussi.

## Les mises à jour (toutes seules)

Chaque Release du dépôt contient `animone3d-nas.zip`. Le dépôt est privé : le serveur a besoin d'un **jeton GitHub** pour les lire.

1. Sur GitHub : **Settings → Developer settings → Personal access tokens → Fine-grained tokens → Generate new token**,
   dépôt `Setivos/animone-3d` seulement, permission **Contents : Read-only**.
2. Dans la page d'admin, onglet **Mises à jour** (ou `http://192.168.1.169:8886/maj`) : coller le jeton, **Enregistrer**,
   puis **Installer la dernière Release**.

Ensuite le serveur regarde **toutes les 6 heures** s'il y a une nouvelle Release et l'installe seul (le contenu, et lui-même :
il se relance sans qu'on touche au conteneur). Le jeton est gardé dans `maj.json`, à côté de `serveur3d.py`.

Un fichier **changé à la main sur le NAS** depuis la dernière installation (un `.glb` refait dans Blender…) est **gardé** :
l'onglet **Contenu** de la page d'admin en donne la liste et le bouton **Remettre la Release** reprend la version de la Release.

Le jeu compare sa version avec `contenu/version.json` du NAS : si le NAS est resté sur une Release **plus ancienne** que le jeu,
le jeu ne prend pas sa copie (sinon il aurait de vieilles cartes) et l'écran **Options** affiche « plus ancien que le jeu ».

## Les parties en ligne

« Jouer en ligne » (écran titre du jeu) range les parties dans `donnees/parties/`, à côté de `serveur3d.py` (un fichier par
partie : son nom, son code à 4 chiffres haché, la sauvegarde). Ce dossier n'est jamais touché par les mises à jour ; pour le
sauvegarder, copier `/volume1/docker/animone3d/donnees/`. Une partie oubliée : supprimer son fichier.
Le **Village des Joueurs** garde qui habite quel terrain dans `donnees/quartier.json` (une partie supprimée libère son
terrain) ; les lettres et cadeaux attendent dans la partie de leur destinataire jusqu'à ce qu'il ouvre sa boîte aux lettres.

## Changer le contenu

Modifier ou remplacer les fichiers dans `/volume1/docker/animone3d/contenu/` (par exemple un `.glb` refait dans Blender) :
le serveur le voit tout seul, et les consoles le téléchargent à leur prochain lancement. Pas besoin de relancer le conteneur.

## L'adresse du serveur dans le jeu

Par défaut le jeu cherche `http://192.168.1.169:8886`. Pour une autre adresse, écrire-la dans un fichier `serveur.txt` :
- Switch : `sdmc:/switch/animone3d/serveur.txt` ;
- PC : `animone3d_data/serveur.txt`, ou la variable `ANIMONE3D_NAS`.

Hors de la maison (sans reverse proxy vers le port 8886), le jeu dit « NAS injoignable » dans son journal et joue avec sa copie.

## Essayer sur un PC

```bash
python3 serveur/serveur3d.py contenu 8886          # le serveur
ANIMONE3D_NAS=http://127.0.0.1:8886 tools/test_pc.sh   # le jeu
tools/test_pc.sh nas                                 # le scénario de test : téléchargement, puis sans serveur
```
