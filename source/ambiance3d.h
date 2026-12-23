#pragma once
/* ambiance3d.h — la musique et les sons d'ambiance selon le lieu, la saison, l'heure et la météo (steve, 2026-12-23).
   contenu/sons3d.json, réglé dans l'atelier → Ambiances et musiques (serveur/atelier3d/ambiances.js) :
   - « lieux » : dans l'ordre, le premier qui va est le lieu de la carte ({id, nom, cartes: ["bourg-*"], ambiances, regions}) ;
   - « musiques » : des règles {lieux, saisons, moment (jour / nuit), meteo, musique} : la première qui va donne la musique. La musique
     propre à une carte (« musique » de la carte) et celle choisie pour un moment (jeu.json → musiques) passent avant ;
   - « ambiances » : des règles pareilles, toutes celles qui vont sonnent ensemble : « boucle » + « vol » (« pres »: "eau" = plus fort au bord de
     l'eau), et « sons » tirés au hasard toutes les « de » à « a » secondes ;
   - « moments » : la musique du duel de cartes et des jeux de la Place des Jeux (musiqueMoment).
   Les saisons sont celles du décor (saisons3d.h : ids de saisons3d.json). Dort pendant les tests sauf AMB.force. Inclus par audio3d.h. */

#define NREGLES 48
static struct { int force, gen; char lieu[24], carte[40], saisons[160], meteo[24]; float t, but[NBOUCLES], suiv[NREGLES], eau, eauT; char boucles[NBOUCLES][40]; int nsons; } AMB = {.gen = -1};

/* « bourg-* », « *-du-lac », « ferme » : le nom d'une carte va-t-il ? */
static int motifVa(const char *m, const char *s) {
    if (!*m) return !*s;
    if (*m == '*') { do if (motifVa(m + 1, s)) return 1; while (*s++); return 0; }
    return *m == *s && motifVa(m + 1, s + 1);
}
static int listeA(cJSON *l, const char *id) { cJSON *e; cJSON_ArrayForEach(e, l) if (cJSON_IsString(e) && !strcmp(e->valuestring, id)) return 1; return 0; }
static const char *lieuIci(void) {
    if (AMB.gen == contenuGen && !strcmp(AMB.carte, C.id)) return AMB.lieu;
    AMB.gen = contenuGen; snprintf(AMB.carte, sizeof AMB.carte, "%s", C.id); AMB.lieu[0] = 0; memset(AMB.suiv, 0, sizeof AMB.suiv);
    cJSON *l, *e; cJSON_ArrayForEach(l, sons3dJ("lieux")) {
        cJSON *c = cJSON_GetObjectItem(l, "cartes"), *a = cJSON_GetObjectItem(l, "ambiances"), *r = cJSON_GetObjectItem(l, "regions"); int va = listeA(a, C.ambNom), re = !cJSON_GetArraySize(r);
        cJSON_ArrayForEach(e, c) if (cJSON_IsString(e) && motifVa(e->valuestring, C.id)) va = 1;
        cJSON_ArrayForEach(e, r) re |= e->valueint == C.region;
        if (va && re) { snprintf(AMB.lieu, sizeof AMB.lieu, "%s", jstr(l, "id", "")); break; }
    }
    return AMB.lieu;
}
/* les saisons ouvertes ici : « noel,hiver » (dans une maison : celles de la date) */
static void saisonsIci(char *b, size_t n) {
    b[0] = 0; if (!SAISON_OPT || (AUTOTEST && !SD.force[0]) || !strcmp(SD.choix, "non")) return;
    saisonsLire(); cJSON *s; cJSON_ArrayForEach(s, cJSON_GetObjectItem(SD.j, "saisons"))
        if (C.interieur ? saisonDateOuverte(s) : saisonIci(s, SD.choix)) { size_t l = strlen(b); snprintf(b + l, n - l, "%s%s", l ? "," : "", jstr(s, "id", "?")); }
}
static int regleVa(cJSON *r) {
    cJSON *l = cJSON_GetObjectItem(r, "lieux"), *s = cJSON_GetObjectItem(r, "saisons"), *e; const char *m = jstr(r, "moment", ""), *w = jstr(r, "meteo", "");
    if (cJSON_IsFalse(cJSON_GetObjectItem(r, "actif"))) return 0;
    if (cJSON_GetArraySize(l) && !listeA(l, lieuIci())) return 0;
    if (cJSON_GetArraySize(s)) { int ok = 0; cJSON_ArrayForEach(e, s) ok |= cJSON_IsString(e) && dansListe(AMB.saisons, e->valuestring); if (!ok) return 0; }
    if (m[0] && (strcmp(m, "nuit") == 0) != (estNuit() != 0)) return 0;
    const char *t = AMB.meteo;
    if (!strcmp(w, "beau")) return !strcmp(t, "") || !strcmp(t, "petales") || !strcmp(t, "lucioles") || !strcmp(t, "feuilles");
    return !w[0] || !strcmp(w, t) || (!strcmp(w, "pluie") && !strcmp(t, "orage"));
}
static void ambianceLieu(void) { saisonsIci(AMB.saisons, sizeof AMB.saisons); if (!C.interieur) snprintf(AMB.meteo, sizeof AMB.meteo, "%s", C.meteo); }   /* dans une maison : le temps qu'il faisait dehors */
/* la musique des règles pour cette carte, « » si aucune ne va */
static const char *musiqueRegle(void) {
    if (AUTOTEST && !AMB.force) return "";
    ambianceLieu(); cJSON *r; cJSON_ArrayForEach(r, sons3dJ("musiques")) if (regleVa(r) && jstr(r, "musique", "")[0]) return jstr(r, "musique", "");
    return "";
}
/* la musique d'un moment à part (duel, course…) : celle de sons3d.json, sinon l'ancienne */
static void musiqueMoment(const char *cle, int defaut) {
    const char *m = jstr(sons3dJ("moments"), cle, ""); musReprendre = 0; setSongNom(m, defaut);
}
/* à quelle distance est l'eau la plus proche ? 1 = juste à côté, 0 = à plus de 7 cases */
static float eauProche(float x, float z) {
    float d2 = 50; int cx = (int)floorf(x), cz = (int)floorf(z);
    for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) { int a = cx + i, b = cz + j; if (a < 0 || b < 0 || a >= C.L || b >= C.H || !solEau(C.sol[b][a])) continue; float dx = a + .5f - x, dz = b + .5f - z, d = dx * dx + dz * dz; if (d < d2) d2 = d; }
    float d = sqrtf(d2); return d >= 7 ? 0 : d <= 1.5f ? 1 : 1 - (d - 1.5f) / 5.5f;
}
/* chaque image : k = le volume voulu (1 dans le monde, moins derrière un menu, 0 en combat), petits = les petits sons aussi */
static void ambianceMaj(float dt, float k, int petits, float x, float z) {
    if (AUTOTEST && !AMB.force) return;
    if ((AMB.eauT -= dt) <= 0) { AMB.eauT = .3f; AMB.eau = k > 0 ? eauProche(x, z) : 0; }
    int recalcule = (AMB.t -= dt) <= 0, i = 0; if (recalcule) { AMB.t = .5f; if (k > 0) ambianceLieu(); }
    char nom[NBOUCLES][40]; float vol[NBOUCLES]; int n = 0; float g = sons3dVol("ambiance", 1) * k; cJSON *r;
    if (!recalcule && !petits) return;
    if (k > 0) cJSON_ArrayForEach(r, sons3dJ("ambiances")) {
        int no = i++; if (no >= NREGLES || !regleVa(r)) { if (no < NREGLES) AMB.suiv[no] = 0; continue; }
        const char *b = jstr(r, "boucle", ""); float v = clampf((float)jnum(r, "vol", 1), 0, 3) * (!strcmp(jstr(r, "pres", ""), "eau") ? AMB.eau : 1);
        if (recalcule && b[0] && v > .01f) { int q = 0; while (q < n && strcmp(nom[q], b)) q++;
            if (q < n) vol[q] = fmaxf(vol[q], v * bruitVolume(b) * g); else if (n < NBOUCLES) { snprintf(nom[n], 40, "%s", b); vol[n++] = v * bruitVolume(b) * g; } }
        cJSON *l = cJSON_GetObjectItem(r, "sons"); int ns = cJSON_GetArraySize(l); if (!petits || ns < 1) continue;
        float de = clampf((float)jnum(r, "de", 5), .5f, 600), a = fmaxf(de, clampf((float)jnum(r, "a", 12), .5f, 600));
        if (AMB.suiv[no] <= 0) { AMB.suiv[no] = de * .3f + natAlea() * a; continue; }                /* le premier vient un peu plus tôt */
        if ((AMB.suiv[no] -= dt) > 0) continue;
        AMB.suiv[no] = de + natAlea() * (a - de); const char *s = cJSON_GetStringValue(cJSON_GetArrayItem(l, (int)(natAlea() * ns) % ns));
        if (s && v > .02f && bruitPlace(s, v * (.45f + natAlea() * .55f) * g * ambVol / fmaxf(fxVol, .05f), natAlea() * 1.6f - .8f, .94f + natAlea() * .12f)) AMB.nsons++;
    }
    if (!recalcule) return;
    for (int c = 0; c < NBOUCLES; c++) if (CAN[c].d) { int q = 0; while (q < n && strcmp(nom[q], CAN[c].nom)) q++; if (q == n) CAN[c].but = 0; }
    for (int q = 0; q < n; q++) boucleRegler(nom[q], vol[q]);
}
