/* transports_donnees.h — les réglages des transports (idée 7 choisie par steve, 2026-12-23) : contenu/transports.json, atelier → Transports.
   Ici : qui peut porter le héros (monturePeut), la place de la selle sur son dos (montureAssise), les selles. Le reste (barque, petit
   train) est dans transports.h. Inclus avant jeu.h : montureDispo s'en sert. */
#pragma once
#define MAX_SELLES 24
typedef struct { char id[24], nom[40], modele[40], texte[120]; int prix; } Selle;
static struct { int lu, actif, evolues, nselle, galop; float dosMini, vitesse, galopV, elan, repos; Selle selle[MAX_SELLES]; cJSON *j; signed char peut[MAX_ESP]; } TRD;

static int trDans(cJSON *l, const char *id) { cJSON *o; cJSON_ArrayForEach(o, l) if (cJSON_IsString(o) && !strcmp(o->valuestring, id)) return 1; return 0; }
static void transportsLire(void) {
    if (TRD.lu) return;
    cJSON_Delete(TRD.j); memset(&TRD, 0, sizeof TRD); TRD.lu = 1; memset(TRD.peut, -1, sizeof TRD.peut);
    TRD.j = lireJSON("transports.json"); cJSON *m = cJSON_GetObjectItem(TRD.j, "monture"), *g = cJSON_GetObjectItem(m, "galop"), *o;
    TRD.actif = !cJSON_IsFalse(cJSON_GetObjectItem(m, "actif")); TRD.evolues = cJSON_IsTrue(cJSON_GetObjectItem(m, "evolues"));
    TRD.dosMini = (float)jnum(m, "dosMini", .16); TRD.vitesse = clampf((float)jnum(m, "vitesse", 1), .3f, 3);
    TRD.galop = g && !cJSON_IsFalse(cJSON_GetObjectItem(g, "actif")); TRD.galopV = clampf((float)jnum(g, "vitesse", 1.35), 1, 3);
    TRD.elan = clampf((float)jnum(g, "elan", 4), .5f, 60); TRD.repos = clampf((float)jnum(g, "repos", 3), .5f, 60);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(m, "selles")) if (TRD.nselle < MAX_SELLES && jstr(o, "id", "")[0]) {
        Selle *s = &TRD.selle[TRD.nselle++]; snprintf(s->id, sizeof s->id, "%s", jstr(o, "id", "")); snprintf(s->nom, sizeof s->nom, "%s", jstr(o, "nom", s->id));
        snprintf(s->modele, sizeof s->modele, "%s", jstr(o, "modele", "")); snprintf(s->texte, sizeof s->texte, "%s", jstr(o, "texte", "")); s->prix = (int)jnum(o, "prix", 0); }
}
/* cet Animone peut-il nous porter ? « monture » de sa fiche ; sinon une forme évoluée d'une des familles choisies ; « aussi » et « jamais » ont le dernier mot */
static int monturePeut(int esp) {
    if (esp < 0 || esp >= NESP) return 0;
    transportsLire(); if (TRD.peut[esp] >= 0) return TRD.peut[esp];
    const Espece *e = &ESP[esp]; cJSON *m = cJSON_GetObjectItem(TRD.j, "monture"); int ok = e->monture;
    if (!ok && TRD.evolues && trDans(cJSON_GetObjectItem(m, "familles"), e->squelette)) for (int i = 0; i < NESP && !ok; i++) ok = !strcmp(ESP[i].evoVers, e->id);
    if (trDans(cJSON_GetObjectItem(m, "aussi"), e->id)) ok = 1;
    if (!TRD.actif || trDans(cJSON_GetObjectItem(m, "jamais"), e->id)) ok = 0;
    return TRD.peut[esp] = (signed char)ok;
}
/* les réglages faits à la main pour un Animone (« reglages » : taille, haut, avant), ou NULL */
static cJSON *montureReglage(const char *id) {
    transportsLire(); cJSON *o; cJSON_ArrayForEach(o, cJSON_GetObjectItem(cJSON_GetObjectItem(TRD.j, "monture"), "reglages")) if (!strcmp(jstr(o, "animone", ""), id)) return o; return NULL;
}
/* sa taille quand il nous porte : un tout petit grandit un peu, pour que le héros tienne sur son dos */
static float montureTaille(const Espece *e) {
    float d = e->modele.assiseR * e->echelle, k = d > .01f && d < TRD.dosMini ? fminf(TRD.dosMini / d, 1.25f) : 1;
    return e->echelle * k * clampf((float)jnum(montureReglage(e->id), "taille", 1), .3f, 3);
}
static const Selle *selleDe(const char *id) { transportsLire(); for (int i = 0; i < TRD.nselle; i++) if (!strcmp(TRD.selle[i].id, id)) return &TRD.selle[i]; return TRD.nselle ? &TRD.selle[0] : NULL; }
