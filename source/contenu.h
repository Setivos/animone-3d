/* contenu.h — lire le contenu (les .json de contenu/) : types, attaques, Animones et leurs modèles 3D */
#pragma once
#include "cJSON.h"

#define MAX_TYPES 16
#define MAX_ATT 256
#define MAX_ESP 480       /* les 461 Animones d'Animone 2D */
/* les talents : un petit pouvoir permanent par espèce (« talent » dans la fiche), comme Animone 2D */
enum { T_AUCUN, T_COURAGE, T_ROBUSTE, T_GUERISON, T_REGEN, T_VIF, T_PIQUANT, T_CHANCEUX, T_IMMUNITE, T_AFFECTUEUX, T_RAMASSEUR, T_SPECIALISTE, T_INTIMIDANT,
       T_ABSORBE, T_FOURRURE, T_RANCUNIER, T_EBLOUISSANT, T_SEREIN, T_PERCE, T_SANGFROID, T_METEO, T_N };
static const struct { const char *id, *nom, *desc; } TALENTS[T_N] = {
    {"", "Aucun", ""},
    {"courage", "Courage", "Frappe plus fort quand il lui reste peu de PV."},
    {"robuste", "Robuste", "En pleine forme, il tient bon avec 1 PV au lieu de tomber K.O."},
    {"guerison", "Petit soin", "Peut guérir tout seul du poison, du sommeil, de la paralysie ou d'une brûlure."},
    {"regeneration", "Régénération", "Récupère un peu de PV à chaque tour."},
    {"vif", "Vif", "Plus rapide que les autres."},
    {"piquant", "Piquant", "Celui qui le frappe se pique un peu."},
    {"chanceux", "Chanceux", "Fait plus souvent des coups critiques."},
    {"immunite", "Immunité", "Ne peut pas être empoisonné, endormi, paralysé ni brûlé."},
    {"affectueux", "Affectueux", "Devient ton ami deux fois plus vite."},
    {"ramasseur", "Ramasseur", "Trouve parfois une baie après un combat gagné."},
    {"specialiste", "Spécialiste", "Ses attaques de son propre type sont encore plus fortes."},
    {"intimidant", "Intimidant", "En arrivant au combat, il fait baisser l'attaque de l'adversaire."},
    {"absorbe-onde", "Absorbe-onde", "Les attaques Onde ne lui font rien : elles le soignent."},
    {"fourrure", "Fourrure épaisse", "Les attaques Flamme et Givre lui font deux fois moins mal."},
    {"rancunier", "Rancunier", "Un coup critique le met en colère : son attaque monte beaucoup."},
    {"eblouissant", "Éblouissant", "Il brille : les attaques contre lui ratent plus souvent."},
    {"serein", "Serein", "Les effets de ses attaques arrivent deux fois plus souvent."},
    {"perce-armure", "Perce-armure", "Ses attaques ne tiennent pas compte de la défense montée d'en face."},
    {"sang-froid", "Sang-froid", "Il ne prend jamais de coup critique."},
    {"adepte-meteo", "Adepte du temps", "La météo qui aide son type l'aide deux fois plus."},
};
static int talentIdx(const char *id) { for (int i = 1; i < T_N; i++) if (!strcmp(TALENTS[i].id, id)) return i; return 0; }

typedef struct { char id[24], nom[32]; V3 couleur; } Type;
typedef struct { char id[32], nom[40], type[24], effet[16], desc[140], anim[20]; int puissance, precision, chance, prio; } Attaque;   /* anim : l'effet visuel (effets.h) */
typedef struct { int niveau, att; } AttNiveau;
typedef struct {
    char id[32], nom[32], desc[200], types[2][24]; int ntypes;
    int pv, atq, def, vit, capture, xp;
    int talent;                               /* T_COURAGE… (combat.h), « talent » de la fiche */
    int monture, nage;                        /* il peut nous porter sur son dos ; sur l'eau (surf : « nage », ou un Animone Onde) */
    int evoNiv, evoAmi; char evoVers[32], evoObjet[32];   /* « evolution » : au niveau N, par amitié, ou avec un objet (Pierre Soleil) */
    AttNiveau att[12]; int natt;
    char squelette[16], habitat[8];           /* sa famille (« bipede », « poisson »…) ; « habitat » de la fiche : sol, eau, arbre, nuit (vide : d'après le squelette, sauvages.h) */
    float echelle; Modele modele;
    Image image;            /* animones2d/<id>.png : le repli 2D si le modèle manque (et plus tard les icônes) */
    int glb, triangles;     /* modèle lu dans animones3d/<id>.glb (sinon : formes simples du .json) */
    int charge; unsigned vu; /* le modèle et l'image ne sont lus qu'à la demande (espece()), et oubliés s'ils ne servent plus */
} Espece;

static Type TYPES[MAX_TYPES]; static int NTYPES;
static float TABLE[MAX_TYPES][MAX_TYPES];      /* [attaque][défenseur] */
static Attaque ATT[MAX_ATT]; static int NATT;
static Espece ESP[MAX_ESP]; static int NESP;
static cJSON *JEU;                              /* contenu/jeu.json */

static cJSON *lireJSON(const char *nom) {
    char *t = lireContenu(nom, NULL); if (!t) { SDL_Log("manque : %s", nom); return NULL; }
    cJSON *j = cJSON_Parse(t); free(t);
    if (!j) SDL_Log("JSON invalide : %s", nom);
    return j;
}
static const char *jstr(cJSON *o, const char *k, const char *def) { cJSON *v = cJSON_GetObjectItem(o, k); return cJSON_IsString(v) ? v->valuestring : def; }
static double jnum(cJSON *o, const char *k, double def) { cJSON *v = cJSON_GetObjectItem(o, k); return cJSON_IsNumber(v) ? v->valuedouble : def; }
static V3 jv3(cJSON *o, const char *k, V3 def) {
    cJSON *a = cJSON_GetObjectItem(o, k);
    if (!cJSON_IsArray(a) || cJSON_GetArraySize(a) < 3) return def;
    return v3((float)cJSON_GetArrayItem(a, 0)->valuedouble, (float)cJSON_GetArrayItem(a, 1)->valuedouble, (float)cJSON_GetArrayItem(a, 2)->valuedouble);
}
static int typeIdx(const char *id) { for (int i = 0; i < NTYPES; i++) if (!strcmp(TYPES[i].id, id)) return i; return -1; }
static int attIdx(const char *id) { for (int i = 0; i < NATT; i++) if (!strcmp(ATT[i].id, id)) return i; return -1; }
static int espIdx(const char *id) { for (int i = 0; i < NESP; i++) if (!strcmp(ESP[i].id, id)) return i; return -1; }
static float efficacite(const char *att, const Espece *e) {
    int a = typeIdx(att); if (a < 0) return 1;
    float k = 1; for (int i = 0; i < e->ntypes; i++) { int d = typeIdx(e->types[i]); if (d >= 0) k *= TABLE[a][d]; }
    return k;
}

/* une forme de révolution (« tour ») : profil = [[y, r], ...] du bas vers le haut (comme tour() de tools/gen_animone3d.py) ;
   texture : u autour, v = (1 − y) x la hauteur ; les fonds à plat. Îlots de la peinture : 0 le tour, 1 le fond du bas, 2 celui du haut */
static int CTOUR_LOIN;            /* vu de loin (personnages) : un rang du profil sur deux */
static void cTour(Constr *c, M4 m, cJSON *profil, V3 col, float lum, int lon) {
    if (LUMN && lum > 0) lum = LUMN(m, col, lum);
    int n = cJSON_GetArraySize(profil); if (n < 2 || lon > 64) return;
    V3 L = m4axes(m); float rmax = 0, ymin = 1e9f, ymax = -1e9f;
    float Y[64], R[64]; if (n > 64) n = 64;
    for (int k = 0; k < n; k++) { cJSON *e = cJSON_GetArrayItem(profil, k);
        Y[k] = (float)cJSON_GetArrayItem(e, 0)->valuedouble; R[k] = (float)cJSON_GetArrayItem(e, 1)->valuedouble;
        rmax = fmaxf(rmax, R[k]); ymin = fminf(ymin, Y[k]); ymax = fmaxf(ymax, Y[k]); }
    if (CTOUR_LOIN && n > 4) { int j = 1; for (int k = 2; k < n - 1; k += 2, j++) { Y[j] = Y[k]; R[j] = R[k]; } Y[j] = Y[n - 1]; R[j] = R[n - 1]; n = j + 1; }
    float tour = PI * (L.x + L.z) * rmax;
    cIlot(1, -R[0] * L.x, -R[0] * L.z, R[0] * L.x, R[0] * L.z); cIlot(2, -R[n - 1] * L.x, -R[n - 1] * L.z, R[n - 1] * L.x, R[n - 1] * L.z);
    cIlot(0, 0, (1 - ymax) * L.y, tour, (1 - ymin) * L.y);
    V3 a[64], b[64];
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < lon; i++) b[i] = m4point(m, v3(sinf(2 * PI * i / lon) * R[k], Y[k], cosf(2 * PI * i / lon) * R[k]));
        if (k > 0) { float va = (1 - Y[k - 1]) * L.y, vb = (1 - Y[k]) * L.y; CIL = 0;
            for (int i = 0; i < lon; i++) {
                int j = (i + 1) % lon; float u0 = (float)i / lon * tour, u1 = (float)(i + 1) / lon * tour;
                if (R[k - 1] > 1e-4f) { float uv[6] = {u0, va, u1, va, u1, vb}; cTriUV(c, a[i], a[j], R[k] > 1e-4f ? b[j] : b[0], col, lum, uv); }
                if (R[k] > 1e-4f) { float uv[6] = {u0, va, u1, vb, u0, vb}; cTriUV(c, a[i], b[j], b[i], col, lum, uv); }
            } }
        memcpy(a, b, sizeof(V3) * lon);
    }
    for (int f = 0; f < 2; f++) { int k = f ? n - 1 : 0; float r = R[k]; if (r <= 1e-4f) continue;
        V3 ce = m4point(m, v3(0, Y[k], 0)); CIL = 1 + f;
        for (int i = 0; i < lon; i++) { int j = (i + 1) % lon;
            float si = sinf(2 * PI * i / lon), ci = cosf(2 * PI * i / lon), sj = sinf(2 * PI * j / lon), cj = cosf(2 * PI * j / lon);
            V3 p = m4point(m, v3(si * r, Y[k], ci * r)), q = m4point(m, v3(sj * r, Y[k], cj * r));
            float uv[6] = {0, 0, (f ? si : sj) * r * L.x, (f ? ci : cj) * r * L.z, (f ? sj : si) * r * L.x, (f ? cj : ci) * r * L.z};
            if (f) cTriUV(c, ce, p, q, col, lum, uv); else cTriUV(c, ce, q, p, col, lum, uv); } }
}

/* un modèle 3D décrit en formes simples (voir tools/modeles.py) */
static void construireModele(Constr *c, cJSON *modele, M4 base) {
    cJSON *f;
    cJSON_ArrayForEach(f, modele) {
        const char *forme = jstr(f, "forme", "sphere");
        V3 pos = jv3(f, "pos", v3(0, 0, 0)), taille = jv3(f, "taille", v3(.1f, .1f, .1f)), rot = jv3(f, "rot", v3(0, 0, 0));
        V3 col = couleurHex(jstr(f, "couleur", "#888888"));
        float lum = cJSON_IsTrue(cJSON_GetObjectItem(f, "lumineux")) ? 1 : 0;
        int miroir = cJSON_IsTrue(cJSON_GetObjectItem(f, "miroir"));
        texForme(f);                     /* « texture » / « rep » (textures.h), comme dans gen_animone3d.py */
        for (int k = 0; k <= miroir; k++) {
            V3 p = pos, r = rot; if (k) { p.x = -p.x; r.y = -r.y; r.z = -r.z; }
            M4 m = m4mul(base, transfo(p, r, taille));
            /* « detail » (tools/dessin3d.py) : « fin » = plus de facettes, « petit » = moins (comme le LOD 0 de gen_animone3d.py) */
            const char *det = jstr(f, "detail", "");
            int lon = 12, lat = 8, seg = 10;
            if (!strcmp(det, "fin")) { lon = 18; lat = 12; seg = 15; } else if (!strcmp(det, "petit")) { lon = 6; lat = 4; seg = 6; }
            if (!strcmp(forme, "cone")) cTronc(c, m, 1, 0, col, lum, seg);
            else if (!strcmp(forme, "cylindre")) cTronc(c, m, 1, 1, col, lum, seg);
            else if (!strcmp(forme, "boite")) cBoite(c, m, col, lum);
            else if (!strcmp(forme, "prisme")) cPrisme(c, m, col, lum);
            else if (!strcmp(forme, "tour") && cJSON_IsArray(cJSON_GetObjectItem(f, "profil"))) cTour(c, m, cJSON_GetObjectItem(f, "profil"), col, lum, lon + 2);
            else cSphere(c, m, col, lum, lon, lat);
        }
    }
    texFin();
}

/* ---- les modèles à la demande : 461 Animones ne tiennent pas tous en mémoire (Switch) ----
   espece(i) lit le modèle (animones3d/<id>.glb, sinon les formes simples du .json) et l'image 2D la première fois ;
   au-delà de ESP_GARDES modèles lus, celui qui n'a pas servi depuis le plus longtemps est oublié. */
#define ESP_GARDES 24
static unsigned IMAGE_NO = 10;       /* le numéro de l'image en cours (main.c) */
static int ESP_LUS;
static void especeOublier(Espece *e) {
    if (!e->charge) return;
    modeleLiberer(&e->modele); if (e->image.tex) glDeleteTextures(1, &e->image.tex);
    memset(&e->image, 0, sizeof e->image); e->charge = 0; e->glb = 0; e->triangles = 0; ESP_LUS--;
}
static void especeLire(Espece *e) {
    while (ESP_LUS >= ESP_GARDES) {        /* de la place : on oublie les plus anciens qui n'ont pas servi ces 2 dernières images */
        Espece *vieux = NULL;
        for (int i = 0; i < NESP; i++) if (ESP[i].charge && ESP[i].vu + 2 < IMAGE_NO && (!vieux || ESP[i].vu < vieux->vu)) vieux = &ESP[i];
        if (!vieux) break;
        especeOublier(vieux);
    }
    char g[96]; snprintf(g, sizeof g, "animones3d/%s.glb", e->id);
    e->triangles = modeleCharger(g, &e->modele); e->glb = e->triangles > 0;
    if (!e->glb) {
        snprintf(g, sizeof g, "animones/%s.json", e->id); cJSON *j = lireJSON(g);
        if (j && cJSON_GetArraySize(cJSON_GetObjectItem(j, "modele")) > 0) {
            Constr c = {0}; construireModele(&c, cJSON_GetObjectItem(j, "modele"), m4id()); e->triangles = c.n / 3; e->modele.mesh = envoyer(&c);
        }
        cJSON_Delete(j);
    }
    snprintf(g, sizeof g, "animones2d/%s.png", e->id); e->image = imageCharger(g);
    if (!e->modele.mesh.n && !e->image.tex) SDL_Log("%s : ni modèle 3D, ni image 2D", e->id);
    e->charge = 1; ESP_LUS++;
}
static Espece *espece(int i) {
    if (i < 0 || i >= NESP) i = 0;
    Espece *e = &ESP[i];
    if (!e->charge) especeLire(e);
    e->vu = IMAGE_NO;
    return e;
}

/* un Animone dans la scène : son modèle 3D, sinon son image 2D sur un panneau (repli), à la place et à la taille de m */
static void dessinerEspece(const Espece *e, M4 m, const Lecteur *l, int niveau, float r, float g, float b, float a) {
    if (e->modele.mesh.n) { dessinerModele(&e->modele, m, l, niveau, r, g, b, a); return; }
    float h = vlen(v3(m.m[4], m.m[5], m.m[6]));   /* la taille : l'échelle de l'axe vertical (le modèle fait environ 1 m) */
    dessinerPanneau(&e->image, v3(m.m[12], m.m[13], m.m[14]), h * 1.1f, r, g, b, a);
}
static void contenuCharger(void) {
    cJSON *t = lireJSON("types.json"), *o;
    if (t) {
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(t, "types")) if (NTYPES < MAX_TYPES) {
            Type *ty = &TYPES[NTYPES++];
            snprintf(ty->id, sizeof ty->id, "%s", jstr(o, "id", "?")); snprintf(ty->nom, sizeof ty->nom, "%s", jstr(o, "nom", ty->id));
            ty->couleur = couleurHex(jstr(o, "couleur", "#999999"));
        }
        for (int i = 0; i < MAX_TYPES; i++) for (int j = 0; j < MAX_TYPES; j++) TABLE[i][j] = 1;
        cJSON *tab = cJSON_GetObjectItem(t, "table");
        cJSON_ArrayForEach(o, tab) { int a = typeIdx(o->string); cJSON *d;
            if (a >= 0) cJSON_ArrayForEach(d, o) { int b = typeIdx(d->string); if (b >= 0) TABLE[a][b] = (float)d->valuedouble; } }
        cJSON_Delete(t);
    }
    cJSON *at = lireJSON("attaques.json");
    if (at) {
        cJSON_ArrayForEach(o, at) if (NATT < MAX_ATT) {
            Attaque *a = &ATT[NATT++];
            snprintf(a->id, sizeof a->id, "%s", jstr(o, "id", "?")); snprintf(a->nom, sizeof a->nom, "%s", jstr(o, "nom", a->id));
            snprintf(a->type, sizeof a->type, "%s", jstr(o, "type", "douceur")); snprintf(a->effet, sizeof a->effet, "%s", jstr(o, "effet", ""));
            snprintf(a->desc, sizeof a->desc, "%s", jstr(o, "description", ""));
            a->puissance = (int)jnum(o, "puissance", 0); a->precision = (int)jnum(o, "precision", 100);
            a->chance = (int)jnum(o, "chance", a->puissance > 0 ? 30 : 100);       /* comme Animone 2D */
            a->prio = (int)clampf((float)jnum(o, "priorite", 0), -3, 3); snprintf(a->anim, sizeof a->anim, "%s", jstr(o, "anim", ""));
        }
        cJSON_Delete(at);
    }
    cJSON *liste = lireJSON("animones/liste.json");
    if (liste) {
        cJSON_ArrayForEach(o, liste) if (NESP < MAX_ESP && cJSON_IsString(o)) {
            char nom[80]; snprintf(nom, sizeof nom, "animones/%s.json", o->valuestring);
            cJSON *j = lireJSON(nom); if (!j) continue;
            Espece *e = &ESP[NESP++]; memset(e, 0, sizeof *e);
            snprintf(e->id, sizeof e->id, "%s", jstr(j, "id", o->valuestring)); snprintf(e->nom, sizeof e->nom, "%s", jstr(j, "nom", e->id));
            snprintf(e->desc, sizeof e->desc, "%s", jstr(j, "description", ""));
            cJSON *ty; cJSON_ArrayForEach(ty, cJSON_GetObjectItem(j, "types")) if (e->ntypes < 2) snprintf(e->types[e->ntypes++], 24, "%s", ty->valuestring);
            cJSON *s = cJSON_GetObjectItem(j, "stats");
            e->pv = (int)jnum(s, "pv", 40); e->atq = (int)jnum(s, "atq", 40); e->def = (int)jnum(s, "def", 40); e->vit = (int)jnum(s, "vit", 40);
            { cJSON *ev = cJSON_GetObjectItem(j, "evolution");
              e->evoNiv = (int)jnum(ev, "niveau", 0); e->evoAmi = cJSON_IsTrue(cJSON_GetObjectItem(ev, "amitie"));
              snprintf(e->evoVers, sizeof e->evoVers, "%s", jstr(ev, "vers", "")); snprintf(e->evoObjet, sizeof e->evoObjet, "%s", jstr(ev, "objet", "")); }
            e->talent = talentIdx(jstr(j, "talent", ""));
            snprintf(e->squelette, sizeof e->squelette, "%s", jstr(j, "squelette", "")); snprintf(e->habitat, sizeof e->habitat, "%s", jstr(j, "habitat", ""));
            e->monture = cJSON_IsTrue(cJSON_GetObjectItem(j, "monture"));
            { cJSON *ng = cJSON_GetObjectItem(j, "nage"); e->nage = ng ? cJSON_IsTrue(ng) : 0;
              if (!ng) for (int k = 0; k < e->ntypes; k++) if (!strcmp(e->types[k], "onde")) e->nage = 1; }   /* un Animone Onde nage */
            e->capture = (int)jnum(j, "capture", 45); e->xp = (int)jnum(j, "xp", 60); e->echelle = (float)jnum(j, "echelle", 1);
            cJSON *a; cJSON_ArrayForEach(a, cJSON_GetObjectItem(j, "attaques")) if (e->natt < 12) {
                int k = attIdx(jstr(a, "id", "")); if (k < 0) continue;
                e->att[e->natt].niveau = (int)jnum(a, "niveau", 1); e->att[e->natt].att = k; e->natt++;
            }
            cJSON_Delete(j);
        }
        cJSON_Delete(liste);
    }
    JEU = lireJSON("jeu.json");
    if (!JEU) JEU = cJSON_CreateObject();
    SDL_Log("contenu : %d types, %d attaques, %d Animones (modèles lus à la demande)", NTYPES, NATT, NESP);
}
