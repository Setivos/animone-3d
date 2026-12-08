/* jeu.h — la partie : l'équipe d'Animones, les Bulles, où l'on est ; la sauvegarde (sauvegarde.json) */
#pragma once

typedef struct {
    int esp, niv, xp, pv, pvmax, atq, def, vit;
    int att[4], natt;
    char surnom[32];
    int etat, etatT;       /* un état (ET_POISON…) qui reste après le combat ; etatT : les tours de sommeil ou de confusion */
} Mon;
enum { ET_AUCUN, ET_POISON, ET_SOMMEIL, ET_PARA, ET_BRULURE, ET_GEL, ET_CONFUS };
typedef struct {
    Mon equipe[6]; int n;
    int bulles;
    char carte[40]; float x, z, angle;
    int vus[MAX_ESP], attrapes[MAX_ESP];
    int combats, victoires;
} Partie;
static Partie P;

static int xpPourNiveau(int n) { return regleXpNiveau(n); }   /* regles.h : les règles d'Animone 2D */
static void calculerStats(Mon *m) {
    Espece *e = &ESP[m->esp];
    int ancien = m->pvmax;
    m->pvmax = reglePv(e->pv, m->niv);
    m->atq = regleStat(e->atq, m->niv); m->def = regleStat(e->def, m->niv); m->vit = regleStat(e->vit, m->niv);
    m->pv += m->pvmax - ancien; if (m->pv > m->pvmax) m->pv = m->pvmax; if (m->pv < 0) m->pv = 0;
}
/* les 4 dernières attaques apprises à ce niveau */
static void apprendre(Mon *m) {
    Espece *e = &ESP[m->esp]; m->natt = 0;
    for (int i = 0; i < e->natt; i++) if (e->att[i].niveau <= m->niv) {
        if (m->natt == 4) { memmove(m->att, m->att + 1, sizeof(int) * 3); m->natt = 3; }
        m->att[m->natt++] = e->att[i].att;
    }
}
static Mon nouveauMon(int esp, int niv) {
    Mon m; memset(&m, 0, sizeof m);
    m.esp = esp; m.niv = niv; m.xp = xpPourNiveau(niv); calculerStats(&m); m.pv = m.pvmax; apprendre(&m);
    snprintf(m.surnom, sizeof m.surnom, "%s", ESP[esp].nom);
    return m;
}
static void soignerEquipe(void) { for (int i = 0; i < P.n; i++) { P.equipe[i].pv = P.equipe[i].pvmax; P.equipe[i].etat = 0; } }
static int premierDebout(void) { for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0) return i; return -1; }

/* ---- sauvegarde ---- */
static int sauvegarder(void) {
    cJSON *j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "version", 1);
    cJSON_AddStringToObject(j, "carte", P.carte);
    cJSON_AddNumberToObject(j, "x", P.x); cJSON_AddNumberToObject(j, "z", P.z); cJSON_AddNumberToObject(j, "angle", P.angle);
    cJSON_AddNumberToObject(j, "bulles", P.bulles);
    cJSON_AddNumberToObject(j, "combats", P.combats); cJSON_AddNumberToObject(j, "victoires", P.victoires);
    cJSON *eq = cJSON_AddArrayToObject(j, "equipe");
    for (int i = 0; i < P.n; i++) {
        Mon *m = &P.equipe[i]; cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "animone", ESP[m->esp].id); cJSON_AddStringToObject(o, "surnom", m->surnom);
        cJSON_AddNumberToObject(o, "niveau", m->niv); cJSON_AddNumberToObject(o, "xp", m->xp); cJSON_AddNumberToObject(o, "pv", m->pv);
        if (m->etat) cJSON_AddNumberToObject(o, "etat", m->etat);
        cJSON_AddItemToArray(eq, o);
    }
    cJSON *vu = cJSON_AddArrayToObject(j, "vus"), *pris = cJSON_AddArrayToObject(j, "attrapes");
    for (int i = 0; i < NESP; i++) {
        if (P.vus[i]) cJSON_AddItemToArray(vu, cJSON_CreateString(ESP[i].id));
        if (P.attrapes[i]) cJSON_AddItemToArray(pris, cJSON_CreateString(ESP[i].id));
    }
    char *t = cJSON_Print(j); int ok = ecrireDonnee("sauvegarde.json", t);
    free(t); cJSON_Delete(j);
    return ok;
}
static int charger(void) {
    char *t = lireDonnee("sauvegarde.json"); if (!t) return 0;
    cJSON *j = cJSON_Parse(t); free(t); if (!j) return 0;
    memset(&P, 0, sizeof P);
    snprintf(P.carte, sizeof P.carte, "%s", jstr(j, "carte", "bourg-trefle"));
    P.x = (float)jnum(j, "x", 10); P.z = (float)jnum(j, "z", 10); P.angle = (float)jnum(j, "angle", 0);
    P.bulles = (int)jnum(j, "bulles", 5); P.combats = (int)jnum(j, "combats", 0); P.victoires = (int)jnum(j, "victoires", 0);
    cJSON *o;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "equipe")) if (P.n < 6) {
        int e = espIdx(jstr(o, "animone", "")); if (e < 0) continue;
        Mon m = nouveauMon(e, (int)jnum(o, "niveau", 5));
        m.xp = (int)jnum(o, "xp", m.xp); m.pv = (int)clampf((float)jnum(o, "pv", m.pvmax), 0, (float)m.pvmax);
        m.etat = (int)clampf((float)jnum(o, "etat", 0), 0, ET_CONFUS); if (m.etat == ET_SOMMEIL || m.etat == ET_CONFUS) m.etat = 0;
        snprintf(m.surnom, sizeof m.surnom, "%s", jstr(o, "surnom", ESP[e].nom));
        P.equipe[P.n++] = m;
    }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "vus")) { int e = espIdx(o->valuestring ? o->valuestring : ""); if (e >= 0) P.vus[e] = 1; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "attrapes")) { int e = espIdx(o->valuestring ? o->valuestring : ""); if (e >= 0) P.attrapes[e] = 1; }
    cJSON_Delete(j);
    return P.n > 0;
}
static int sauvegardeExiste(void) { char *t = lireDonnee("sauvegarde.json"); if (!t) return 0; free(t); return 1; }
