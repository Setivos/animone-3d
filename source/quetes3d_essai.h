/* quetes3d_essai.h — l'étape des quêtes du scénario (autotest.h) : toutes les quêtes de quetes3d.json jouées de bout en bout par un petit robot, puis le Val
   d'Aquarelle : l'entrée par le tableau, les couleurs qui reviennent, le carnet, la quête suivie, l'écran de fin de chapitre, une image de chaque carte.
   ANIMONE3D_QUETE=<id> : cette quête seulement ; ANIMONE3D_QUETES_VUES=1 : seulement les images ; ANIMONE3D_QUETES_PHASE=<n> : à partir de là. */
#pragma once
static struct { int phase, i, k, max, maxA, jouees; Partie garde; char pire[40]; } QT;
static void qtAller(const char *carte, float x, float z, float cam, float dist) {
    C.id[0] = 0; mondeEntrer(carte, x, z); M.x = x; M.z = z; M.y = hauteurSol(x, z); M.caseX = (int)x; M.caseZ = (int)z; M.angle = 0; M.camAngle = cam; CAMERA.voulu = dist; M.suiv = v3(x - .9f, M.y, z + .4f);
    M.banniere = M.infoT = 0; M.nlignes = 0; ETAT = E_MONDE; Q3.t = 0; SVG.force = 0;
}
/* lire tout ce qui se dit, choisir la bonne réponse, sans attendre d'image */
static int QT_COMBATS;
static void qtLire(int oui) {
    for (int n = 0; n < 60 && (M.nlignes || H.noeud || H.finale); n++) {
        if (M.nlignes) { M.nlignes = 0; M.ligne = 0; void (*f)(void) = M.apresLignes; M.apresLignes = NULL; if (f) f(); if (ETAT == E_COMBAT) { QT_COMBATS++; if (H.drapCombat[0]) poserDrap(H.drapCombat); H.drapCombat[0] = 0; ETAT = E_MONDE; B.etat = 0; conversationFin(); } continue; }
        if (H.noeud && H.nrep) { int s = 0; cJSON *l = cJSON_GetObjectItem(H.noeud, "reponses"); if (oui) for (int i = 0; i < H.nrep; i++) if (cJSON_IsTrue(cJSON_GetObjectItem(cJSON_GetArrayItem(l, H.idx[i]), "bon"))) { s = i; break; } replChoisir(oui ? s : H.nrep - 1); continue; }
        break; }
    if (ETAT == E_EVOLUTION) ETAT = E_MONDE;
}
static Habitant *qtTrouver(const char *nom) { for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].nom, nom) && !C.pnj[i].cache) return &C.pnj[i]; return NULL; }
static int qtParler(const char *carte, const char *nom) {
    if (strcmp(C.id, carte)) qtAller(carte, 2.5f, 2.5f, 0, 8); histoireCarte();
    Habitant *h = qtTrouver(nom); if (!h) return 0;
    if (h->sorte == HB_DRESSEUR) { char k[80]; cleDresseur(h, k, sizeof k); ajouterDrap(k); }
    atDevant(h); histoireParler(h); qtLire(1); return 1;
}
/* « nuit » ou « jour » : l'heure qu'il faut */
static void qtMoment(const cJSON *j) { heureForcee = !strcmp(jstr((cJSON *)j, "moment", ""), "nuit") ? 23 : 12; }
/* une étape : ce que le joueur ferait ; 0 et un message si quelque chose manque */
static int qtEtape(int q, char *pb, size_t n) {
    const EtapeQ *e = q3Courante(q); int k = e->k; pb[0] = 0; if (e->j) qtMoment(e->j);
    if (!e->j) { snprintf(pb, n, "étape sans données"); return 0; }
    switch (e->type) {
    case QO_PARLER: {
        const char *av = jstr(e->j, "avec", ""), *pr = jstr(e->j, "prendre", "");
        if (pr[0]) { char id[40]; int nb = lireDon(pr, id, sizeof id); sacAjouter(id, nb); }
        if (av[0]) { int es = !strncmp(av, "type:", 5) ? -1 : espIdx(av); if (es < 0 && !strncmp(av, "type:", 5)) for (int i = 0; i < NESP && es < 0; i++) { Mon m = nouveauMon(i, 20); if (aLeType(&m, av + 5)) es = i; }
            P.equipe[0] = nouveauMon(es >= 0 ? es : 0, 20); if (!strncmp(av, "variante:", 9)) P.equipe[0].variante = varianteIdx("pastel"); }
        if (!qtParler(e->carte, e->id)) { snprintf(pb, n, "%s n'est pas là (%s)", e->id, e->carte); return 0; } } break;
    case QO_ALLER: qtAller(e->carte, 2.5f, 2.5f, 0, 8);
        if (cJSON_GetObjectItem(e->j, "x") || cJSON_GetObjectItem(e->j, "lieu")) { q3Lieux(e); if (!Q3.nlieu) { snprintf(pb, n, "aucun endroit où aller"); return 0; } M.x = Q3.lieu[0].x + .5f; M.z = Q3.lieu[0].z + .5f; }
        quetes3dMaj(.1f); qtLire(1); break;
    case QO_CHERCHER: qtAller(e->carte, 2.5f, 2.5f, 0, 8); q3Lieux(e); if (Q3.nlieu < e->nombre) { snprintf(pb, n, "%d endroits trouvés sur %d (%s)", Q3.nlieu, e->nombre, e->carte); return 0; }
        for (int i = 0; i < e->nombre; i++) { M.x = Q3.lieu[i].x + .5f; M.z = Q3.lieu[i].z + .5f; if (!q3Fouiller()) { snprintf(pb, n, "rien à ramasser au n° %d", i + 1); return 0; } qtLire(1); } break;
    case QO_FAIRE: { const char *ca = jstr(e->j, "carte", ""), *es = jstr(e->j, "espece", ""), *va = jstr(e->j, "variante", ""), *pr = jstr(e->j, "pres", ""); if (ca[0] && strcmp(ca, C.id)) qtAller(ca, 2.5f, 2.5f, 0, 8);
        if ((int)jnum(e->j, "region", 0)) qtAller("champs-arc-en-ciel", 2.5f, 2.5f, 0, 8);
        if (pr[0]) { histoireCarte(); Habitant *h = qtTrouver(pr); if (!h) { snprintf(pb, n, "%s n'est pas là (%s)", pr, C.id); return 0; } atDevant(h); }
        Mon m = nouveauMon(es[0] ? espIdx(es) : 0, 20); if (va[0]) m.variante = varianteIdx(!strcmp(va, "toutes") ? "pastel" : va);
        for (int i = 0; i < e->nombre; i++) q3Fait(e->id, &m); } break;
    case QO_OBJET: sacAjouter(e->id, e->nombre); break;
    case QO_ATTRAPER: { int s = espIdx(e->id); if (s < 0) { snprintf(pb, n, "Animone inconnu : %s", e->id); return 0; } P.attrapes[s] = P.vus[s] = 1; P.equipe[1] = nouveauMon(s, 20); } break;
    case QO_ESPECES: for (int i = 0; i < NESP && i < e->nombre; i++) P.attrapes[i] = 1; break;
    case QO_DRAPEAU: poserDrap(e->id); break;
    default: { char c[64]; q3Cle(e, c, sizeof c); poserDrap(c); } break;
    }
    H.finale = NULL; q3Regarder(); if (queteEtat(q) == 1 && queteEtape(&QU[q]) <= k) { snprintf(pb, n, "l'étape ne se termine pas"); return 0; }
    return 1;
}
/* une quête entière : la demander, chaque étape, la rendre */
static int qtQuete(int q) {
    char pb[160] = "", b[260], d[64]; Partie g = P;
    if (QU[q].apres[0]) { snprintf(d, sizeof d, "quete:%s:finie", QU[q].apres); poserDrap(d); }
    { const char *si = QU[q].si; char mot[64]; int n = 0; for (const char *c = si; ; c++) { if (*c && !strchr(" &|", *c)) { if (n < 63) mot[n++] = *c; } else { mot[n] = 0; if (n && mot[0] != '!') poserDrap(mot); n = 0; if (!*c) break; } } }
    if (!strcmp(QU[q].id, "gomme-repentie")) poserDrap("gribouille-bleu");
    heureForcee = 12; int riche = cJSON_GetObjectItem(QU[q].j, "debut") != NULL, ok = 1;
    if (riche) { if (!qtParler(QU[q].donCarte, QU[q].donQui)) { ok = 0; snprintf(pb, sizeof pb, "%s n'est pas là", QU[q].donQui); } } else { snprintf(d, sizeof d, "quete:%s", QU[q].id); poserDrap(d); }
    if (ok && !queteEtat(q)) { ok = 0; snprintf(pb, sizeof pb, "elle ne commence pas"); }
    for (int n = 0; ok && n < 40 && queteEtat(q) == 1; n++) ok = qtEtape(q, pb, sizeof pb);
    if (ok && queteEtat(q) != 2) { ok = 0; snprintf(pb, sizeof pb, "les étapes ne finissent pas (%d)", queteEtat(q)); }
    heureForcee = 12; if (ok && cJSON_GetObjectItem(QU[q].j, "fin") && QU[q].donQui[0]) { if (!qtParler(QU[q].donCarte, QU[q].donQui)) { ok = 0; snprintf(pb, sizeof pb, "%s n'est plus là", QU[q].donQui); } else if (queteEtat(q) != 3) { ok = 0; snprintf(pb, sizeof pb, "elle ne se rend pas"); } }
    snprintf(b, sizeof b, "quête « %s » : %s%s%s", QU[q].nom, ok ? "jouée jusqu'au bout" : pb, pb[0] ? "" : "", ""); verifier(ok, b); conversationFin(); M.nlignes = 0; Q3.chap = 0; P = g; P.drapVer++; drapChange(); Q3.suivVu = 0; return ok;
}
static void qtMesure(const char *c) { if (STATS_IMAGE.triangles > QT.max) { QT.max = STATS_IMAGE.triangles; snprintf(QT.pire, sizeof QT.pire, "%s", c); } if (STATS_IMAGE.appels > QT.maxA) QT.maxA = STATS_IMAGE.appels; }
static const struct { const char *carte; float x, z, cam, dist; int heure; const char *drap, *nom; } QT_VUES[] = {
    {"bourg-trefle", 43.4f, 7.2f, -.35f, 6.5f, 11, "", "a-chevalet"}, {"sentier-des-pinceaux", 14, 17.5f, .2f, 9, 11, "", "b-sentier-pale"}, {"bourg-pastel", 17, 19, .15f, 11, 11, "", "c-bourg-pale"},
    {"bourg-pastel", 17, 19, .15f, 11, 11, "pigment-jaune", "d-bourg-jaune"}, {"bourg-pastel", 17, 19, .15f, 11, 11, "pigment-bleu", "e-bourg-bleu"}, {"bourg-pastel", 17, 19, .15f, 11, 11, "pigment-rouge", "f-bourg-couleurs"}, {"bourg-pastel", 9, 9.5f, -.2f, 9, 19, "", "g-bourg-soir"},
    {"champs-arc-en-ciel", 13.5f, 15, .25f, 11, 11, "", "h-champs"}, {"lac-des-reflets", 15.5f, 9.5f, .5f, 10, 11, "", "i-lac"}, {"grotte-des-pigments", 12, 15.5f, .1f, 8, 11, "", "j-grotte"}, {"foret-d-encre", 14.5f, 8, .1f, 9, 11, "", "k-foret"}, {"tour-du-croquis", 6.5f, 7, 0, 8, 11, "", "l-tour"},
    {"arene-bourg-pastel", 4.5f, 6, 0, 8, 11, "", "m-arene"}, {"galerie-pastel", 4.5f, 4.5f, 0, 7, 11, "", "n-galerie"}, {"boutique-pastel", 4.5f, 3.5f, 0, 6, 11, "", "o-boutique"}, {"nid-pastel", 3.5f, 3.5f, 0, 6, 11, "", "p-nid"}, {"maison-de-la-mairesse", 3.5f, 3.5f, 0, 6, 11, "", "q-mairesse"}};
static int quetes3dEssai(void) {
    #define QTS do { QT.phase++; QT.k = 0; AT.t = 0; } while (0)
    int nv = (int)(sizeof QT_VUES / sizeof *QT_VUES);
    switch (QT.phase) {
    case 0: {
        QT.garde = P; P.ndrap = 0; drapChange();      /* une partie neuve : les étapes d'avant ont fini l'histoire du Baron et gagné des badges */
        int n0 = NQU; q3Recharger(1); snprintf(meteoForcee, sizeof meteoForcee, "beau"); heureForcee = 11; M.monture = M.surf = 0; PHYS_EAU = 0; MN.page = PG_AUCUNE; OPT.rencontres = 0; VUE_DRESSEURS = 0; H.carnet = 0;
        P.n = 3; for (int i = 0; i < 3; i++) P.equipe[i] = nouveauMon(espIdx(i == 0 ? "trefflin" : i == 1 ? "pioupette" : "champichou"), 22);
        verifier(NQU > n0 + 20, "les quêtes de la 3D s'ajoutent à celles d'Animone 2D"); int r = 0, g = 0; for (int i = 0; i < NQU; i++) { r += QU[i].riche && QU[i].et[0].j != NULL; g += QU[i].donQui[0] != 0; } verifier(r >= 58 && g >= 55, "les quêtes refaites, et qui donne chaque quête");
        verifier(varianteIdx("arcenciel") > 0 && varianteIdx("croquis") > 0, "les variantes de couleur du val");
        QT.i = 0; QTS; if (getenv("ANIMONE3D_QUETES_VUES")) QT.i = NQU; if (getenv("ANIMONE3D_QUETES_PHASE")) { QT.phase = atoi(getenv("ANIMONE3D_QUETES_PHASE")); poserDrap("badges-r1-1"); poserDrap("pigment-jaune"); poserDrap("pigment-bleu"); poserDrap("pigment-rouge"); } } break;
    case 1: { const char *q = getenv("ANIMONE3D_QUETE"); while (QT.i < NQU && (!QU[QT.i].riche || !QU[QT.i].et[0].j || (q && strcmp(q, QU[QT.i].id)))) QT.i++;        /* une quête par image */
        if (QT.i < NQU) { qtQuete(QT.i++); break; }
        if (!getenv("ANIMONE3D_QUETES_VUES") && !q) verifier(QT_COMBATS >= 4, "les combats des quêtes se lancent"); QT.i = 0; if (q) { QT.phase = 90; break; } QTS; } break;
    /* le tableau : fermé sans badge, puis Lavande donne la quête ; on entre, l'étape « aller » se fait, la quête suivie s'affiche */
    case 2: { Q3.bravoT = 0; nrecus = 0; qtAller("bourg-trefle", 45.6f, 7.2f, .5f, 6.5f); const Passage *p = NULL; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, "sentier-des-pinceaux")) p = &C.pass[i];
        verifier(p && !condition(p->si) && p->refus[0], "sans badge, le tableau reste fermé"); verifier(qtTrouver("Peintre Lavande") == NULL, "la peintre arrive avec le premier badge"); poserDrap("badges-r1-1"); histoireCarte();
        verifier(p && condition(p->si) && qtTrouver("Peintre Lavande"), "avec un badge, le tableau s'ouvre et la peintre est là"); Habitant *h = qtTrouver("Peintre Lavande"); if (h) { atDevant(h); histoireParler(h); } QTS; } break;
    case 3: if (AT.t < .6f) break; if (!QT.k) { QT.k = 1; capture("107-parler-lavande"); break; } qtLire(1); verifier(queteEtat(queteIdx("le-tableau-pale")) == 1 && q3Suivie() == queteIdx("le-tableau-pale"), "la quête commence, et elle est suivie"); QTS; break;
    case 4: if (AT.t < .8f) break; if (!QT.k) { QT.k = 1; capture("107-suivi-porte"); break; } { float x, z; char l[70]; verifier(q3But(q3Suivie(), &x, &z, l, sizeof l) == 2 && strstr(l, "Sentier"), "la flèche montre le tableau"); }
        qtAller("sentier-des-pinceaux", 14, 17.5f, .2f, 8); QTS; break;
    case 5: if (AT.t < 1.2f) { if (AT.t > .2f && !QT.k) { q3Lieux(&QU[queteIdx("le-tableau-pale")].et[0]); if (Q3.nlieu) { M.x = Q3.lieu[0].x + .5f; M.z = Q3.lieu[0].z + .5f; Q3.t = 0; QT.k = 1; } } break; }
        qtLire(1); verifier(aDrap("etape:le-tableau-pale:0"), "arriver quelque part finit l'étape"); verifier(PEINT.on && PEINT.r < .2f, "le val est tout pâle"); QTS; break;
    case 6: if (AT.t < .9f) break; capture("107-suivi-chercher"); QTS; break;
    case 7: if (AT.t < .2f) break; { int e = espIdx("fleurette"), v = 0, n0 = P.n; Mon m; (void)n0; for (int i = 0; i < 200; i++) v += varianteTirage() > 0; verifier(v > 50 && v < 130 && e >= 0, "au val, les Animones ont souvent une autre couleur"); m = nouveauMon(e, 20); (void)m; }
        verifier(q3Niveau(30) >= 19 && q3Niveau(30) <= 22, "les niveaux du val suivent ceux de l'équipe"); QT.i = 0; QTS; break;
    case 8: if (QT.i >= nv) { QTS; break; }
        if (!QT.k) { QT.k = 1; heureForcee = QT_VUES[QT.i].heure; if (QT_VUES[QT.i].drap[0]) poserDrap(QT_VUES[QT.i].drap); if (!strcmp(QT_VUES[QT.i].carte, "tour-du-croquis")) poserDrap("quete:les-couleurs-envolees"); q3Suivre(-1); qtAller(QT_VUES[QT.i].carte, QT_VUES[QT.i].x, QT_VUES[QT.i].z, QT_VUES[QT.i].cam, QT_VUES[QT.i].dist); AT.t = 0; break; }
        M.banniere = M.infoT = 0; if (AT.t > (QT_VUES[QT.i].drap[0] ? 2.8f : .7f)) { char c[60]; qtMesure(C.id); snprintf(c, sizeof c, "107%s", QT_VUES[QT.i].nom); capture(c); QT.i++; QT.k = 0; AT.t = 0; } break;
    case 9: { char b[160]; snprintf(b, sizeof b, "budget du val : %d appels, %d triangles au plus (%s)", QT.maxA, QT.max, QT.pire); verifier(QT.maxA <= 300 && QT.max <= 150000, b); verifier(!PEINT.on, "les trois pigments rendent les couleurs");
        poserDrap("quete:tarte-mamie"); poserDrap("quete:papillons-de-papier"); poserDrap("quete:lucioly-noe:finie"); poserDrap("quete:lucioly-noe"); qtAller("bourg-pastel", 17, 19, .15f, 9); q3Suivre(queteIdx("papillons-de-papier")); H.carnet = 1; H.carnetCat = 0; H.carnetSel = H.carnetTop = 0; QTS; } break;
    case 10: if (AT.t < .4f) break; if (QT.k < 3) { static const char *N[3] = {"107r-carnet", "107s-carnet-decouvrir", "107t-carnet-reussies"}; if (AT.t > .4f * (QT.k + 1)) { H.carnetCat = QT.k; H.carnetSel = 0; if (AT.t > .4f * (QT.k + 1) + .2f) { capture(N[QT.k]); QT.k++; AT.t = .4f * (QT.k); } } break; } H.carnet = 0; QTS; break;
    /* la fin du chapitre : rendre la dernière quête, l'Animone arc-en-ciel, l'écran */
    case 11: { int q = queteIdx("les-couleurs-envolees"); char k[64]; poserDrap("gribouille-jaune"); poserDrap("quete:les-couleurs-envolees"); for (int i = 0; i < QU[q].net; i++) { snprintf(k, sizeof k, "etape:les-couleurs-envolees:%d", i); poserDrap(k); } sacAjouter("gateau-etoile", 1); int n = P.n, r = P.nres;
        verifier(queteEtat(q) == 2, "l'histoire du val est prête à finir"); qtParler("bourg-pastel", "Mairesse Sanguine"); verifier(queteEtat(q) == 3 && Q3.chap, "la fin ouvre l'écran du chapitre"); verifier(P.n + P.nres > n + r, "un Animone arc-en-ciel nous rejoint"); M.nlignes = 0; QTS; } break;
    case 12: if (AT.t < 2.2f) break; if (!QT.k) { QT.k = 1; capture("107u-fin-chapitre"); break; } if (QT.k == 1) { QT.k = 2; IN.a = 1; AT.t = 1.9f; break; } verifier(!Q3.chap, "A referme l'écran"); Habitant *h = qtTrouver("Gribouille"); verifier(h != NULL, "Gribouille vit au bourg, en couleurs"); if (h) { atDevant(h); atCamLibre(); CAMERA.voulu = 5; } QTS; break;
    case 13: if (AT.t < .7f) break; capture("107v-gribouille"); QTS; break;
    default: if (AT.t < .2f && QT.phase != 90) break;
        q3Recharger(0); P = QT.garde; P.drapVer++; drapChange(); PEINT.on = 0; heureForcee = -1; meteoForcee[0] = 0; H.carnet = 0; CAMERA.voulu = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 22.5f, 17.5f); M.nlignes = 0; memset(&QT, 0, sizeof QT.phase); QT.phase = 0; return 1;
    }
    return 0;
    #undef QTS
}
