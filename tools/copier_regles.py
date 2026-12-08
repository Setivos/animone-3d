#!/usr/bin/env python3
"""Recopie les règles de calcul d'Animone 2D dans Animone 3D.

Animone 2D (dépôt Setivos/animone) garde ses formules (stats, crans, dégâts, capture, expérience) dans
source/regles.h, un fichier sans état du jeu. Ce script le recopie tel quel dans source/regles.h d'ici,
avec une ligne qui dit d'où il vient : les deux jeux calculent pareil. Ne pas modifier la copie à la main :
changer la règle dans Animone 2D, puis relancer ce script.

    python3 tools/copier_regles.py                       # depuis GitHub (branche main d'Animone, avec gh)
    python3 tools/copier_regles.py --ref ma-branche      # depuis une autre branche
    python3 tools/copier_regles.py --depuis ../animone   # depuis un dossier d'Animone sur le disque
    python3 tools/copier_regles.py --verifier            # dit seulement si la copie est à jour (code 1 sinon)
"""
import argparse, base64, json, os, subprocess, sys

DEPOT = "Setivos/animone"
CHEMIN = "source/regles.h"
ICI = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "source", "regles.h")


def lire_github(ref):
    sortie = subprocess.run(["gh", "api", f"repos/{DEPOT}/contents/{CHEMIN}?ref={ref}"],
                            capture_output=True, text=True)
    if sortie.returncode:
        sys.exit(f"Impossible de lire {DEPOT}/{CHEMIN} ({ref}) : {sortie.stderr.strip()}")
    j = json.loads(sortie.stdout)
    return base64.b64decode(j["content"]).decode("utf-8"), f"{ref} {j['sha'][:10]}"


def lire_dossier(dossier):
    with open(os.path.join(dossier, CHEMIN), encoding="utf-8") as f:
        texte = f.read()
    try:
        sha = subprocess.run(["git", "-C", dossier, "rev-parse", "--short=10", "HEAD"],
                             capture_output=True, text=True).stdout.strip()
    except OSError:
        sha = ""
    return texte, f"dossier local {sha}".strip()


def corps(texte):
    """la copie sans sa première ligne (celle qui dit d'où elle vient)"""
    return texte.split("\n", 1)[1] if texte.startswith("/* COPIE AUTOMATIQUE") else texte


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--ref", default="main")
    a.add_argument("--depuis")
    a.add_argument("--verifier", action="store_true")
    o = a.parse_args()
    texte, origine = lire_dossier(o.depuis) if o.depuis else lire_github(o.ref)
    actuel = open(ICI, encoding="utf-8").read() if os.path.exists(ICI) else ""
    if o.verifier:
        if corps(actuel) == texte:
            print("source/regles.h est à jour.")
            return
        sys.exit("source/regles.h n'est pas à jour : relancer python3 tools/copier_regles.py")
    entete = f"/* COPIE AUTOMATIQUE de {DEPOT} {CHEMIN} ({origine}) par tools/copier_regles.py : ne pas modifier ici. */\n"
    with open(ICI, "w", encoding="utf-8") as f:
        f.write(entete + texte)
    print(f"source/regles.h recopié ({origine}).")


if __name__ == "__main__":
    main()
