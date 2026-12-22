/* fetes.h — les fêtes de saison et le calendrier des événements, comme Animone 2D (source/fetes.h, source/calendrier.h).
   Fêtes (contenu/fetes.json) : entre deux dates, des Animones de la fête sortent dans les herbes, l'XP et les pièces sont
   multipliées, un cadeau attend le joueur une fois par an, et un bandeau coloré rappelle la fête sous le nom de la carte.
   Calendrier (contenu/calendrier.json) : des jours planifiés, « du » / « au » en « MM-JJ » (tous les ans) ou « AAAA-MM-JJ »
   (une fois), avec une sorte : xp / argent / brillant (un multiplicateur), marchand (une remise en %), raid (le raid ouvre
   ces jours-là en plus, décidé par le serveur). Les multiplicateurs passent par feteMult() (combat.h). */
#pragma once

/* le jour du jeu, « AAAA-MM-JJ » (ANIMONE_DATE pour essayer, comme dateJeu de carte.h) */
static void jourCourant(char *out, size_t n) {
    const char *f = getenv("ANIMONE_DATE"); int a, m, d;
    if (f && sscanf(f, "%d-%d-%d", &a, &m, &d) == 3) { snprintf(out, n, "%04d-%02d-%02d", a, m, d); return; }
    time_t t = time(NULL); struct tm *lt = localtime(&t); if (!lt) { snprintf(out, n, "2026-01-01"); return; }
    snprintf(out, n, "%04d-%02d-%02d", lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday);
}

/* ---------------------------------------------------------------- les fêtes */
#define MAXFETES 24
typedef struct { char id[32], nom[44], plage[16], texte[200], cadeau[40]; float xp, argent; int chance, nesp, esp[8]; unsigned couleur; } Fete;
static Fete FETES[MAXFETES]; static int nfetes = -1, feteIci = -1;
static float feteBandeauT = 0;
static void fetesCharger(void) {
    if (nfetes >= 0) return;
    nfetes = 0;
    cJSON *j = lireJSON("fetes.json"); if (!j) return;
    cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "fetes")) if (nfetes < MAXFETES) {
        Fete *f = &FETES[nfetes]; memset(f, 0, sizeof *f);
        snprintf(f->id, sizeof f->id, "%s", jstr(it, "id", "")); snprintf(f->nom, sizeof f->nom, "%s", jstr(it, "nom", f->id));
        snprintf(f->plage, sizeof f->plage, "%.5s..%.5s", jstr(it, "debut", "01-01"), jstr(it, "fin", "01-01"));
        snprintf(f->texte, sizeof f->texte, "%s", jstr(it, "texte", "")); snprintf(f->cadeau, sizeof f->cadeau, "%s", jstr(it, "cadeau", ""));
        f->xp = clampf((float)jnum(it, "xp", 1), .5f, 5); f->argent = clampf((float)jnum(it, "argent", 1), .5f, 5); f->chance = (int)jnum(it, "chance", 25);
        const char *c = jstr(it, "couleur", "#ffd86b"); f->couleur = c[0] == '#' ? (unsigned)strtoul(c + 1, NULL, 16) : 0xffd86bu;
        cJSON *e; cJSON_ArrayForEach(e, cJSON_GetObjectItem(it, "animones")) if (cJSON_IsString(e) && f->nesp < 8) { int k = espIdx(e->valuestring); if (k >= 0) f->esp[f->nesp++] = k; }
        if (f->id[0]) nfetes++;
    }
    cJSON_Delete(j);
}

/* ---------------------------------------------------------------- le calendrier */
#define MAXCAL 48
typedef struct { char id[32], nom[44], sorte[12], du[12], au[12], texte[160]; float valeur; } CalEv;
static CalEv CAL[MAXCAL]; static int ncal = -1;
static void calCharger(void) {
    if (ncal >= 0) return;
    ncal = 0;
    cJSON *j = lireJSON("calendrier.json"); if (!j) return;
    cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "evenements")) if (ncal < MAXCAL) {
        CalEv *e = &CAL[ncal]; memset(e, 0, sizeof *e);
        snprintf(e->id, sizeof e->id, "%s", jstr(it, "id", "")); snprintf(e->nom, sizeof e->nom, "%s", jstr(it, "nom", e->id));
        snprintf(e->sorte, sizeof e->sorte, "%s", jstr(it, "sorte", "xp"));
        snprintf(e->du, sizeof e->du, "%s", jstr(it, "du", "")); snprintf(e->au, sizeof e->au, "%s", jstr(it, "au", e->du));
        snprintf(e->texte, sizeof e->texte, "%s", jstr(it, "texte", ""));
        e->valeur = (float)jnum(it, "valeur", 2);
        if (e->id[0] && e->du[0] && !cJSON_IsFalse(cJSON_GetObjectItem(it, "actif"))) ncal++;
    }
    cJSON_Delete(j);
}
/* l'événement a-t-il lieu aujourd'hui ? (« MM-JJ » : tous les ans, même à cheval sur deux années ; « AAAA-MM-JJ » : une fois) */
static int calAujourdhui(const CalEv *e) {
    char j[12]; jourCourant(j, sizeof j);
    if (strlen(e->du) >= 10) { const char *au = strlen(e->au) >= 10 ? e->au : e->du; return strncmp(j, e->du, 10) >= 0 && strncmp(j, au, 10) <= 0; }
    char p[32]; snprintf(p, sizeof p, "%.5s..%.5s", e->du, strlen(e->au) >= 5 ? e->au + strlen(e->au) - 5 : e->du); return dateDans(p);
}
/* le multiplicateur du jour pour une sorte (xp, argent, brillant), borné entre 0,5 et 5 */
static float calMult(const char *sorte) {
    calCharger(); float m = 1;
    for (int i = 0; i < ncal; i++) if (!strcmp(CAL[i].sorte, sorte) && calAujourdhui(&CAL[i])) m *= clampf(CAL[i].valeur, .5f, 5);
    return clampf(m, .5f, 5);
}
static int calRemise(void) {          /* la remise des boutiques aujourd'hui (pour cent, 0 à 90) */
    calCharger(); int r = 0;
    for (int i = 0; i < ncal; i++) if (!strcmp(CAL[i].sorte, "marchand") && calAujourdhui(&CAL[i]) && (int)CAL[i].valeur > r) r = (int)CAL[i].valeur;
    return r > 90 ? 90 : r < 0 ? 0 : r;
}
static int prixBoutique(const char *id) {
    int p = (int)jnum(objetDe(id), "prix", 0), r = calRemise();
    if (p > 0 && r > 0) { p = p * (100 - r) / 100; if (p < 1) p = 1; }
    return p;
}

/* ---------------------------------------------------------------- ensemble */
/* la fête du jour (-1 : aucune) */
static int feteDuJour(void) {
    fetesCharger(); feteIci = -1;
    for (int i = 0; i < nfetes; i++) if (dateDans(FETES[i].plage)) { feteIci = i; break; }
    return feteIci;
}
/* le multiplicateur d'XP ou de pièces du jour : la fête et le calendrier (le plat cuisiné est compté à part, platBonus) */
static float feteMult(const char *sorte) {
    int f = feteDuJour(); float m = 1;
    if (f >= 0) m = !strcmp(sorte, "xp") ? FETES[f].xp : !strcmp(sorte, "argent") ? FETES[f].argent : 1;
    return m * calMult(sorte);
}
/* une rencontre dans les herbes : parfois un Animone de la fête à la place (même niveau) */
static void feteRencontre(int *esp) {
    if (feteDuJour() < 0 || !FETES[feteIci].nesp) return;
    if (rand() % 100 < FETES[feteIci].chance) *esp = FETES[feteIci].esp[rand() % FETES[feteIci].nesp];
}
/* le cadeau de la fête, une fois par an ; puis un petit mot pour chaque événement du calendrier, une fois par jour */
static void feteCadeau(void) {
    if (feteDuJour() < 0) return;
    Fete *f = &FETES[feteIci]; char k[64], j[12]; jourCourant(j, sizeof j);
    snprintf(k, sizeof k, "fete:%s:%.4s", f->id, j);
    if (aDrap(k)) return;
    poserDrap(k); M.nlignes = 0; M.ligne = 0;
    char b[300]; snprintf(b, sizeof b, "C'est %s !", f->nom); dire(b);
    if (f->texte[0]) dire(f->texte);
    if (f->cadeau[0]) { char id[40]; int q = lireDon(f->cadeau, id, sizeof id);
        if (objetDe(id)) { sacAjouter(id, q); snprintf(b, sizeof b, "Un cadeau pour toi : %d x %s !", q, objetNom(id)); dire(b); } }
    if (f->xp > 1.01f || f->argent > 1.01f) dire("Pendant la fête, tes Animones gagnent plus d'expérience et de pièces !");
    feteBandeauT = 5; sauvegarder();
}
static void calAnnoncer(void) {
    calCharger(); char j[12]; jourCourant(j, sizeof j);
    for (int i = 0; i < ncal; i++) if (calAujourdhui(&CAL[i])) {
        char k[48]; snprintf(k, sizeof k, "cal:%.24s:%.10s", CAL[i].id, j); if (aDrap(k)) continue;
        poserDrap(k); char b[220];
        if (CAL[i].texte[0]) snprintf(b, sizeof b, "%s : %s", CAL[i].nom, CAL[i].texte);
        else if (!strcmp(CAL[i].sorte, "marchand")) snprintf(b, sizeof b, "%s : les boutiques font -%d %% !", CAL[i].nom, (int)CAL[i].valeur);
        else if (!strcmp(CAL[i].sorte, "raid")) snprintf(b, sizeof b, "%s : le raid est ouvert aujourd'hui !", CAL[i].nom);
        else snprintf(b, sizeof b, "%s : %s x%g aujourd'hui !", CAL[i].nom, !strcmp(CAL[i].sorte, "xp") ? "l'XP" : !strcmp(CAL[i].sorte, "argent") ? "les pièces" : "les brillants", CAL[i].valeur);
        infoBreve(b); M.infoT = 4; return;       /* un seul à la fois */
    }
}
/* monde.h, chaque image dans le monde : une fois par seconde, quand on est tranquille */
static int tenuesAnnoncer(void);      /* tenues.h : les tenues de saison arrivent dans les boutiques */
static void fetesMaj(float dt) {
    static float t = 0; if (feteBandeauT > 0) feteBandeauT -= dt;
    if ((t += dt) < 1) return; t = 0;
    if (M.nlignes || MN.page || M.infoT > 0) return;
    feteCadeau(); if (!M.nlignes && !tenuesAnnoncer()) calAnnoncer();
}
/* le bandeau coloré de la fête, sous le nom de la carte */
static void feteDessiner2D(void) {
    if (feteIci < 0 || (M.banniere <= 0 && feteBandeauT <= 0)) return;
    Fete *f = &FETES[feteIci]; float a = clampf(fmaxf(M.banniere, feteBandeauT), 0, .5f) * 2;
    float w = largeurTexte(f->nom, 22 * ECH) + 80 * ECH, x = ECR_L / 2 - w / 2, y = 138 * ECH;
    rectR(x, y, w, 40 * ECH, 18 * ECH, C4(f->couleur, a));
    disque(x + 24 * ECH, y + 20 * ECH, 7 * ECH, C4(0xffffff, .9f * a)); disque(x + w - 24 * ECH, y + 20 * ECH, 7 * ECH, C4(0xffffff, .9f * a));
    texteC(f->nom, ECR_L / 2, y + 7 * ECH, 22 * ECH, C4(0x2b2236, a));
}
