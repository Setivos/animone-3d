/* Animone 3D — le jeu en 3D complète (Switch, Android, PC).
   Une seule unité de compilation : tous les morceaux (les .h de source/) sont inclus ici, dans l'ordre. */
#include <stdarg.h>
#include <time.h>
#include "plat.h"
#include "maths.h"
#include "rendu.h"
#include "texte.h"
#include "manette.h"       /* les manettes : le vrai nom des boutons de la Switch, joueur 1 et joueur 2 */
#include "entrees.h"
#include "modele.h"
#include "image.h"
#include "textures.h"      /* les textures des modèles : un atlas pour toutes */
#include "nas.h"
#include "regles.h"       /* copie automatique des règles d'Animone 2D (tools/copier_regles.py) */
#include "contenu.h"
#include "audio.h"         /* les musiques et bruitages d'Animone 2D (synthétiseur, fichiers de l'atelier) */
#include "bruits.h"        /* les ambiances et les bruits propres à la 3D (sons3d.json) : ferme, arcade, cartes */
#include "vivant_donnees.h" /* les réglages du monde vivant : caractères, rubans, embranchements, éveil, apprivoisement… */
#include "variantes.h"     /* les variantes rares : couleurs et accessoires */
#include "transports_donnees.h" /* les réglages des transports : montures, selles */
#include "jeu.h"
#include "icones.h"        /* les icônes des objets et des menus, ce qu'on vient de recevoir */
#include "carte.h"
#include "poses.h"         /* les poses (gestes) et les expressions du visage des personnages */
#include "apparence.h"     /* l'apparence du héros : coiffure, vêtements, chaussures, chapeau, accessoire, couleurs */
#include "visage.h"        /* les visages qui changent d'expression, le portrait de celui qui parle */
#include "audio3d.h"       /* la musique de chaque carte */
#include "physique.h"
#include "camera.h"
#include "allures.h"       /* comment chaque squelette se déplace : l'oiseau vole, le slime rebondit, le serpent ondule */
#include "monde.h"
#include "effets.h"
#include "combat.h"
#include "evolution.h"     /* les évolutions et leur petite scène */
#include "histoire.h"      /* dresseurs, répliques, quêtes, badges (lot 2) */
#include "peche.h"         /* la pêche (comme Animone 2D) */
#include "en_ligne.h"      /* jouer en ligne : la partie sur le NAS, les autres joueurs */
#include "menus.h"         /* équipe, sac, Animodex, options, boutiques */
#include "carte_monde.h"   /* la carte du monde (comme Animone 2D) */
#include "vie.h"           /* la vie au village : réserve, câlins, ranch, pension, ateliers, compétences, collections */
#include "recolte.h"       /* la récolte sur les cartes : arbres, rochers, fleurs qui repoussent */
#include "commandes.h"     /* les commandes des habitants : le tableau, l'établi des villages, la sauvegarde du craft */
#include "faune.h"         /* poissons et insectes à collectionner : mois, heures, météo, filet, pêche */
#include "compagnon.h"     /* l'Animone qui suit, en liberté : il cueille, il flaire la cachette du jour */
#include "ferme_donnees.h" /* la ferme : ses réglages (ferme3d.json), la terre labourée, les aidants */
#include "village.h"       /* le Village des Joueurs : terrains, jardin, enclos, boîtes aux lettres, visites */
#include "maison.h"        /* décorer sa maison : meubles, sol, murs ; les vitrines */
#include "domaine.h"       /* le domaine du joueur : chaque élément se déplace, le sol se repeint */
#include "minijeux.h"      /* les mini-jeux des salles de jeux et leurs concours */
#include "arcade.h"        /* la salle d'arcade : cinq jeux de plus, le menu des bornes, les médailles */
#include "album.h"         /* l'album photo */
#include "couleurs.h"      /* l'élevage de couleurs */
#include "succes.h"        /* les missions du tableau, les médailles, les compteurs */
#include "fetes.h"         /* les fêtes de saison et le calendrier des événements */
#include "raid.h"          /* le raid du week-end */
#include "tour.h"          /* la Tour des défis */
#include "progression.h"   /* le carnet de saison, les titres, la Nouvelle partie+ */
#include "tutos.h"         /* les tutoriels */
#include "vivant.h"        /* le monde vivant : carnet de vie, rubans, répliques, trouvailles, expéditions */
#include "ecran2d.h"       /* les écrans d'Animone 2D par-dessus le monde (dessin, dialogues, listes, saisie) */
#include "options3d.h"     /* options : touches de la manette, adresse du NAS */
#include "voyage.h"        /* la scène de voyage en bateau ou en train entre les régions */
#include "menus2d.h"       /* les menus en jeu dessinés comme Animone 2D : barre, tiroir « Plus », pages */
#include "carte2d.h"       /* l'écran de la carte du monde d'Animone 2D */
#include "garde_robe.h"    /* Mon apparence : la garde-robe du héros (apparence.h) */
#include "tenues.h"        /* les tenues de saison dans les boutiques */
#include "apercu3d.h"      /* l'Animopédia en 3D : l'Animone tourne, toutes ses animations */
#include "ferme.h"         /* la ferme du Trèfle : aidants, verger, ruches, élevage, concours */
#include "fluidite.h"      /* Options : le test de fluidité (les modèles trop lourds pour la console) */
#include "duel.h"          /* le Duel d'Animones, le jeu de cartes */
#include "route.h"         /* la Route des Cartes, le tournoi scellé, les cartes de mes Animones, mes decks */
#include "duel_ligue.h"    /* la ligue des cartes et le draft entre amis */
#include "duel3d.h"        /* les cartes en 3D, leurs variantes rares */
#include "duel_plus.h"     /* boosters gardés, decks, album, défis */
#include "cartes.h"        /* le Duel dans le monde 3D : joueurs de cartes, menu, boutiques */
#include "maison_plus.h"   /* ma maison : travaux, ensembles de meubles, note de déco, livre d'or, arroser chez un voisin */
#include "boutiques.h"     /* Boutique des Exploits (Jetons d'Exploit), marchand ambulant */
#include "musee.h"         /* le musée du village : dons, bassins et jardins, le carnet nature */
#include "jeux3d.h"        /* la Place des Jeux : course, pêche, cuisine rapide, cache-cache, danse ; les tickets et leur échoppe */
#include "transports.h"    /* à dos d'Animone (selles, galop), la barque des lacs, le petit train entre les villages */
#include "quetes3d.h"      /* les quêtes de la 3D : étapes variées, quête suivie, acteurs, fin de chapitre, pays sans couleurs */
#include "evenements3d.h"  /* les événements en ligne : chasse aux œufs, citrouilles, paquets… ; l'échoppe, les paniers entre amis */
#include "sante.h"         /* la boîte noire (plantages) et les bilans de santé envoyés au NAS */
#include "maj.h"           /* le jeu se met à jour tout seul (le .nro, l'APK) depuis le NAS */
#include "sauvages.h"      /* les Animones sauvages qu'on voit sur les cartes : habitat, fuite, combat au contact */
#include "vie_nature.h"    /* oiseaux, papillons, poissons, traces, éclaboussures, reflet dans l'eau (nature.h) */
#include "multi.h"         /* jouer ensemble : rejoindre un ami, arrivées, à deux sur la même console, renfort */
#include "tactile.h"       /* les pages du menu au doigt : leurs boutons, balayer pour tourner les pages */
#include "gestes.h"        /* les gestes du héros et des habitants : parler, saluer, donner, défier… */
#include "voix.h"          /* celui qui parle : son portrait expressif au-dessus du dialogue ; les visages en combat */
#include "emotes.h"        /* la roue des gestes du héros */
#include "reactions.h"     /* les habitants réagissent quand on passe, et à nos gestes */
#include "vie_village.h"   /* la vie du village : chacun sa maison, ses horaires, ses activités, la pluie, le marché, les fêtes de quartier */
#include "mode_photo.h"    /* le mode photo : poses, visages, filtres, cadres */
#include "sons3d.h"        /* les bruitages et musiques d'Animone 2D branchés sur le monde 3D */
#include "ecrans.h"
#include "autotest.h"
#include "cJSON.c"

/* les mesures à l'écran (bouton « - » sur Switch, F3 sur PC) : pour vérifier les 30 images par seconde sur la console */
static void mesuresDessiner(void) {
    char b[160];
    snprintf(b, sizeof b, "%.0f i/s   %d appels   %d triangles   %d/%d blocs   ombres %d / %d", IPS, STATS_IMAGE.appels, STATS_IMAGE.triangles + STATS_IMAGE.detail, STATS_IMAGE.blocsVus, STATS_IMAGE.blocs, STATS_IMAGE.ombreA, STATS_IMAGE.ombreT);
    float w = largeurTexte(b, 20 * ECH) + 24 * ECH;
    rectR(10 * ECH, 10 * ECH, w, 34 * ECH, 10 * ECH, C4(0x000000, 0.55f));
    texte(b, 22 * ECH, 16 * ECH, 20 * ECH, C4(IPS >= 29 ? 0x9cf08a : 0xff9a76, 1));
}

/* l'écran pendant que le contenu arrive du NAS */
static void nasEcran(int i, int n) {
    /* les événements comptent : SDL n'annonce la manette qu'une fois, au lancement (jetés, plus aucun bouton ne marchait ensuite) ;
       les touches appuyées ici sont oubliées par entreesDebut à la première image du jeu */
    SDL_Event e; while (SDL_PollEvent(&e)) entreesEvenement(&e);
    SDL_GL_GetDrawableSize(WIN, &ECR_L, &ECR_H); glViewport(0, 0, ECR_L, ECR_H);
    glClearColor(0.5f, 0.7f, 0.9f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    debut2D();
    float w = 560 * ECH, h = 120 * ECH, x = (ECR_L - w) / 2, y = (ECR_H - h) / 2;
    panneau(x, y, w, h);
    char b[96]; snprintf(b, sizeof b, "Mise à jour du contenu : %d / %d", i + 1, n);
    texteC(b, ECR_L / 2.f, y + 24 * ECH, 26 * ECH, C4(0x2b2236, 1));
    rectR(x + 40 * ECH, y + 76 * ECH, w - 80 * ECH, 16 * ECH, 8 * ECH, C4(0xd9cbb4, 1));
    rectR(x + 40 * ECH, y + 76 * ECH, (w - 80 * ECH) * (i + 1) / (n > 0 ? n : 1), 16 * ECH, 8 * ECH, C4(0x6aa84f, 1));
    fin2D(); SDL_GL_SwapWindow(WIN);
}
/* la manette annoncée pendant l'écran de mise à jour du contenu doit marcher ensuite à l'écran titre (une fausse manette de SDL) */
static void autotestNasManette(void) {
#if !defined(__SWITCH__) && !defined(__ANDROID__) && SDL_VERSION_ATLEAST(2, 0, 14)
    SDL_Event e; while (SDL_PollEvent(&e)) {}
    manettesFermer();
    int d = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
    if (d < 0) { SDL_Log("[test] pas de fausse manette ici (%s) : essai passé", SDL_GetError()); return; }
    SDL_Joystick *j = SDL_JoystickOpen(d);
    nasEcran(0, 2); nasEcran(1, 2);
    verifier(MANETTE != NULL, "la manette annoncée pendant la mise à jour du contenu est prise");
    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 1);
    entreesDebut(); while (SDL_PollEvent(&e)) entreesEvenement(&e);
    verifier(IN.a, "après la mise à jour du contenu, le bouton A valide");
    entreesDebut(); manettesFermer(); SDL_JoystickClose(j); SDL_JoystickDetachVirtual(d);
#endif
}
/* au retour dans le jeu (nas.h, nasRetourLancer) : ce que le NAS a publié entre-temps. La carte où l'on est est relue si
   elle a changé (sinon, à la prochaine carte), quand on se promène : pas au milieu d'un texte, d'un menu ou d'un combat. */
static int nasRetourAttente = 0;          /* 1 : la synchro est finie, la carte où l'on est est à relire dès que possible */
static void nasRetourMaj(void) {
    if (FOND_REVENU) {
        if (FOND_REVENU >= NAS_RETOUR_MS && nasRetourLancer()) SDL_Log("Retour dans le jeu (%u s derrière) : on redemande au NAS", FOND_REVENU / 1000);
        FOND_REVENU = 0;
    }
    if (nasRetourFini()) {
        SDL_Log("Retour : %d fichier(s) du NAS changé(s)", NAS.nchanges + NAS.tropDeChanges);
        if (NAS.nchanges || NAS.tropDeChanges) {
            contenuGen++;                                  /* les sons et les images du duel se relisent */
            if (nasAChange("cartes/") || nasAChange("saisons3d.json")) nasRetourAttente = 1;
        }
    }
    if (nasRetourAttente && ETAT == E_MONDE && enPromenade() && !uiOuverte() && M.fondu <= 0 && C.id[0]) {
        nasRetourAttente = 0;
        maisonRecharger();                                 /* relit la carte sans bouger le joueur */
        infoBreve("Carte mise à jour depuis le NAS"); SAISON_RELIRE = 0;
    }
    if (SAISON_RELIRE && ETAT == E_MONDE && enPromenade() && !uiOuverte() && M.fondu <= 0 && C.id[0]) { SAISON_RELIRE = 0; maisonRecharger(); }     /* Options → Décor de saison */
}
/* tools/test_pc.sh nas : le contenu vient d'un serveur local (ANIMONE3D_NAS), puis le jeu le retrouve sans serveur */
static int autotestNas(const char *test) {
    int horsLigne = !strcmp(test, "nas-hors-ligne");
    cJSON *d = cJSON_GetObjectItem(JEU, "depart"); cJSON *tx = cJSON_GetObjectItem(d, "texte");
    const char *t0 = cJSON_GetStringValue(cJSON_GetArrayItem(tx, 0));
    int change = t0 && strstr(t0, "(depuis le NAS)") != NULL;
    if (!horsLigne) {
        autotestNasManette();
        verifier(NAS.etat == NAS_A_JOUR && NAS.telecharges == NAS.fichiers && NAS.fichiers > 20, "tout le contenu est téléchargé depuis le NAS");
        verifier(change, "le jeu lit le contenu du NAS (jeu.json changé sur le serveur)");
        verifier(NESP >= 5 && espece(0)->modele.mesh.n > 0, "les Animones et leurs modèles 3D viennent du NAS");
        nasSynchro(NULL);
        verifier(NAS.etat == NAS_A_JOUR && NAS.telecharges == 0, "au lancement suivant, rien à retélécharger");
        /* steve publie une carte pendant que le jeu est derrière une autre appli (Android) : au retour, le jeu la reprend */
        const char *pub = getenv("ANIMONE3D_ESSAI_PUBLIE");
        const char *id = cJSON_GetStringValue(cJSON_GetObjectItem(d, "carte"));
        if (pub && *pub && id) {
            char p[600]; snprintf(p, sizeof p, "%s/cartes/%s.json", pub, id);
            char *t = lireFichier(p, NULL); cJSON *cj = t ? cJSON_Parse(t) : NULL; free(t);
            verifier(cj != NULL, "la carte de départ est dans le contenu publié du NAS");
            if (cj) {
                char nom[120]; snprintf(nom, sizeof nom, "%s (publiée)", jstr(cj, "nom", id));
                cJSON_DeleteItemFromObject(cj, "nom"); cJSON_AddStringToObject(cj, "nom", nom);
                char *s = cJSON_Print(cj); FILE *f = fopen(p, "wb"); if (f) { fputs(s, f); fclose(f); } free(s); cJSON_Delete(cj);
                FOND_REVENU = 200; nasRetourMaj();
                verifier(NASR.fil == NULL, "un coup d'œil à une autre appli (moins de 3 s) : on ne redemande rien au NAS");
                FOND_REVENU = 60000; nasRetourMaj();
                verifier(NASR.fil != NULL, "revenu dans le jeu après une minute : on redemande au NAS, dans un fil à part");
                for (int k = 0; k < 400 && NASR.fil; k++) { SDL_Delay(25); nasRetourMaj(); }
                char cle[80]; snprintf(cle, sizeof cle, "cartes/%s.json", id);
                verifier(NASR.fil == NULL && NAS.etat == NAS_A_JOUR && NAS.telecharges == 1 && nasAChange(cle) && nasRetourAttente,
                         "au retour, la carte publiée est téléchargée et sera relue");
                nasRetourAttente = 0;
                verifier(carteCharger(id) && strstr(C.nom, "(publiée)") != NULL, "la carte relue est celle qui vient d'être publiée");
            }
        }
    } else {
        verifier(NAS.etat == NAS_HORS_LIGNE, "sans serveur, le jeu le dit et continue");
        verifier(change && NESP >= 5, "sans serveur, il joue avec la copie gardée");
    }
    SDL_Log("[test] fini : %d erreur(s)", AT.erreurs);
    return AT.erreurs;
}

int main(int argc, char **argv) {
    (void)argc; majNoterChemin(argc > 0 ? argv[0] : NULL);
    platInit();
    const char *test = getenv("ANIMONE3D_TEST");
    AUTOTEST = test && *test;
    if (AUTOTEST) {
        const char *d = getenv("ANIMONE3D_CAPTURES"); snprintf(AT.dossier, sizeof AT.dossier, "%s", d ? d : "/tmp/animone3d");
        platMkdirP(AT.dossier); char p[320]; snprintf(p, sizeof p, "%s/", AT.dossier); platMkdirP(p);
        remove("animone3d_data/sauvegarde.json");
        static const char *EF[] = {"sauvegarde.json", "sauvegarde-2.json", "sauvegarde-3.json"}; char s[600]; for (int k = 0; k < 3; k++) { snprintf(s, sizeof s, "%s%s", DATA_DIR, EF[k]); remove(s); }
        srand(42); AT_ENLIGNE = !strcmp(test, "enligne") ? 1 : !strcmp(test, "enligne-zoe") ? 2 : !strcmp(test, "tactile") ? 3 : 0;
    } else srand((unsigned)SDL_GetTicks() ^ (unsigned)time(NULL));
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#ifdef __ANDROID__
    NAT_QUAL = NQ_AUTO; OPT_OMBRES = 1;                     /* (les téléphones sont très différents : les ombres du décor, les personnages en option) */
    TACTILE = 1; UI_GRAND = 1;          /* un téléphone : boutons tactiles et interface plus grande dès le départ */
#endif
#if !defined(__SWITCH__) && !defined(__ANDROID__)
    { const char *e = getenv("ANIMONE3D_MEUBLES_EXPORT");     /* les meubles de decors.h → contenu/meubles3d.json */
      if (e && *e) { int n = meublesExporter(e); SDL_Log("%d meuble(s) écrit(s) dans %s", n, e); return n ? 0 : 1; }
      e = getenv("ANIMONE3D_DECORS_EXPORT");                    /* les décors de decors.h et carte.h → contenu/decors3d.json */
      if (e && *e) { int n = decorsExporter(e); SDL_Log("%d décor(s) écrit(s) dans %s", n, e); return n ? 0 : 1; } }
#endif
    { const char *t = getenv("ANIMONE3D_TACTILE"); if (t && *t == '1') { TACTILE = 1; UI_GRAND = 1; } }   /* tests : comme au doigt */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO) < 0) { SDL_Log("SDL : %s", SDL_GetError()); return 1; }
    if (!platFenetre(0)) return 1;
    manettesLancer();
    renduInit(); imageInit(); texteInit();
    santeInit();
    audioInit();
    { Uint32 t0 = SDL_GetTicks(); nasSynchro(AUTOTEST ? NULL : nasEcran); nasVerifierVersion(); santeApresSynchro(SDL_GetTicks() - t0); }
    majVerifier();                    /* une nouvelle version du jeu sur le NAS ? (proposée à l'écran titre) */
    tempsDemander();                  /* l'heure du jeu (admin → Temps et météo), la même pour toutes les consoles */
    carteInit(); effetsInit(); attaquesInit(); histoireInit(); contenuCharger(); optionsCharger();
    if (AUTOTEST && !strncmp(test, "nas", 3)) { int e = autotestNas(test); SDL_Quit(); return e ? 2 : 0; }
    if (NESP == 0) SDL_Log("Aucun Animone : le dossier du contenu est-il là ? (%s)", CONTENU);
#if !defined(__SWITCH__) && !defined(__ANDROID__)
    const char *icones = getenv("ANIMONE3D_ICONES");   /* tools/icones.sh : les images 2D rendues depuis les modèles */
    if (icones && *icones) { int n = iconesEcrire(icones); SDL_Log("%d icône(s) écrite(s) dans %s", n, icones); SDL_Quit(); return n ? 0 : 1; }
    const char *persos = getenv("ANIMONE3D_PERSOS");   /* les modèles de personnages dans plusieurs poses */
    if (persos && *persos) { int n = persosEcrire(persos); SDL_Log("%d image(s) écrite(s) dans %s", n, persos); SDL_Quit(); return n ? 0 : 1; }
    const char *menus = getenv("ANIMONE3D_MENUS");   /* toutes les pages des menus, pour regarder (ecrans.h) */
    if (menus && *menus) { int n = menusEcrire(menus); SDL_Log("%d image(s) écrite(s) dans %s", n, menus); SDL_Quit(); return n ? 0 : 1; }
    const char *modeles = getenv("ANIMONE3D_MODELES");   /* les bâtiments, décors, meubles et cartes, pour regarder (ecrans.h) */
    if (modeles && *modeles) { int n = modelesEcrire(modeles); SDL_Log("%d image(s) écrite(s) dans %s", n, modeles); SDL_Quit(); return n ? 0 : 1; }
#endif
    titreEntrer();
    Uint64 avant = SDL_GetPerformanceCounter(), avant0 = avant;
    int images = 0;
    while (!IN.quitter) {
        entreesDebut();
        A_DEUX = DUO.on || MN.page == PG_DUO || (MG.deux && MG.etat == MJE_JEU);      /* (manette.h) */
        SDL_Event e; while (SDL_PollEvent(&e)) entreesEvenement(&e);
        entreesTenues();
        Uint64 maint = SDL_GetPerformanceCounter();
        float dt = (float)(maint - avant) / SDL_GetPerformanceFrequency(); avant = maint;
        if (dt > 0.05f || AUTOTEST) dt = AUTOTEST ? 1 / 30.f : 0.05f;
        TEMPS += dt; images++;
        entreesStick(dt, stickMenu());
        { float vraiDt = (float)(maint - avant0) / SDL_GetPerformanceFrequency(); santeImage(AUTOTEST ? 0 : vraiDt); }
        { float vrai = (float)(maint - avant0) / SDL_GetPerformanceFrequency(); avant0 = maint; if (vrai > 0) IPS = IPS ? IPS * 0.9f + 0.1f / vrai : 1 / vrai; }
        STATS_IMAGE = STATS; memset(&STATS, 0, sizeof STATS); IMAGE_NO++;
        if (AUTOTEST && autotestMaj(dt)) break;
        nasRetourMaj();                 /* revenu dans le jeu : le contenu publié sur le NAS entre-temps */
        if (IN.mesures) MESURES = !MESURES;
        SDL_GL_GetDrawableSize(WIN, &ECR_L, &ECR_H);
        glViewport(0, 0, ECR_L, ECR_H);
        debut2D();
        sonsInterface();               /* une touche dans un menu : son petit bruit (sons3d.h) */
        if (ETAT == E_TITRE || ETAT == E_CHOIX) titreMaj(dt);
        else if (ETAT == E_ENLIGNE) enligneEcranMaj(dt);
        else if (ETAT == E_MONDE) mondeMaj(dt);
        else if (ETAT == E_COMBAT) combatMaj(dt);
        else if (ETAT == E_EVOLUTION) evolutionMaj(dt);
        sonsApres(dt); vibreMaj(dt); multiMaj(dt);   /* musiques, porte, pas, herbes (sons3d.h) ; la vibration qui s'arrête */
        glClearColor(0.5f, 0.7f, 0.9f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (ETAT == E_TITRE || ETAT == E_CHOIX || ETAT == E_ENLIGNE) titreDessiner3D();
        else if (ETAT == E_MONDE) mondeDessiner3D();
        else if (ETAT == E_EVOLUTION) evolutionDessiner3D();
        else combatDessiner3D();
        if (AUTOTEST && AT.planche == 1) autotestPlanche();
        if (AUTOTEST && AT.planche == 2) autotestEffets();
        if (AUTOTEST && AT.planche == 3) autotestGeneres();
        if (AUTOTEST && AT.planche == 9) autotestVariantes();
        if (AUTOTEST && AT.planche >= 4 && AT.planche <= 8) autotestCoiffures(AT.planche);
        debut2D();
        if (ETAT == E_TITRE || ETAT == E_CHOIX) titreDessiner2D();
        else if (ETAT == E_ENLIGNE) enligneEcranDessiner2D();
        else if (ETAT == E_MONDE) mondeDessiner2D();
        else if (ETAT == E_EVOLUTION) evolutionDessiner2D();
        else combatDessiner2D();
        if (M.flash > 0 && (ETAT == E_COMBAT || ETAT == E_EVOLUTION)) { rect(0, 0, ECR_L, ECR_H, C4(0xffffff, M.flash)); M.flash -= dt * 1.5f; }
        if (M.fondu > 0 && ETAT == E_MONDE) { rect(0, 0, ECR_L, ECR_H, C4(0xffffff, M.fondu)); M.fondu -= dt * 2.5f; }
        if (AUTOTEST && AT.planche == 2) autotestEffets2D();
        if (MESURES) mesuresDessiner();
        fin2D();
        if (AUTOTEST && AT.attente[0]) { glFinish(); captureFaire(); }
        SDL_GL_SwapWindow(WIN);
    }
    int erreurs = AT.erreurs;
    if (!AUTOTEST && ETAT == E_MONDE) { P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder(); }
    enligneQuitter();                 /* en ligne : la dernière sauvegarde part au NAS */
    titreFermer(); manettesArreter();
    SDL_GL_DeleteContext(GLCTX); SDL_DestroyWindow(WIN); SDL_Quit();
#ifdef __SWITCH__
    curl_global_cleanup(); socketExit(); romfsExit();
#elif !defined(__ANDROID__)
    curl_global_cleanup();
#endif
    return AUTOTEST && erreurs ? 2 : 0;
}
