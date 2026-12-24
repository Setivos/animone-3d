/* ambiance_essai.h — l'étape 103 du scénario (autotest.h) : les musiques et les sons d'ambiance par lieu, saison, heure et temps (ambiance3d.h), les sons de la
   ferme, de l'arcade et des cartes (bruits.h). Le son de la carte du PC est muet pendant les tests : on lit ce que le jeu mélange. */
#pragma once
static int aeBoucle(const char *nom) { for (int i = 0; i < NBOUCLES; i++) if (CAN[i].d && CAN[i].but > 0 && !strcmp(CAN[i].nom, nom)) return 1; return 0; }
/* n secondes du son du jeu : la moyenne de la gauche et de la droite */
static void aeMelange(float sec, float *g, float *d) {
    static Sint16 b[2048]; double sg = 0, sd = 0; int n = 0; if (AUD) SDL_LockAudioDevice(AUD);
    for (int k = 0; k < (int)(sec * SR / 1024); k++) { audioCB(NULL, (Uint8 *)b, sizeof b); for (int i = 0; i < 1024; i++) { sg += abs(b[i * 2]); sd += abs(b[i * 2 + 1]); n++; } }
    if (AUD) SDL_UnlockAudioDevice(AUD); *g = n ? (float)(sg / n) : 0; *d = n ? (float)(sd / n) : 0;
}
static int aeIci(const char *carte, const char *saison, float heure, const char *meteo, const char *musique, const char *boucle) {
    snprintf(SD.force, sizeof SD.force, "%s", saison); heureForcee = heure; snprintf(meteoForcee, sizeof meteoForcee, "%s", meteo); C.id[0] = 0; mondeEntrer(carte, 12.5f, 12.5f);
    snprintf(C.meteo, sizeof C.meteo, "%s", strcmp(meteo, "beau") ? meteo : ""); toWorldSong(); AMB.t = 0; AMB.eauT = 0; ambianceMaj(.03f, 1, 1, M.x, M.z);
    int ok = !strcmp(mfNom, musique) && MF.v && (!boucle || aeBoucle(boucle)); if (!ok) SDL_Log("[test] %s, %s, %.0f h, %s : musique « %s » (voulue : %s), boucle %s", carte, saison, heure, meteo, mfNom, musique, boucle ? boucle : "-"); return ok;
}
static void autotestAmbiance(void) {
    static Partie garde; static int opt; float g, d;
    if (ATH.phase == 0) {
        garde = P; opt = AMB_OPT; AMB.force = 1; MN.page = PG_AUCUNE; ETAT = E_MONDE; OPT.rencontres = 0; M.nlignes = 0;
        verifier(motifVa("bourg-*", "bourg-trefle") && motifVa("*-ville", "cratere-ville") && !motifVa("bourg-*", "foret") && motifVa("*", ""), "les cartes d'un lieu : bourg-*, *-ville");
        /* tout ce que sons3d.json nomme existe : musiques, boucles, petits sons */
        int ok = 1, n = 0; char f[96]; size_t t; cJSON *e, *s;
        cJSON_ArrayForEach(e, sons3dJ("musiquesDuJeu")) { snprintf(f, sizeof f, "musiques/%s.ogg", e->string); void *q = lireContenu(f, &t); if (!q) { ok = 0; SDL_Log("[test] il manque %s", f); } free(q); n++; }
        verifier(ok && n >= 30, "les musiques du jeu sont là"); ok = 1; n = 0;
        cJSON_ArrayForEach(e, sons3dJ("bruits")) { Son3 *b = bruitTrouver(e->string); int m = 0; if (b) for (int i = 0; i < b->n; i++) if (abs(b->d[i]) > m) m = abs(b->d[i]); if (m < 1500) { ok = 0; SDL_Log("[test] son absent ou muet : %s", e->string); } n++; }
        verifier(ok && n >= 90, "chaque son de la ferme, de l'arcade, des cartes et du dehors s'entend"); ok = 1;
        cJSON_ArrayForEach(e, sons3dJ("ambiances")) { const char *b = jstr(e, "boucle", ""); if (b[0] && !cJSON_GetObjectItem(sons3dJ("bruits"), b)) ok = 0; cJSON_ArrayForEach(s, cJSON_GetObjectItem(e, "sons")) if (!cJSON_GetObjectItem(sons3dJ("bruits"), s->valuestring)) ok = 0; }
        verifier(ok, "les ambiances n'utilisent que des sons connus"); ATH.phase = 1; AT.t = 0; return; }
    if (ATH.phase == 1) {
        verifier(aeIci("bourg-trefle", "printemps", 11, "beau", "village-printemps", "amb-vent-doux"), "Bourg-Trèfle au printemps");
        verifier(aeIci("bourg-trefle", "ete", 11, "beau", "village-ete", NULL) && aeIci("bourg-trefle", "automne", 11, "beau", "village-automne", NULL) && aeIci("bourg-trefle", "hiver", 11, "beau", "village-hiver", NULL), "une musique par saison au village");
        verifier(aeIci("bourg-trefle", "noel,hiver", 11, "beau", "noel", NULL) && aeIci("bourg-trefle", "halloween,automne", 22, "beau", "halloween", NULL), "les fêtes passent devant la saison");
        verifier(aeIci("bourg-trefle", "ete", 23, "beau", "village-nuit", "amb-grillons"), "la nuit : une autre musique, et les grillons");
        verifier(aeIci("bourg-trefle", "ete", 11, "pluie", "pluie", "amb-pluie") && aeIci("bourg-trefle", "ete", 11, "orage", "pluie", "amb-pluie"), "quand il pleut");
        verifier(aeIci("ferme", "ete", 11, "beau", "ferme", "amb-cigales") && aeIci("plage-des-marees", "ete", 11, "beau", "plage", "amb-vagues") && aeIci("desert-dore", "ete", 11, "beau", "desert", "amb-vent-doux"), "la ferme, la plage, le désert");
        verifier(aeIci("grotte-cristaux", "ete", 11, "beau", "grotte", "amb-grotte") && aeIci("village-sakura", "ete", 11, "beau", "sakura", NULL) && aeIci("club-cartes", "ete", 11, "beau", "club-cartes", NULL) && aeIci("place-des-jeux", "ete", 11, "beau", "fete", NULL), "la grotte, Sakura, le club de cartes, la Place des Jeux");
        aeIci("bourg-trefle", "ete", 11, "pluie", "pluie", NULL); snprintf(AMB.meteo, sizeof AMB.meteo, "pluie"); C.id[0] = 0; mondeEntrer("ma-maison", 3.5f, 4.5f); toWorldSong(); AMB.t = 0; ambianceMaj(.03f, 1, 1, M.x, M.z);
        verifier(!strcmp(mfNom, "maison") && aeBoucle("amb-pluie-toit") && !aeBoucle("amb-pluie"), "dans la maison : la pluie sur le toit");
        /* l'eau : plus forte tout près */
        aeIci("bourg-trefle", "ete", 11, "beau", "village-ete", NULL); float pres = 0, loin = 1; for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) { float v = eauProche(x + .5f, y + .5f); if (v > pres) pres = v; if (v < loin) loin = v; }
        verifier(pres == 1 && loin == 0, "l'eau s'entend au bord, et pas au loin");
        /* ce qui sort vraiment : la musique, l'ambiance seule, l'option, un son à droite */
        float mv = musVol, av = ambVol, fv = fxVol; musVol = .6f; ambVol = .7f; fxVol = 0; aeMelange(3, &g, &d); verifier(g > 200 && d > 200, "la musique et l'ambiance s'entendent, à gauche et à droite");
        musVol = 0; aeMelange(1, &g, &d); verifier(g > 5, "l'ambiance seule"); ambVol = 0; aeMelange(1, &g, &d); verifier(g < 5, "Sons d'ambiance à zéro : plus rien");
        fxVol = .7f; bruitPlace("ferme-vache", 1, 1, 1); aeMelange(.4f, &g, &d); verifier(d > g * 2 && d > 100, "un bruit à droite s'entend à droite"); musVol = mv; ambVol = av; fxVol = fv;
        /* les petits sons viennent d'eux-mêmes */
        aeIci("bourg-trefle", "printemps", 11, "beau", "village-printemps", NULL); int n0 = AMB.nsons; for (int k = 0; k < 900; k++) ambianceMaj(.03f, 1, 1, M.x, M.z); verifier(AMB.nsons >= n0 + 3 && AMB.nsons < n0 + 20, "au printemps, des oiseaux de temps en temps");
        for (int k = 0; k < 40; k++) ambianceMaj(.03f, 0, 0, 0, 0); verifier(!aeBoucle("amb-vent-doux"), "en combat, l'ambiance s'efface");
        /* la musique de la carte et celle choisie pour un moment passent devant ; la musique reprend où elle en était */
        snprintf(C.musique, sizeof C.musique, "volcan"); toWorldSong(); verifier(!strcmp(mfNom, "volcan"), "la musique propre à une carte passe devant"); C.musique[0] = 0; toWorldSong();
        aeMelange(2, &g, &d); int avant = stb_vorbis_get_sample_offset(MF.v); musiqueMoment("duel", mondeSong); verifier(!strcmp(mfNom, "duel"), "un duel de cartes a sa musique"); toWorldSong(); int apres = stb_vorbis_get_sample_offset(MF.v);
        verifier(!strcmp(mfNom, "village-printemps") && avant > SR && apres >= avant - SR, "après le duel, la musique du village reprend où elle en était");
        int j0 = bruitsJoues; bruit("carte-prendre"); bruit("arcade-tickets"); bruit("ferme-recolter"); verifier(bruitsJoues == j0 + 3, "les cartes, l'arcade et la ferme ont leurs sons"); verifier(!bruit("son-inconnu"), "un son inconnu laisse la place à l'ancien");
        menuOuvrir(); pageOuvrir(PG_OPTIONS); MN.sel = OPT_AMBIANCE; AMB_OPT = 4; IN.droite = 1; ATH.phase = 2; AT.t = 0; return; }
    if (ATH.phase == 2 && AT.t > .3f) { verifier(AMB_OPT == 5 && fabsf(ambVol - .5f) < .01f, "option « Sons d'ambiance »"); capture("103-option-ambiance"); ATH.phase = 3; AT.t = 0; return; }
    if (ATH.phase == 3 && AT.t > .1f) {
        AMB.force = 0; AMB_OPT = opt; ambVol = opt * .1f; for (int i = 0; i < NBOUCLES; i++) CAN[i].but = 0;
        MN.page = PG_AUCUNE; ETAT = E_MONDE; P = garde; SD.force[0] = 0; heureForcee = -1; meteoForcee[0] = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 22.5f, 17.5f); ATH.phase = 0; suivante(); }
}
