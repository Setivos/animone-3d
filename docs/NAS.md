# Le serveur d'Animone 3D sur le NAS

Animone 3D a **son propre serveur**, à côté de celui d'Animone 2D (qui ne change pas et reste sur le port 8095).
Il distribue le dossier `contenu/` sur le port **8096**. Au lancement, le jeu lui demande la liste des fichiers et
ne télécharge que ce qui a changé ; il en garde une copie, et sans NAS il joue avec cette copie (ou avec le contenu
rangé dans le jeu).

## Installer (une fois)

1. Télécharger `animone3d-nas.zip` dans la dernière Release du dépôt `animone-3d`.
2. Le dézipper sur le NAS, par exemple dans `/volume1/docker/animone3d/` (le dossier contient `serveur3d.py`,
   `docker-compose.yml` et `contenu/`).
3. Dans **Container Manager** → **Projet** → **Créer** : nom `animone3d`, chemin `/volume1/docker/animone3d`,
   « Utiliser le docker-compose.yml existant », puis **Suivant** jusqu'à **Terminé**.
4. Vérifier dans un navigateur : `http://192.168.1.169:8096/` affiche « Serveur d'Animone 3D » et le nombre de fichiers.

## Changer le contenu

Modifier ou remplacer les fichiers dans `/volume1/docker/animone3d/contenu/` (par exemple un `.glb` refait dans Blender) :
le serveur le voit tout seul, et les consoles le téléchargent à leur prochain lancement. Pas besoin de relancer le conteneur.

## L'adresse du serveur dans le jeu

Par défaut le jeu cherche `http://192.168.1.169:8096`. Pour une autre adresse, écrire-la dans un fichier `serveur.txt` :
- Switch : `sdmc:/switch/animone3d/serveur.txt` ;
- PC : `animone3d_data/serveur.txt`, ou la variable `ANIMONE3D_NAS`.

Hors de la maison (sans reverse proxy vers le port 8096), le jeu dit « NAS injoignable » dans son journal et joue avec sa copie.

## Essayer sur un PC

```bash
python3 serveur/serveur3d.py contenu 8096          # le serveur
ANIMONE3D_NAS=http://127.0.0.1:8096 tools/test_pc.sh   # le jeu
tools/test_pc.sh nas                                 # le scénario de test : téléchargement, puis sans serveur
```
