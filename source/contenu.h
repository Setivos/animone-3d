/* contenu.h — lire le contenu (les .json de contenu/) : types, attaques, Animones et leurs modèles 3D */
#pragma once
#include "cJSON.h"

#define MAX_TYPES 16
#define MAX_ATT 256
#define MAX_ESP 480       /* les 461 Animones d'Animone 2D */
typedef struct { char id[24], nom[32]; V3 couleur; } Type;
typedef struct { char id[32], nom[40], type[24], effet[16], desc[140], anim[20]; int puissance, precision, chance, prio; } Attaque;   /* anim : l'effet visuel (effets.h) */
typedef struct { int niveau, att; } AttNiveau;
typedef struct {
    char id[32], nom[32], desc[200], types[2][24]; int ntypes;
    int pv, atq, def, vit, capture, xp;
    AttNiveau att[12]; int natt;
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

/* un modèle 3D décrit en formes simples (voir tools/modeles.py) */
static void construireModele(Constr *c, cJSON *modele, M4 base) {
    cJSON *f;
    cJSON_ArrayForEach(f, modele) {
        const char *forme = jstr(f, "forme", "sphere");
        V3 pos = jv3(f, "pos", v3(0, 0, 0)), taille = jv3(f, "taille", v3(.1f, .1f, .1f)), rot = jv3(f, "rot", v3(0, 0, 0));
        V3 col = couleurHex(jstr(f, "couleur", "#888888"));
        float lum = cJSON_IsTrue(cJSON_GetObjectItem(f, "lumineux")) ? 1 : 0;
        int miroir = cJSON_IsTrue(cJSON_GetObjectItem(f, "miroir"));
        for (int k = 0; k <= miroir; k++) {
            V3 p = pos, r = rot; if (k) { p.x = -p.x; r.y = -r.y; r.z = -r.z; }
            M4 m = m4mul(base, transfo(p, r, taille));
            if (!strcmp(forme, "cone")) cTronc(c, m, 1, 0, col, lum, 10);
            else if (!strcmp(forme, "cylindre")) cTronc(c, m, 1, 1, col, lum, 10);
            else if (!strcmp(forme, "boite")) cBoite(c, m, col, lum);
            else cSphere(c, m, col, lum, 12, 8);
        }
    }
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
