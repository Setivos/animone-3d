/* tutos.h — les tutoriels, comme Animone 2D (source/quetes.h, « les tutoriels ») : des quêtes de contenu/tutoriels.json
   (chargées avec les autres par histoireCharger : Quete.tuto, TUTO, TUTOR) qui commencent et finissent toutes seules.
   Chaque seconde, quand le joueur est libre dans le monde : un tutoriel fini est rendu (avec sa récompense), puis un nouveau
   commence s'il y a de la place (réglage « en_meme_temps »), que celui d'avant est fini et que sa condition « si » est vraie.
   Leurs étapes sont des compteurs (compter() de succes.h : « ouvrir-carnet », « calin », « planter »…).
   Le joueur peut les couper (Options → Tutoriels : drapeau « tuto:non »). Pendant les tests automatiques, ils dorment (sauf tutoForce).
   Un bandeau rappelle l'étape en cours (réglage « bandeau »). */
#pragma once

static int tutoForce = 0; static float tutoAttente = 0;
static int tutoEtapeVue[256];
static int tutoActifs(void) { histoireCharger(); return TUTOR.actif && NTUTO && !aDrap("tuto:non") && (!AUTOTEST || tutoForce); }
static const Tuto *tutoDe(int i) { return QU[i].tuto > 0 && QU[i].tuto <= NTUTO ? &TUTO[QU[i].tuto - 1] : NULL; }
static void tutoMaj(float dt) {
    if (!tutoActifs() || P.n < 1) return;
    if (tutoAttente > 0) { tutoAttente -= dt; return; }
    static float t = 0; if ((t += dt) < 1) return; t = 0;
    if (M.nlignes || MN.page || ETAT != E_MONDE) return;
    int encours = 0;
    for (int i = 0; i < NQU && i < 256; i++) {
        const Tuto *tu = tutoDe(i); if (!tu) continue;
        int e = queteEtat(i);
        if (e == 2) {                       /* fini : on le rend tout de suite */
            M.ligne = 0; if (tu->fin[0]) direTexte(tu->qui[0] ? tu->qui : TUTOR.qui, tu->fin);
            queteFinir(i); sauvegarder(); tutoAttente = (float)TUTOR.pause; return;
        }
        if (e == 1) {
            encours++;
            int k = queteEtape(&QU[i]);
            if (tutoEtapeVue[i] && k + 1 > tutoEtapeVue[i] && k < QU[i].net) {   /* une étape réussie : on dit la suivante */
                char et[160], b[220]; queteTexteEtape(&QU[i], k, et, sizeof et); snprintf(b, sizeof b, "Bravo ! Ensuite : %s", et); infoBreve(b); M.infoT = 4; }
            tutoEtapeVue[i] = k + 1;
        }
    }
    if (encours >= TUTOR.max) return;
    for (int passe = 0; passe < 2; passe++) for (int i = 0; i < NQU && i < 256; i++) {    /* ceux qui attendent un moment précis (« si ») d'abord */
        const Tuto *tu = tutoDe(i); if (!tu || queteEtat(i) != 0 || !queteDispo(i) || (!tu->si[0]) != passe) continue;
        if (tu->si[0]) { cJSON *c = cJSON_Parse(tu->si); int ok = condRepl(c); cJSON_Delete(c); if (!ok) continue; }
        const char *qui = tu->qui[0] ? tu->qui : TUTOR.qui; char k[64], b[300];
        snprintf(k, sizeof k, "quete:%s", QU[i].id);
        if (queteEtape(&QU[i]) >= QU[i].net) {      /* déjà su (une partie bien avancée) : il se finit tout seul, sans long discours */
            poserDrap(k); M.nlignes = 0; queteFinir(i); M.nlignes = 0;
            snprintf(b, sizeof b, "Tutoriel « %s » : tu sais déjà le faire !", QU[i].nom); infoBreve(b); sauvegarder(); return; }
        M.nlignes = 0; M.ligne = 0;
        if (tu->debut[0]) direTexte(qui, tu->debut);
        if (tu->cadeau[0]) { char id[40]; int n = lireDon(tu->cadeau, id, sizeof id);
            if (objetDe(id) && n > 0) { sacAjouter(id, n); snprintf(b, sizeof b, "Tu reçois %d x %s !", n, objetNom(id)); direTexte(qui, b); } }
        poserDrap(k);
        snprintf(b, sizeof b, "Nouveau tutoriel : %s ! Il est noté dans ton carnet (menu).", QU[i].nom); dire(b);
        tutoEtapeVue[i] = 1;
        { char et[160]; queteTexteEtape(&QU[i], 0, et, sizeof et); snprintf(b, sizeof b, "Première étape : %s.", et); direTexte(qui, b);
          if (tu->aide[0][0]) direTexte(qui, tu->aide[0]); }
        sauvegarder(); tutoAttente = (float)TUTOR.pause;
        return;
    }
}
/* le bandeau : l'étape du premier tutoriel en cours, en haut à gauche */
static void tutoDessiner2D(void) {
    if (!tutoActifs() || !TUTOR.bandeau || MN.page || M.nlignes || minijeuActif() || albumActif() || missionsActif() || raidActif() || cartesActif() || jeux3dEnJeu() || jeux3dActif()) return;
    for (int i = 0; i < NQU; i++) if (tutoDe(i) && queteEtat(i) == 1) {
        int k = queteEtape(&QU[i]); if (k >= QU[i].net) return;
        char et[160], b[220]; queteTexteEtape(&QU[i], k, et, sizeof et); snprintf(b, sizeof b, "%s : %s", QU[i].nom, et);
        float t = 18 * ECH, w = fminf(largeurTexte(b, t) + 30 * ECH, ECR_L * .45f), x = 16 * ECH, y = ECR_H * .2f;
        rectR(x, y, w, 34 * ECH, 14 * ECH, C4(0x2a2438, .72f));
        rectR(x, y, 6 * ECH, 34 * ECH, 3 * ECH, C4(0xffd84a, 1));
        texte(b, x + 16 * ECH, y + 8 * ECH, t, C4(0xffffff, 1));
        return;
    }
}
