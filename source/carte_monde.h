/* carte_monde.h — la carte du monde, comme Animone 2D (zones.h) : contenu/monde.json (régions, zones, « voyage »).
   Chaque zone est une pastille (village, route, forêt, grotte, lac, plage, montagne, ligue), reliée à ses voisines par
   les passages des cartes ; on y voit où l'on est, ce qu'on a visité, et sa fiche : ses Animones (vus / attrapés),
   leurs niveaux, son arène. Avec un Animone Brise dans l'équipe, A sur une zone déjà visitée : on s'y envole.
   Une zone « parent » (une maison dans un village) n'est pas dessinée : elle compte pour son village. */
#pragma once
static int vsTendance(const char *carte);   /* vivant.h : la tendance des Animones d'une zone (le monde vivant) */

#define CM_MAX 256
typedef struct {
    char carte[40], nom[48], icone[16], parent[40], arene[24], info[120];
    float x, y; V3 coul; int voyage, ax, ay, region, secret;
    int nesp; short esp[28]; unsigned char mom[28]; int nmin, nmax;
    int nliens; unsigned char liens[12]; int nvois; unsigned char vois[20];      /* liens : les zones de la carte ; vois : toutes les cartes où mènent ses passages (quetes3d.h) */
    int gardien; short gEsp; char gCle[48], recompense[40];   /* le drapeau de son gardien battu ; le cadeau quand tout est attrapé */
} ZoneM;
static struct {
    ZoneM z[CM_MAX]; int n, charge; char voyageType[24]; int voyageLibre;
    struct { int id; char nom[40], image[40]; V3 coul; } reg[6]; int nreg, region, illustree;      /* les régions ; celle qu'on regarde (onglets L / R) */
    int sel; float t; char msg[120]; float msgT;
} CM;
static int cmIdx(const char *carte) { for (int i = 0; i < CM.n; i++) if (!strcmp(CM.z[i].carte, carte)) return i; return -1; }
static const char *vvVillageDe(const char *chez);      /* vie_village.h */
static int cmMontree(const char *carte) {         /* une maison : on montre son village */
    int i = cmIdx(carte); if (i < 0 && !strncmp(carte, "chez-", 5)) i = cmIdx(vvVillageDe(carte));      /* la maison d'un habitant */
    for (int k = 0; k < 4 && i >= 0 && CM.z[i].parent[0]; k++) { int p = cmIdx(CM.z[i].parent); if (p < 0) break; i = p; }
    return i;
}
static void cmAjoutEsp(ZoneM *z, int e, int mom) {
    for (int k = 0; k < z->nesp; k++) if (z->esp[k] == e) { if (z->mom[k] != mom) z->mom[k] = 0; return; }
    if (z->nesp < 28) { z->esp[z->nesp] = (short)e; z->mom[z->nesp] = (unsigned char)mom; z->nesp++; }
}
static void carteMondeCharger(void) {
    if (CM.charge) return;
    CM.charge = 1; CM.n = 0; snprintf(CM.voyageType, sizeof CM.voyageType, "brise");
    cJSON *j = lireJSON("monde.json"), *it; if (!j) return;
    snprintf(CM.voyageType, sizeof CM.voyageType, "%s", jstr(j, "voyageType", "brise"));
    CM.voyageLibre = cJSON_IsTrue(cJSON_GetObjectItem(j, "voyageLibre"));
    CM.nreg = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "regions")) if (CM.nreg < 6) {
        CM.reg[CM.nreg].id = (int)jnum(it, "id", CM.nreg + 1); snprintf(CM.reg[CM.nreg].image, 40, "%s", jstr(it, "image", "")); CM.reg[CM.nreg].coul = couleurHex(jstr(it, "couleur", "#cfe8b8"));
        snprintf(CM.reg[CM.nreg++].nom, 40, "%s", jstr(it, "nom", "")); }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "zones")) if (CM.n < CM_MAX) {
        ZoneM *z = &CM.z[CM.n]; memset(z, 0, sizeof *z);
        snprintf(z->carte, sizeof z->carte, "%s", jstr(it, "carte", "")); if (!z->carte[0]) continue;
        z->x = (float)jnum(it, "x", 0); z->y = (float)jnum(it, "y", 0); z->coul = couleurHex(jstr(it, "couleur", "#bfe3a8"));
        snprintf(z->icone, sizeof z->icone, "%s", jstr(it, "icone", "route")); snprintf(z->parent, sizeof z->parent, "%s", jstr(it, "parent", ""));
        snprintf(z->arene, sizeof z->arene, "%s", jstr(it, "arene", "")); snprintf(z->info, sizeof z->info, "%s", jstr(it, "info", ""));
        snprintf(z->recompense, sizeof z->recompense, "%s", jstr(it, "recompense", ""));
        z->voyage = cJSON_IsTrue(cJSON_GetObjectItem(it, "voyage")) || jnum(it, "voyage", 0) > 0; z->region = (int)jnum(it, "region", 1); z->secret = cJSON_IsTrue(cJSON_GetObjectItem(it, "secret"));
        cJSON *ar = cJSON_GetObjectItem(it, "arrivee"); z->ax = z->ay = -1;
        if (cJSON_GetArraySize(ar) == 2) { z->ax = cJSON_GetArrayItem(ar, 0)->valueint; z->ay = cJSON_GetArrayItem(ar, 1)->valueint; }
        CM.n++;
    }
    cJSON_Delete(j);
    { cJSON *t = lireJSON("theme.json"); CM.illustree = !cJSON_IsFalse(cJSON_GetObjectItem(t, "carteIllustree")); cJSON_Delete(t); }      /* atelier → Thème */
    for (int i = 0; i < CM.n; i++) {       /* ce que contient chaque carte : son nom, ses Animones, ses passages, son gardien */
        ZoneM *z = &CM.z[i]; char n[80]; snprintf(n, sizeof n, "cartes/%s.json", z->carte);
        cJSON *m = lireJSON(n); if (!m) { snprintf(z->nom, sizeof z->nom, "%s", z->carte); continue; }
        snprintf(z->nom, sizeof z->nom, "%s", jstr(m, "nom", z->carte));
        int moi = cmMontree(z->carte); ZoneM *zm = moi >= 0 ? &CM.z[moi] : z;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(m, "rencontres")) {
            int e = espIdx(jstr(it, "animone", "")); if (e < 0) continue;
            const char *mo = jstr(it, "moment", ""); int mom = jstr(it, "date", "")[0] ? RM_DATE : 0;
            for (int k = 1; k < 7 && mo[0]; k++) if (strstr(mo, RM_NOMS[k])) mom = k;
            cmAjoutEsp(zm, e, mom);
            int a = (int)jnum(it, "min", 1), b = (int)jnum(it, "max", a);
            if (!zm->nmin || a < zm->nmin) zm->nmin = a; if (b > zm->nmax) zm->nmax = b;
        }
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(m, "habitants")) if (cJSON_GetObjectItem(it, "animone")) {
            int e = espIdx(jstr(it, "animone", ""));
            if (!cJSON_IsTrue(cJSON_GetObjectItem(it, "gardien"))) { if (e >= 0) cmAjoutEsp(zm, e, 0); }      /* un gardien ne compte pas */
            else if (!zm->gardien) { zm->gardien = 1; zm->gEsp = (short)e; snprintf(zm->gCle, sizeof zm->gCle, "%s", jstr(it, "drapeau", "")); } }
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(m, "passages")) {
            { int v = cmIdx(jstr(it, "carte", "")), deja = v < 0 || z->nvois >= 20; for (int q = 0; q < z->nvois; q++) deja |= z->vois[q] == v; if (!deja) z->vois[z->nvois++] = (unsigned char)v; }
            int k = cmMontree(jstr(it, "carte", "")); if (k < 0 || moi < 0 || k == moi) continue;
            int dup = 0; for (int q = 0; q < zm->nliens; q++) dup |= zm->liens[q] == k;
            if (!dup && zm->nliens < 12) zm->liens[zm->nliens++] = (unsigned char)k;
        }
        cJSON_Delete(m);
    }
}
static int cmVisitee(int i) {
    char d[64]; snprintf(d, sizeof d, "visite:%s", CM.z[i].carte); if (aDrap(d)) return 1;
    for (int k = 0; k < CM.n; k++) if (CM.z[k].parent[0] && cmMontree(CM.z[k].carte) == i) { snprintf(d, sizeof d, "visite:%s", CM.z[k].carte); if (aDrap(d)) return 1; }
    return 0;
}
/* sur la carte : pas une maison, de la région montrée, visitée ou voisine d'une zone visitée (sauf les secrètes) */
static int cmVisible(int i) {
    if (CM.z[i].parent[0] || CM.z[i].region != CM.region) return 0;
    if (cmVisitee(i)) return 1;
    if (CM.z[i].secret) return 0;
    for (int k = 0; k < CM.n; k++) if (!CM.z[k].parent[0]) for (int q = 0; q < CM.z[k].nliens; q++) if (CM.z[k].liens[q] == i && cmVisitee(k)) return 1;
    return 0;
}
/* un onglet par région où l'on a déjà mis les pieds (la Vallée toujours) */
static int cmRegionVue(int r) { if (r == 1) return 1; for (int i = 0; i < CM.n; i++) if (!CM.z[i].parent[0] && CM.z[i].region == r && cmVisitee(i)) return 1; return 0; }
static void cmRegionVers(int r) {
    CM.region = r; int ici = cmMontree(C.id);
    if (ici >= 0 && cmVisible(ici)) { CM.sel = ici; return; }
    for (int k = 1; k >= 0; k--) for (int i = 0; i < CM.n; i++) if (cmVisible(i) && (!k || cmVisitee(i))) { CM.sel = i; return; }
}
static int cmVoleur(void) { for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0 && aLeType(&P.equipe[i], CM.voyageType)) return i; return -1; }
static int cmEscale(int i) { return cmVisitee(i) && (CM.z[i].voyage || (CM.voyageLibre && !CM.z[i].secret)); }
/* une zone dont on a attrapé tous les Animones : une étoile, et sa récompense une seule fois (comme Animone 2D) */
static void zonesRecompenses(void) {
    for (int i = 0; i < CM.n; i++) {
        ZoneM *z = &CM.z[i]; if (z->parent[0] || !z->nesp) continue;
        int p = 0; for (int k = 0; k < z->nesp; k++) p += P.attrapes[z->esp[k]] != 0;
        char d[64]; snprintf(d, sizeof d, "zone-complete:%s", z->carte); if (p < z->nesp || aDrap(d)) continue;
        poserDrap(d); char id[32] = ""; int n = 1;
        snprintf(CM.msg, sizeof CM.msg, "Zone complète : %s !", z->nom); CM.msgT = 3.5f;
        if (z->recompense[0]) { sscanf(z->recompense, "%31[^:]:%d", id, &n); if (objetDe(id) && n > 0) { size_t l = strlen(CM.msg); sacAjouter(id, n); snprintf(CM.msg + l, sizeof CM.msg - l, " Cadeau : %s x%d", objetNom(id), n); } }
        sfx_level();
    }
}
static void carteMondeOuvrir(void) {
    carteMondeCharger(); MN.page = PG_CARTE; CM.t = 0; CM.msgT = 0; zonesRecompenses();
    CM.sel = cmMontree(C.id); CM.region = CM.sel >= 0 ? CM.z[CM.sel].region : C.region; if (CM.sel < 0 || !cmVisible(CM.sel)) for (CM.sel = 0; CM.sel < CM.n && !cmVisible(CM.sel); CM.sel++) ;
    if (CM.sel >= CM.n) CM.sel = 0;
}
