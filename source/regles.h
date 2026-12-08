/* COPIE AUTOMATIQUE de Setivos/animone source/regles.h (claude/project-thread-hszg5y 0c77028b70) par tools/copier_regles.py : ne pas modifier ici. */
/* regles.h — les règles de calcul d'Animone, sans rien d'autre (ni affichage, ni état du jeu, ni contenu).
   Ce fichier est recopié tel quel dans Animone 3D (tools/copier_regles.py de ce dépôt-là) : les deux jeux
   calculent les stats, les dégâts, l'expérience et la capture de la même façon.
   Règle : n'utiliser ici que des nombres et <math.h> ; ce qui dépend du jeu (talents, objets, météo…)
   se calcule ailleurs et arrive en paramètre (« mult »). */
#ifndef ANIMONE_REGLES_H
#define ANIMONE_REGLES_H
#include <math.h>

/* l'expérience totale qu'il faut pour être au niveau n */
static int regleXpNiveau(int n) { return n * n * n; }

/* les stats d'un Animone d'après celles de son espèce (avant son caractère) */
static int reglePv(int base, int niv) { return base * 3 * niv / 100 + niv + 10; }   /* ×3 : à haut niveau, une grosse attaque ne met plus K.O. d'un coup */
static int regleStat(int base, int niv) { return base * 2 * niv / 100 + 5; }

/* un cran de stat (-4..+4) : +1 = ×1,5, -1 = ×0,67… */
static float regleCran(int s) { return s >= 0 ? (2 + s) / 2.f : 2.f / (2 - s); }

/* les dégâts d'une attaque : atq et def déjà multipliées par leurs crans et bonus ; stab = 1,5 si l'attaque est d'un
   type de l'Animone ; mult = efficacité des types × tout le reste ; alea dans [0, 1[ ; crit = 0 ou 1 */
static float regleDegats(int niv, int puis, float atq, float def, float stab, float mult, float alea, int crit) {
    if (def < 1) def = 1;
    return (((2.f * niv / 5 + 2) * puis * atq / def) / 50 + 2) * stab * mult * (0.85f + alea * 0.15f) * (crit ? 1.5f : 1);
}

/* la chance d'attraper un Animone sauvage (0..1, ou plus : sûr) : taux de son espèce (0..255), bonus de la Bulle */
static float regleCapture(int pv, int pvMax, int taux, float bonusBulle) {
    if (pvMax < 1) pvMax = 1;
    return ((3.f * pvMax - 2.f * pv) / (3.f * pvMax)) * (taux / 255.f) * bonusBulle * 1.25f;
}

/* l'expérience pour avoir battu un Animone : xp de son espèce × son niveau ÷ 7 × mult, puis l'écart de niveau
   ((niveau battu ÷ mon niveau) puissance ecart, entre ×0,2 et ×5 ; ecart 0 : pas d'écart). Au moins 1. */
static int regleXpGagnee(int xpEspece, int nivBattu, int nivMoi, float mult, float ecart) {
    float g = xpEspece * nivBattu / 7.f * mult;
    if (ecart > 0 && nivMoi > 0) {
        float f = powf((float)nivBattu / (float)nivMoi, ecart);
        if (f < 0.2f) f = 0.2f; if (f > 5) f = 5;
        g *= f;
    }
    int n = (int)(g + 0.5f); return n < 1 ? 1 : n;
}
#endif
