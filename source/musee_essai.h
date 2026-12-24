/* musee_essai.h — l'étape 109 du scénario (autotest.h) : les poissons et les insectes de saison, le filet, le musée, le carnet nature (steve, 2026-12-23).
   ANIMONE3D_ETAPE=109 ANIMONE3D_JUSQUA=109 tools/test_pc.sh base : elle seule. */
#pragma once
static char MUS_DATE[16];
static void musDate(const char *d) { snprintf(MUS_DATE, sizeof MUS_DATE, "%s", d); setenv("ANIMONE_DATE", d, 1); }
static void musAller(const char *c, float x, float z, float a) { char id[48]; snprintf(id, sizeof id, "%s", c); C.id[0] = 0; mondeEntrer(id, x, z); M.marche = 0; M.angle = a; M.y = hauteurSol(x, z); M.camAngle = a + PI; M.suiv = v3(x + .9f, M.y, z + .8f); CAMERA.voulu = 6; M.banniere = M.infoT = 0; M.nlignes = 0; M.vitesse = 0; }
static int musEauPres(int *px, int *pz) { for (int z = 2; z < C.H - 2; z++) for (int x = 2; x < C.L - 2; x++) if (!C.bloque[z][x] && C.bloque[z][x + 1] == 2 && C.bloque[z][x + 2] == 2) { *px = x; *pz = z; return 1; } return 0; }
static void musOffert(void) { for (int i = 0; i < NFAU; i++) { int k = faunePart(FAU[i].id, 1); P.faune[k].n = 1 + i % 3; P.faune[k].best = FAU[i].tmax; P.faune[k].don = 1; } }
static void autotestMusee(void) {
    static Partie garde; static char date0[16]; static int ok, px, pz, vus; static float ang; int m, n;
#define MU(p, d) (ATH.phase == (p) && AT.t > (d))
#define MU_FIN(p) { ATH.phase = (p); AT.t = 0; return; }
#define MU_BUDGET(t) do { SDL_Log("[test] %s : %d appels, %d triangles", t, STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "le budget : " t); } while (0)
    static int debut; if (!debut) { debut = 1; ATH.phase = 0; }      /* l'étape d'avant peut l'avoir laissée ailleurs */
    if (ATH.phase == 0) {
        garde = P; snprintf(date0, sizeof date0, "%s", getenv("ANIMONE_DATE") ? getenv("ANIMONE_DATE") : ""); heureForcee = 11; snprintf(meteoForcee, sizeof meteoForcee, "beau"); OPT.rencontres = 0; M.monture = M.surf = 0; PHYS_EAU = 0; MN.page = PG_AUCUNE; ETAT = E_MONDE; M.nlignes = 0;
        fauneCharger(); FA.force = 1; P.nfaune = P.museePalier = 0; P.nsac = 0; memset(P.outil, 0, sizeof P.outil); int po = 0, vides = 0, objets = 1, vit = 1, mois[2][13] = {{0}}; float s = 0;
        for (int i = 0; i < NFAU; i++) { Faune *f = &FAU[i]; po += f->poisson; Mesh me; V3 a, b; vides += !fauneMaille(f->id, &me, &a, &b); objets &= jnum(objetDe(f->id), "prix", 0) > 0 && f->texte[0]; static const char *BA[6] = {"riviere", "lac", "mer", "fleur", "arbre", "sol"}; int q = 0; for (int k = 0; k < 6; k++) q += museeVit(BA[k], f); vit &= q == 1; for (m = 1; m <= 12; m++) mois[f->poisson][m] += fauneMoisOk(f, m); s += (float)f->rarete; }
        verifier(NFAU == 72 && po == 36 && !vides && objets, "36 poissons et 36 insectes : un modèle, un prix et une description chacun"); verifier(vit, "chaque espèce a sa place dans un bassin ou un jardin du musée");
        ok = 1; for (m = 1; m <= 12; m++) ok &= mois[1][m] >= 12 && mois[0][m] >= 4; verifier(ok, "chaque mois a ses poissons et ses insectes");
        Faune *an = &FAU[fauneIdx("poisson-anguille")], *cp = &FAU[fauneIdx("insecte-cerisier")]; verifier(fauneHeureOk(an, 23) && fauneHeureOk(an, 3) && !fauneHeureOk(an, 12) && fauneMoisOk(an, 7) && !fauneMoisOk(an, 12) && fauneMoisOk(cp, 4) && !fauneMoisOk(cp, 5), "les mois et les heures (même après minuit)");
        musDate("2026-05-12"); musAller("route-2", -1, -1, 0); ok = musEauPres(&px, &pz); if (!ok) { musAller("bourg-trefle", 20.5f, 14.5f, PI / 2); ok = musEauPres(&px, &pz); }
        verifier(ok, "de l'eau où pêcher"); musAller(C.id, px + .5f, pz + .5f, PI / 2); vus = 0; for (int i = 0; i < 60; i++) { int e = fauneTirer(1, fauneEau(px + 1, pz), -1, -1); vus += e >= 0 && fauneMaintenant(&FAU[e]) && FAU[e].poisson; } verifier(vus == 60, "on ne tire que des poissons de saison, de cette eau");
        verifier(pecheEssayer(), "lancer la ligne"); PE.fa = fauneIdx("poisson-truite"); PE.attente = 1.6f; M.camAngle = ang = -PI / 2 + .5f; CAMERA.voulu = 5; MU_FIN(1); }
    if (MU(1, 1.45f)) { capture("109a-ombre-du-poisson"); MU_FIN(2); }
    if (ATH.phase == 2) { if (PE.etat == PE_TOUCHE) { IN.a = 1; MU_FIN(3); } if (AT.t > 6) { verifier(0, "le poisson mord"); MU_FIN(4); } return; }
    if (ATH.phase == 3) { if (PE.etat == PE_FERRER && AT.t > .15f) { PE.aiguille = PE.zone + PE.zoneL / 2; IN.a = 1; AT.t = 0; } if (PE.etat == PE_SORT) MU_FIN(31); if (AT.t > 5) { verifier(0, "le poisson est ferré"); MU_FIN(4); } return; }
    if (MU(31, .55f)) { capture("109b-il-bondit"); MU_FIN(32); }
    if (ATH.phase == 32 && FA.montre) M.camAngle = M.angle + .3f;
    if (ATH.phase == 32 && FA.montre && FA.montreT < 1.2f) { capture("109c-le-poisson"); verifier(ETAT == E_MONDE && sacCompte("poisson-truite") == 1 && fauneVue(fauneIdx("poisson-truite")) == 1 && P.faune[0].best >= 15, "un poisson pêché : pas de combat, il va dans le sac et le carnet"); MU_FIN(33); }
    if (ATH.phase == 32 && AT.t > 4) { verifier(0, "le héros montre son poisson"); MU_FIN(4); }
    if (ATH.phase == 33 && M.nlignes) { verifier(M.nlignes >= 2, "« Pêché : Truite… » et sa description"); capture("109d-peche"); MU_FIN(4); }
    if (MU(4, .2f)) {       /* les insectes : le papillon sur les fleurs, à attraper au filet */
        M.nlignes = 0; FA.montre = 0; musDate("2026-05-12"); musAller("route-1", -1, -1, 0); int ins = 0; for (int i = 0; i < 40; i++) { int e = fauneTirer(0, 0, milieuIci(), -1); ins += e >= 0 && !FAU[e].poisson && fauneMaintenant(&FAU[e]); } verifier(ins == 40, "des insectes de saison sur la Route 1");
        memset(FA.i, 0, sizeof FA.i); snprintf(FA.carte, sizeof FA.carte, "%s", C.id); static const char *Q[5] = {"insecte-citron", "insecte-coccinelle", "insecte-cigale", "insecte-libellule", "insecte-sauterelle"}; n = 0; for (int i = 0; i < 5; i++) { int pose = 0; for (int k = 0; k < 5 && !pose; k++) pose = insNaitre(&FA.i[i], fauneIdx(Q[i]), 1.5f, 13); n += pose; }      /* la place est tirée au hasard : plusieurs essais */ verifier(n >= 3, "ils trouvent leur place : fleurs, sol, arbres, eau"); memset(FA.i, 0, sizeof FA.i);      /* (ils gêneraient le papillon de la suite) */
        Insecte *s = &FA.i[0]; if (!s->on) { memset(s, 0, sizeof *s); s->on = 1; s->esp = fauneIdx("insecte-citron"); }
        ok = 0; for (int z = 3; z < C.H - 4 && !ok; z++) for (int x = 3; x < C.L - 3 && !ok; x++) { int l = 1; for (int d = 0; d < 3; d++) l &= insSol(x, z + d) && !C.herbe[z + d][x]; for (int k = 0; k < C.npnj; k++) l &= fabsf(C.pnj[k].x - x - .5f) + fabsf(C.pnj[k].z - z - 1) > 4; if (l) { ok = 1; s->x = s->bx = x + .5f; s->z = s->bz = z + .5f; s->y = hauteurSol(s->x, s->z); s->p = v3(s->x, s->y, s->z); } }      /* loin des habitants, de la place devant */
        verifier(ok, "un papillon près de nous"); musAller("route-1", s->bx, s->bz + 1.6f, PI); snprintf(FA.carte, sizeof FA.carte, "%s", C.id); M.camAngle = .5f; CAMERA.voulu = 4.5f; vus = sacCompte(FA.objet); MU_FIN(5); }
    if (MU(5, .5f)) { Insecte *s = &FA.i[0]; if (AT.t < 8 && insDevant(1.6f) != 0) { M.angle = atan2f(s->p.x - M.x, s->p.z - M.z); return; }
        verifier(insDevant(filetPortee()) == 0 && s->peur < .5f, "immobile, il ne s'enfuit pas"); capture("109e-papillon"); MU_FIN(51); }
    if (MU(51, .05f)) { verifier(!vus && fauneInteragir() && M.nlignes == 1 && FA.coup == 0, "sans filet : on nous dit où en trouver un"); M.nlignes = 0; sacAjouter(FA.objet, 1); verifier(outilNiveau("filet") == 1, "le filet en bois"); IN.a = 1; MU_FIN(6); }
    if (MU(6, .22f)) { capture("109f-coup-de-filet"); verifier(FA.coup > 0 || FA.montre, "A : un coup de filet"); MU_FIN(7); }
    if (ATH.phase == 7 && FA.montre && FA.montreT < 1.3f) { capture("109g-attrape"); verifier(sacCompte("insecte-citron") == 1, "le papillon est attrapé"); MU_FIN(8); }
    if (ATH.phase == 7 && AT.t > 4) { verifier(0, "le papillon est attrapé"); MU_FIN(8); }
    if (MU(8, 1.8f)) { M.nlignes = 0; Insecte *s = &FA.i[1]; insNaitre(s, fauneIdx("insecte-coccinelle"), 2.5f, 5); if (!s->on) insNaitre(s, fauneIdx("insecte-coccinelle"), 1, 14); s->peur = 1.5f; ok = s->on; M.vitesse = 0; MU_FIN(9); }
    if (MU(9, .3f)) { verifier(ok && FA.i[1].etat == IN_FUIT, "un insecte effrayé s'enfuit"); memset(FA.i, 0, sizeof FA.i); heureForcee = 22;       /* la nuit : lucioles et insectes des arbres */
        musAller("bourg-trefle", 19.5f, 15.5f, PI / 2); snprintf(FA.carte, sizeof FA.carte, "%s", C.id); static const char *Q[8] = {"insecte-luciole", "insecte-luciole", "insecte-luciole", "insecte-luciole-bleue", "insecte-phalene", "insecte-grillon", "insecte-araignee", "insecte-lucane"}; for (int i = 0; i < 8; i++) insNaitre(&FA.i[i], fauneIdx(Q[i]), 1.8f, 7); MU_FIN(10); }
    if (MU(10, .6f)) { capture("109h-la-nuit"); MU_BUDGET("les insectes la nuit"); MU_FIN(101); }
    if (MU(101, .05f)) { heureForcee = 11; memset(FA.i, 0, sizeof FA.i);
        musAller("bourg-trefle", 22.5f, 12.5f, PI); int por = -1; for (int k = 0; k < C.npass; k++) if (!strcmp(C.pass[k].carte, "musee")) por = k; verifier(por >= 0, "la porte du musée dans le village"); if (por >= 0) { ok = 1; int x = C.pass[por].x, y = C.pass[por].y; for (int k = 0; k < C.npnj; k++) ok &= fabsf(C.pnj[k].x - x - .5f) + fabsf(C.pnj[k].z - y - .5f) > 1; verifier(ok && !C.bloque[y + 1][x], "on peut entrer au musée"); musAller("bourg-trefle", x + .5f, y + 2.5f, PI); px = x; pz = y + 1; } M.camAngle = .35f; CAMERA.voulu = 9; MU_FIN(11); }
    if (MU(11, .5f)) { capture("109i-le-musee"); MU_BUDGET("le village avec le musée"); MU_FIN(111); }
    if (MU(111, .05f)) { musAller("musee", 6.5f, 2.6f, PI); int s = 0; for (int k = 0; k < C.npass; k++) if (!strcmp(C.pass[k].carte, "bourg-trefle")) s = C.pass[k].vx == px && C.pass[k].vy == pz; verifier(s, "la sortie du musée ramène devant sa porte"); M.camAngle = 0; CAMERA.voulu = 7; P.nsac = 0; sacAjouter("poisson-truite", 1); sacAjouter("insecte-citron", 3); MU_FIN(12); }
    if (MU(12, .5f)) { capture("109j-le-hall"); MU_FIN(121); }
    if (MU(121, .05f)) { Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].role, "conservateur")) h = &C.pnj[i]; verifier(h != NULL, "le conservateur"); if (!h) MU_FIN(20);
        histoireParler(h); verifier(sacCompte(FA.objet) == 1 && M.nlignes >= 3, "la première fois, il offre le filet à insectes"); M.nlignes = 0; histoireParler(h); verifier(V.choix && V.nchoix == 4, "puis il propose ses services"); MU_FIN(13); }
    if (MU(13, .3f)) { capture("109k-conservateur"); MU_FIN(131); }
    if (MU(131, .05f)) { int a = P.argent; for (int i = 0; i < 3; i++) { int e = fauneIdx(i ? i == 1 ? "poisson-gardon" : "insecte-abeille" : "poisson-goujon"); sacAjouter(FAU[e].id, 1); } V.choix = 0; museeChoix(0); int off; museeTotal(&off);
        verifier(off == 5 && sacCompte("insecte-citron") == 2 && !sacCompte("poisson-truite") && P.argent > a, "offrir : un exemplaire de chaque nouvelle espèce, contre des pièces"); verifier(P.museePalier == 1 && M.nlignes >= 3, "cinq espèces : le premier cadeau du musée"); a = P.argent; M.nlignes = 0; int g = museeDoubles(&n); museeChoix(1); verifier(n == 2 && g > 0 && P.argent == a + g && !sacCompte("insecte-citron"), "vendre ses doubles");
        char *t = sauvegardeTexte(); Partie av = P; int c = chargerTexte(t); free(t); verifier(c && P.nfaune == av.nfaune && P.museePalier == 1 && fauneOfferte(fauneIdx("poisson-truite")) && fabsf(P.faune[0].best - av.faune[0].best) < .11f, "la partie retient la collection"); P = av; M.nlignes = 0;
        musOffert(); musAller("musee-aquarium", 6.5f, 6.2f, PI); M.camAngle = 0; CAMERA.voulu = 8.5f; MU_FIN(14); }
    if (MU(14, .6f)) { capture("109l-aquarium"); MU_BUDGET("l'aquarium plein"); int k = 0; for (int i = 0; i < C.npnj; i++) k += C.pnj[i].sorte == HB_MUSEE; verifier(k == 3, "l'aquarium a trois bassins"); MU_FIN(141); }
    if (MU(141, .05f)) { musAller("musee-aquarium", 10.5f, 5.f, PI); CAMERA.voulu = 3.6f; MU_FIN(15); }
    if (MU(15, .5f)) { capture("109m-bassin"); MU_FIN(151); }
    if (MU(151, .05f)) { verifier(museeInteragir() && M.nlignes >= 2, "A devant un bassin : ce qu'il abrite"); M.nlignes = 0; musAller("musee-serre", 6.5f, 6.2f, PI); M.camAngle = 0; CAMERA.voulu = 8.5f; MU_FIN(16); }
    if (MU(16, .6f)) { capture("109n-serre"); MU_BUDGET("la serre pleine"); MU_FIN(161); }
    if (MU(161, .05f)) { musAller("musee-serre", 6.5f, 5.f, PI); CAMERA.voulu = 3.6f; MU_FIN(17); }
    if (MU(17, .5f)) { capture("109o-jardin"); MU_FIN(171); }
    if (MU(171, .05f)) { P.nfaune = 0; for (int i = 0; i < NFAU; i++) if (i % 3 != 1) { int k = faunePart(FAU[i].id, 1); P.faune[k].n = 1 + i % 4; P.faune[k].best = FAU[i].tmax; P.faune[k].don = i % 2; } menuOuvrir(); MN.sel = menuIdx(MN_NATURE); verifier(MN.sel >= 0, "le menu a le carnet nature"); museeOuvrir(0); MN.sel = 6; MU_FIN(18); }
    if (MU(18, .5f)) { capture("109p-carnet-poissons"); MU_FIN(181); }
    if (MU(181, .05f)) { IN.rb = 1; MU_FIN(19); }
    if (MU(19, .5f)) { verifier(MUS.onglet == 1 && MUS.n == 36, "L / R : les insectes"); MN.sel = 1; MU_FIN(21); }
    if (MU(21, .5f)) { capture("109q-carnet-insectes"); MU_FIN(211); }
    if (MU(211, .05f)) { IN.y = 1; MU_FIN(22); }
    if (MU(22, .4f)) { ok = MUS.moment && MUS.n > 0 && MUS.n < 36; for (int i = 0; i < MUS.n; i++) ok &= fauneMaintenant(&FAU[MUS.l[i]]); verifier(ok, "Y : seulement ceux du moment"); capture("109r-carnet-en-ce-moment"); verifier(glGetError() == GL_NO_ERROR, "pas d'erreur OpenGL au musée"); MU_FIN(20); }
    if (MU(20, .05f)) { P = garde; FA.force = 0; memset(FA.i, 0, sizeof FA.i); MN.page = PG_AUCUNE; M.nlignes = 0; V.choix = 0; heureForcee = -1; meteoForcee[0] = 0; if (date0[0]) musDate(date0); else unsetenv("ANIMONE_DATE"); mondeEntrer("bourg-trefle", 22.5f, 17.5f); ATH.phase = 0; suivante(); }
#undef MU
#undef MU_FIN
#undef MU_BUDGET
}
