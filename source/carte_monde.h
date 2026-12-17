/* carte_monde.h — la carte du monde, comme Animone 2D (zones.h) : contenu/monde.json (régions, zones, « voyage »).
   Chaque zone est une pastille (village, route, forêt, grotte, lac, plage, montagne, ligue), reliée à ses voisines par
   les passages des cartes ; on y voit où l'on est, ce qu'on a visité, et sa fiche : ses Animones (vus / attrapés),
   leurs niveaux, son arène. Avec un Animone Brise dans l'équipe, A sur une zone déjà visitée : on s'y envole.
   Une zone « parent » (une maison dans un village) n'est pas dessinée : elle compte pour son village. */
#pragma once
static int vsTendance(const char *carte);   /* vivant.h : la tendance des Animones d'une zone (le monde vivant) */

#define CM_MAX 128
typedef struct {
    char carte[40], nom[48], icone[16], parent[40], arene[24], info[120];
    float x, y; V3 coul; int voyage, ax, ay, region, secret;
    int nesp; short esp[24]; unsigned char mom[24]; int nmin, nmax;
    int nliens; unsigned char liens[12];
    int gardien; short gEsp;
} ZoneM;
static struct {
    ZoneM z[CM_MAX]; int n, charge; char voyageType[24]; int voyageLibre;
    struct { int id; char nom[40]; V3 coul; } reg[6]; int nreg, region;      /* les régions ; celle qu'on regarde (onglets L / R) */
    int sel; float t; char msg[120]; float msgT;
} CM;
static int cmIdx(const char *carte) { for (int i = 0; i < CM.n; i++) if (!strcmp(CM.z[i].carte, carte)) return i; return -1; }
static int cmMontree(const char *carte) {         /* une maison : on montre son village */
    int i = cmIdx(carte);
    for (int k = 0; k < 4 && i >= 0 && CM.z[i].parent[0]; k++) { int p = cmIdx(CM.z[i].parent); if (p < 0) break; i = p; }
    return i;
}
static void cmAjoutEsp(ZoneM *z, int e, int mom) {
    for (int k = 0; k < z->nesp; k++) if (z->esp[k] == e) { if (z->mom[k] != mom) z->mom[k] = 0; return; }
    if (z->nesp < 24) { z->esp[z->nesp] = (short)e; z->mom[z->nesp] = (unsigned char)mom; z->nesp++; }
}
static void carteMondeCharger(void) {
    if (CM.charge) return;
    CM.charge = 1; CM.n = 0; snprintf(CM.voyageType, sizeof CM.voyageType, "brise");
    cJSON *j = lireJSON("monde.json"), *it; if (!j) return;
    snprintf(CM.voyageType, sizeof CM.voyageType, "%s", jstr(j, "voyageType", "brise"));
    CM.voyageLibre = cJSON_IsTrue(cJSON_GetObjectItem(j, "voyageLibre"));
    CM.nreg = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "regions")) if (CM.nreg < 6) {
        CM.reg[CM.nreg].id = (int)jnum(it, "id", CM.nreg + 1); CM.reg[CM.nreg].coul = couleurHex(jstr(it, "couleur", "#cfe8b8"));
        snprintf(CM.reg[CM.nreg++].nom, 40, "%s", jstr(it, "nom", "")); }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "zones")) if (CM.n < CM_MAX) {
        ZoneM *z = &CM.z[CM.n]; memset(z, 0, sizeof *z);
        snprintf(z->carte, sizeof z->carte, "%s", jstr(it, "carte", "")); if (!z->carte[0]) continue;
        z->x = (float)jnum(it, "x", 0); z->y = (float)jnum(it, "y", 0); z->coul = couleurHex(jstr(it, "couleur", "#bfe3a8"));
        snprintf(z->icone, sizeof z->icone, "%s", jstr(it, "icone", "route")); snprintf(z->parent, sizeof z->parent, "%s", jstr(it, "parent", ""));
        snprintf(z->arene, sizeof z->arene, "%s", jstr(it, "arene", "")); snprintf(z->info, sizeof z->info, "%s", jstr(it, "info", ""));
        z->voyage = cJSON_IsTrue(cJSON_GetObjectItem(it, "voyage")); z->region = (int)jnum(it, "region", 1); z->secret = cJSON_IsTrue(cJSON_GetObjectItem(it, "secret"));
        cJSON *ar = cJSON_GetObjectItem(it, "arrivee"); z->ax = z->ay = -1;
        if (cJSON_GetArraySize(ar) == 2) { z->ax = cJSON_GetArrayItem(ar, 0)->valueint; z->ay = cJSON_GetArrayItem(ar, 1)->valueint; }
        CM.n++;
    }
    cJSON_Delete(j);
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
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(m, "habitants")) if (cJSON_GetObjectItem(it, "animone") && cJSON_IsTrue(cJSON_GetObjectItem(it, "gardien")) && !zm->gardien) {
            zm->gardien = 1; zm->gEsp = (short)espIdx(jstr(it, "animone", "")); }
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(m, "passages")) {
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
static int cmVisible(int i) { return !CM.z[i].parent[0] && CM.z[i].region == CM.region && (!CM.z[i].secret || cmVisitee(i)); }
/* un onglet par région où l'on a déjà mis les pieds (la Vallée toujours) */
static int cmRegionVue(int r) { if (r == 1) return 1; for (int i = 0; i < CM.n; i++) if (!CM.z[i].parent[0] && CM.z[i].region == r && cmVisitee(i)) return 1; return 0; }
static void cmRegionVers(int r) {
    CM.region = r; int ici = cmMontree(C.id);
    if (ici >= 0 && cmVisible(ici)) { CM.sel = ici; return; }
    for (int k = 1; k >= 0; k--) for (int i = 0; i < CM.n; i++) if (cmVisible(i) && (!k || cmVisitee(i))) { CM.sel = i; return; }
}
static void cmOnglet(int k, float *x, float *y, float *w, float *h) { *w = 250 * ECH; *h = 36 * ECH; *x = 60 * ECH + k * 262 * ECH; *y = 78 * ECH; }
static int cmVoleur(void) { for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0 && aLeType(&P.equipe[i], CM.voyageType)) return i; return -1; }
static int cmEscale(int i) { return cmVisitee(i) && (CM.z[i].voyage || CM.voyageLibre); }
static void carteMondeOuvrir(void) {
    carteMondeCharger(); MN.page = PG_CARTE; CM.t = 0; CM.msgT = 0;
    CM.sel = cmMontree(C.id); CM.region = CM.sel >= 0 ? CM.z[CM.sel].region : C.region; if (CM.sel < 0 || !cmVisible(CM.sel)) for (CM.sel = 0; CM.sel < CM.n && !cmVisible(CM.sel); CM.sel++) ;
    if (CM.sel >= CM.n) CM.sel = 0;
}
/* la zone affichée à l'écran : (x, y) de monde.json ramenés dans le cadre de gauche */
static void cmCadre(float *x, float *y, float *w, float *h) { *x = 60 * ECH; *y = 120 * ECH; *w = ECR_L * .6f - 60 * ECH; *h = ECR_H - 180 * ECH; }
static void cmPos(int i, float *sx, float *sy) {
    float mnx = 1e9f, mxx = -1e9f, mny = 1e9f, mxy = -1e9f;
    for (int k = 0; k < CM.n; k++) if (cmVisible(k)) { ZoneM *z = &CM.z[k]; if (z->x < mnx) mnx = z->x; if (z->x > mxx) mxx = z->x; if (z->y < mny) mny = z->y; if (z->y > mxy) mxy = z->y; }
    float cx, cy, cw, ch; cmCadre(&cx, &cy, &cw, &ch);
    float m = 40 * ECH, kx = (cw - 2 * m) / fmaxf(mxx - mnx, 1), ky = (ch - 2 * m) / fmaxf(mxy - mny, 1), k = fminf(kx, ky);
    float ox = cx + cw / 2 - (mnx + mxx) / 2 * k, oy = cy + ch / 2 - (mny + mxy) / 2 * k;
    *sx = ox + CM.z[i].x * k; *sy = oy + CM.z[i].y * k;
}
static void carteMondeMaj(float dt) {
    CM.t += dt; if (CM.msgT > 0) CM.msgT -= dt;
    if (IN.b || IN.menu) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_CARTE); return; }
    if (IN.lb || IN.rb) for (int s = 1, cur = 0, d = IN.rb ? 1 : -1; s < CM.nreg; s++) {
        for (int k = 0; k < CM.nreg; k++) if (CM.reg[k].id == CM.region) cur = k;
        int k = (cur + d * s + CM.nreg * 4) % CM.nreg; if (cmRegionVue(CM.reg[k].id)) { cmRegionVers(CM.reg[k].id); break; } }
    if (IN.tap) for (int k = 0; k < CM.nreg; k++) { float x, y, w, h; cmOnglet(k, &x, &y, &w, &h); if (cmRegionVue(CM.reg[k].id) && touche(x, y, w, h)) { cmRegionVers(CM.reg[k].id); return; } }
    int dx = IN.droite - IN.gauche, dy = IN.bas - IN.haut;
    if (dx || dy) {        /* la zone la plus proche dans cette direction */
        float x0, y0, best = 1e9f; int b = -1; cmPos(CM.sel, &x0, &y0);
        for (int k = 0; k < CM.n; k++) if (k != CM.sel && cmVisible(k)) {
            float x, y; cmPos(k, &x, &y); float vx = x - x0, vy = y - y0, l = sqrtf(vx * vx + vy * vy) + 1e-3f, dot = (vx * dx + vy * dy) / l;
            if (dot < .5f) continue;
            float s = l * (2 - dot); if (s < best) { best = s; b = k; }
        }
        if (b >= 0) CM.sel = b;
    }
    if (IN.tap) for (int k = 0; k < CM.n; k++) if (cmVisible(k)) { float x, y; cmPos(k, &x, &y);
        if (touche(x - 22 * ECH, y - 22 * ECH, 44 * ECH, 44 * ECH)) { if (k == CM.sel) IN.a = 1; CM.sel = k; } }
    if (IN.a) {
        ZoneM *z = &CM.z[CM.sel]; int v = cmVoleur();
        if (CM.sel == cmMontree(C.id)) { snprintf(CM.msg, sizeof CM.msg, "Tu es ici !"); CM.msgT = 2; return; }
        if (!cmEscale(CM.sel)) { snprintf(CM.msg, sizeof CM.msg, cmVisitee(CM.sel) ? "On ne peut pas s'y envoler." : "Tu n'y es encore jamais allé."); CM.msgT = 2; return; }
        if (v < 0 || C.interieur) { snprintf(CM.msg, sizeof CM.msg, C.interieur ? "Sors d'abord pour t'envoler !" : "Il faudrait un Animone Brise pour s'envoler..."); CM.msgT = 2.5f; return; }
        char b[120]; snprintf(b, sizeof b, "%s t'emporte jusqu'à %s !", P.equipe[v].surnom, z->nom);
        MN.page = PG_AUCUNE; M.monture = 0;
        if (z->ax >= 0) { mondeEntrer(z->carte, z->ax + .5f, z->ay + .5f); if (C.bloque[z->ay][z->ax]) voyager(z->carte); }
        else voyager(z->carte);
        P.x = M.x; P.z = M.z; sauvegarder(); infoBreve(b);
    }
}
static void cmIcone(const char *ic, float x, float y, float r, Coul c) {
    Coul f = C4(0x5a3a1c, c.a);
    if (!strcmp(ic, "village")) { rect(x - r * .45f, y - r * .1f, r * .9f, r * .55f, f); lotTri(x - r * .6f, y - r * .1f, x + r * .6f, y - r * .1f, x, y - r * .6f, f); }
    else if (!strcmp(ic, "foret")) { lotTri(x - r * .5f, y + r * .4f, x + r * .5f, y + r * .4f, x, y - r * .6f, f); }
    else if (!strcmp(ic, "grotte")) { disque(x, y + r * .1f, r * .45f, f); rect(x - r * .45f, y + r * .1f, r * .9f, r * .35f, f); }
    else if (!strcmp(ic, "lac") || !strcmp(ic, "plage")) { disque(x, y, r * .45f, C4(!strcmp(ic, "lac") ? 0x3f8fd0 : 0xd9a85a, c.a)); }
    else if (!strcmp(ic, "montagne")) { lotTri(x - r * .6f, y + r * .4f, x + r * .6f, y + r * .4f, x, y - r * .55f, f); }
    else if (!strcmp(ic, "ligue")) { rect(x - r * .4f, y - r * .4f, r * .8f, r * .8f, C4(0xe8b23a, c.a)); }
    else disque(x, y, r * .25f, f);
}
static void carteMondeDessiner(void) {
    float cx, cy, cw, ch; cmCadre(&cx, &cy, &cw, &ch); char b[160];
    rect(0, 0, ECR_L, ECR_H, C4(0x000000, .45f));
    panneau(cx - 20 * ECH, cy - 80 * ECH, ECR_L - 2 * (cx - 20 * ECH), ch + 120 * ECH);
    int nOng = 0, fondR = 0xcfe8b8; const char *nomR = "la Vallée de Trèfle";
    for (int k = 0; k < CM.nreg; k++) { nOng += cmRegionVue(CM.reg[k].id);
        if (CM.reg[k].id == CM.region) { V3 c = CM.reg[k].coul; nomR = CM.reg[k].nom; if (k) fondR = ((int)(c.x * 255) << 16) | ((int)(c.y * 255) << 8) | (int)(c.z * 255); } }
    if (nOng > 1) {
        for (int k = 0; k < CM.nreg; k++) if (cmRegionVue(CM.reg[k].id)) { float x, y, w, h; cmOnglet(k, &x, &y, &w, &h); int f = CM.reg[k].id == CM.region;
            rectR(x, y, w, h, 14 * ECH, C4(f ? 0xe8642c : 0xe6d8c0, 1)); texteC(CM.reg[k].nom, x + w / 2, y + 6 * ECH, 20 * ECH, C4(f ? 0xffffff : 0x5a3a1c, 1)); }
        texte("L / R : région", ECR_L - 210 * ECH, 84 * ECH, 18 * ECH, C4(0x6d6077, 1));
    } else { snprintf(b, sizeof b, "Carte du monde : %s", nomR); texteC(b, ECR_L / 2, cy - 66 * ECH, 30 * ECH, C4(0x5a3a1c, 1)); }
    rectR(cx, cy, cw, ch, 18 * ECH, C4(fondR, 1));
    for (int i = 0; i < CM.n; i++) if (cmVisible(i)) for (int q = 0; q < CM.z[i].nliens; q++) {     /* les chemins entre les zones */
        int k = CM.z[i].liens[q]; if (k < i || !cmVisible(k)) continue;
        float x0, y0, x1, y1; cmPos(i, &x0, &y0); cmPos(k, &x1, &y1);
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy) + 1e-3f, nx = -dy / l * 3 * ECH, ny = dx / l * 3 * ECH;
        Coul c = cmVisitee(i) && cmVisitee(k) ? C4(0xb08a5a, 1) : C4(0xb08a5a, .35f);
        lotTri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c); lotTri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
    }
    int ici = cmMontree(C.id);
    for (int i = 0; i < CM.n; i++) if (cmVisible(i)) {
        float x, y; cmPos(i, &x, &y); int vu = cmVisitee(i), sel = i == CM.sel; float r = (sel ? 24 : 19) * ECH;
        if (sel) disque(x, y, r + 5 * ECH, C4(0xe8642c, .6f + .4f * sinf(CM.t * 6)));
        disque(x, y, r + 2 * ECH, C4(0x5a3a1c, 1));
        disque(x, y, r, vu ? C4(((int)(CM.z[i].coul.x * 255) << 16) | ((int)(CM.z[i].coul.y * 255) << 8) | (int)(CM.z[i].coul.z * 255), 1) : C4(0xb8b0a4, 1));
        if (vu) cmIcone(CM.z[i].icone, x, y, r, C4(0, 1)); else texteC("?", x, y - 14 * ECH, 26 * ECH, C4(0x5a3a1c, 1));
        if (cmEscale(i)) disque(x + r * .75f, y - r * .75f, 6 * ECH, C4(0x4cbf7a, 1));    /* une escale (on peut s'y envoler) */
        { int td = vsTendance(CM.z[i].carte); float tx = x - r * .8f, ty = y - r * .8f;    /* le monde vivant : rares, nombreux, un événement */
          if (td == 2) { disque(tx, ty, 8 * ECH, C4(0xf2c53d, 1)); texteC("!", tx, ty - 9 * ECH, 16 * ECH, C4(0x2b2236, 1)); }
          else if (td) { Coul c = C4(td > 0 ? 0x4cbf7a : 0xe0533d, 1); float d = td > 0 ? -1 : 1;
              lotTri(tx - 7 * ECH, ty - d * 4 * ECH, tx + 7 * ECH, ty - d * 4 * ECH, tx, ty + d * 6 * ECH, c); } }
        if (i == ici) { float s = fabsf(sinf(CM.t * 4)) * 6 * ECH; disque(x, y - r - 12 * ECH - s, 9 * ECH, C4(0xe0533d, 1)); lotTri(x - 7 * ECH, y - r - 10 * ECH - s, x + 7 * ECH, y - r - 10 * ECH - s, x, y - r - s, C4(0xe0533d, 1)); }
    }
    /* la fiche de la zone choisie */
    ZoneM *z = &CM.z[CM.sel]; int vu = cmVisitee(CM.sel);
    float fx = cx + cw + 30 * ECH, fw = ECR_L - fx - 60 * ECH, y = cy;
    texte(vu ? z->nom : "???", fx, y, 30 * ECH, C4(0x2b2236, 1)); y += 44 * ECH;
    if (CM.sel == ici) { texte("Tu es ici.", fx, y, 20 * ECH, C4(0xe0533d, 1)); y += 30 * ECH; }
    if (vu && z->info[0]) y += texteBloc(z->info, fx, y, fw, 19 * ECH, C4(0x6d6077, 1)) * 19 * ECH * 1.3f + 14 * ECH;
    if (!vu) { texteBloc("Tu n'y es encore jamais allé.", fx, y, fw, 20 * ECH, C4(0x6d6077, 1)); return; }
    if (z->arene[0]) { char k[48]; snprintf(k, sizeof k, "badge-%s", z->arene); snprintf(b, sizeof b, "Arène : %s", aDrap(k) ? "badge gagné !" : "pas encore de badge"); texte(b, fx, y, 20 * ECH, C4(0x8a5a2b, 1)); y += 30 * ECH; }
    if (z->gardien && z->gEsp >= 0) { snprintf(b, sizeof b, "Un gardien : %s", P.vus[z->gEsp] ? ESP[z->gEsp].nom : "???"); texte(b, fx, y, 20 * ECH, C4(0x8a5a2b, 1)); y += 30 * ECH; }
    int vus = 0, pris = 0; for (int k = 0; k < z->nesp; k++) { vus += P.vus[z->esp[k]] != 0; pris += P.attrapes[z->esp[k]] != 0; }
    if (z->nesp) {
        snprintf(b, sizeof b, "Animones : %d vus, %d attrapés sur %d   (niveaux %d à %d)", vus, pris, z->nesp, z->nmin, z->nmax);
        texte(b, fx, y, 19 * ECH, C4(0x2b2236, 1)); y += 34 * ECH;
        float s = 58 * ECH; int par = (int)(fw / s); if (par < 1) par = 1;
        for (int k = 0; k < z->nesp; k++) {
            float ix = fx + (k % par) * s, iy = y + (k / par) * s; int e = z->esp[k];
            rectR(ix, iy, s - 6 * ECH, s - 6 * ECH, 10 * ECH, C4(0xf3ead9, 1));
            if (P.vus[e]) image2D(icone(e), ix + 2 * ECH, iy + 2 * ECH, s - 10 * ECH, s - 10 * ECH, P.attrapes[e] ? 1 : .5f);
            else texteC("?", ix + (s - 6 * ECH) / 2, iy + 10 * ECH, 26 * ECH, C4(0x8a5a2b, 1));
            static const char *MO[8] = {"", "jour", "nuit", "pluie", "neige", "pêche", "rare", "date"};
            if (z->mom[k]) texteC(MO[z->mom[k] < 8 ? z->mom[k] : 0], ix + (s - 6 * ECH) / 2, iy + s - 22 * ECH, 13 * ECH, C4(0x3f6ea8, 1));
        }
        y += ((z->nesp + par - 1) / par) * s + 10 * ECH;
    } else { texte("Pas d'Animones sauvages ici.", fx, y, 19 * ECH, C4(0x6d6077, 1)); y += 30 * ECH; }
    if (cmEscale(CM.sel) && CM.sel != ici) texteBloc(cmVoleur() >= 0 ? "A : s'envoler jusqu'ici" : "Un Animone Brise pourrait t'y emmener en volant.", fx, y + 6 * ECH, fw, 19 * ECH, C4(0x2f7d4f, 1));
    if (CM.msgT > 0) { float w = largeurTexte(CM.msg, 22 * ECH) + 40 * ECH; rectR(ECR_L / 2 - w / 2, ECR_H - 70 * ECH, w, 44 * ECH, 20 * ECH, C4(0x2a2438, .9f)); texteC(CM.msg, ECR_L / 2, ECR_H - 62 * ECH, 22 * ECH, C4(0xffffff, 1)); }
}
