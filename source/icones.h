/* icones.h — les icônes des objets et des menus (demande de steve, 2026-12-23 : « voir les icônes des objets dans les sacs, menus »).
   Les images : contenu/icones/<id de l'objet>.png, ui-<nom>.png (les menus), type-<type>.png (pour un objet sans image à lui),
   écrites par tools/icones_objets.js ou par la page Icônes de l'admin et de l'atelier (serveur/icones3d.js, contenu/icones3d.json).
   Un meuble sans image est photographié depuis son modèle 3D (meubleIconeRendre, maison.h) : changer le modèle change l'icône.
   - iconeObjet(id, cx, cy, t, alpha) : l'icône d'un objet, centrée, en points de l'écran ; uiIco(nom, …) : celle d'un menu ;
   - objetDuTexte(« 4 x Planche ») retrouve l'objet d'après son nom : une ligne de liste montre son icône sans rien demander ;
   - objetRecu : ce qu'on reçoit s'affiche un moment à gauche de l'écran, avec son icône (appelé par sacAjouter).
   Inclus après jeu.h. */
#pragma once

#define NICONES 128                          /* gardées en mémoire (160 x 160, environ 130 Ko chacune) */
#define ICONES_PAR_IMAGE 6                   /* lues au plus par image : ouvrir le sac ne fige pas la console */
static struct { char nom[44]; GLuint tex; unsigned vu; } ICN[NICONES];
static int iconesGen = -1, iconesLues; static unsigned iconesImage;
static GLuint meubleIconeRendre(const char *id);          /* maison.h : l'image d'un meuble, prise sur son modèle 3D */

/* les petites images se lisent aussi en plus petit : des niveaux réduits quand la console sait les faire pour 160 x 160 */
static void iconeLisse(GLuint t) {
    static int sait = -1;
    if (sait < 0) { const char *v = (const char *)glGetString(GL_VERSION), *e = (const char *)glGetString(GL_EXTENSIONS);
        sait = (v && (strstr(v, "ES 3") || !strstr(v, "ES"))) || (e && strstr(e, "GL_OES_texture_npot")); }
    if (!sait || !t) return;
    glBindTexture(GL_TEXTURE_2D, t); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
}
static int iconeFichier(const char *nom) {                /* y a-t-il cette image ? */
    char p[80]; size_t n = 0; snprintf(p, sizeof p, "icones/%s.png", nom); char *f = lireContenu(p, &n); if (!f) return 0; free(f); return 1;
}
static void iconesVider(void) { for (int i = 0; i < NICONES; i++) { if (ICN[i].tex) glDeleteTextures(1, &ICN[i].tex); memset(&ICN[i], 0, sizeof ICN[i]); } }
/* la texture d'une image de contenu/icones/ (ou d'un meuble) ; 0 : elle n'existe pas ; *attend = 1 : pas encore lue */
static GLuint iconeTex(const char *nom, int *attend) {
    if (iconesGen != contenuGen) { iconesGen = contenuGen; iconesVider(); }        /* le NAS a donné d'autres images */
    if (iconesImage != IMAGE_NO) { iconesImage = IMAGE_NO; iconesLues = 0; }
    int vieux = 0;
    for (int i = 0; i < NICONES; i++) {
        if (ICN[i].nom[0] && !strcmp(ICN[i].nom, nom)) { ICN[i].vu = IMAGE_NO; return ICN[i].tex; }
        if (ICN[i].vu < ICN[vieux].vu) vieux = i;
    }
    if (iconesLues >= ICONES_PAR_IMAGE) { if (attend) *attend = 1; return 0; }
    iconesLues++;
    if (ICN[vieux].tex) glDeleteTextures(1, &ICN[vieux].tex);
    snprintf(ICN[vieux].nom, sizeof ICN[vieux].nom, "%s", nom); ICN[vieux].vu = IMAGE_NO; ICN[vieux].tex = 0;
    fin2D();                                              /* (lire une image change la texture en cours) */
    if (!strncmp(nom, "3d:", 3)) ICN[vieux].tex = meubleIconeRendre(nom + 3);
    else if (iconeFichier(nom)) { char p[80]; snprintf(p, sizeof p, "icones/%s.png", nom); ICN[vieux].tex = imageCharger(p).tex; }
    iconeLisse(ICN[vieux].tex);
    return ICN[vieux].tex;
}
/* l'icône d'un menu (« sac », « piece », « soins »…) ; 0 : pas d'image */
static int uiIco(const char *nom, float cx, float cy, float t, float alpha) {
    char n[44]; snprintf(n, sizeof n, "ui-%s", nom); GLuint x = iconeTex(n, NULL); if (!x) return 0;
    image2D(x, cx - t / 2, cy - t / 2, t, t, alpha); return 1;
}
/* l'icône d'un objet : son image, sinon son modèle 3D (meuble), sinon celle de son type, sinon un paquet « ? » */
static GLuint iconeObjetTex(const char *id) {
    if (!id || !id[0]) return 0;
    int at = 0; char n[44];
    if (!strcmp(id, "booster-duel")) return iconeTex("ui-cartes", NULL);
    snprintf(n, sizeof n, "%s", id); GLuint x = iconeTex(n, &at); if (x || at) return x;
    const char *t = jstr(objetDe(id), "type", !strncmp(id, "meuble-", 7) ? "meuble" : "");
    if (!strcmp(t, "meuble") || !strcmp(t, "faune")) { snprintf(n, sizeof n, "3d:%s", id); x = iconeTex(n, &at); if (x || at) return x; }
    if (t[0]) { snprintf(n, sizeof n, "type-%s", t); x = iconeTex(n, &at); if (x || at) return x; }
    return iconeTex("ui-inconnu", NULL);
}
static void iconeObjet(const char *id, float cx, float cy, float t, float alpha) { GLuint x = iconeObjetTex(id); if (x) image2D(x, cx - t / 2, cy - t / 2, t, t, alpha); }

/* ---------------------------------------------------------------- l'objet d'après son nom : « 4 x Planche », « Bulle x3 » */
#define OBJ_NOMS 2048
static const char *OBN[OBJ_NOMS][2]; static cJSON *obnDe; static int obnNb;
static unsigned obnCle(const char *s) { unsigned h = 5381; while (*s) h = h * 33 ^ (unsigned char)*s++; return h; }
static void obnLire(void) {
    cJSON *l = cJSON_GetObjectItem(OBJETS, "objets"); int nb = cJSON_GetArraySize(l);
    if (obnDe == OBJETS && obnNb == nb) return;
    obnDe = OBJETS; obnNb = nb; memset(OBN, 0, sizeof OBN); int n = 0; cJSON *o;
    cJSON_ArrayForEach(o, l) { const char *nom = jstr(o, "nom", ""); if (!nom[0] || n >= OBJ_NOMS * 3 / 4) continue;
        unsigned h = obnCle(nom) % OBJ_NOMS; while (OBN[h][0] && strcmp(OBN[h][0], nom)) h = (h + 1) % OBJ_NOMS;
        if (!OBN[h][0]) { OBN[h][0] = nom; OBN[h][1] = jstr(o, "id", ""); n++; } }
}
static const char *objetDuNom(const char *nom) {
    if (!strcmp(nom, "Bulle") || !strcmp(nom, "Bulles")) return "bulle";
    obnLire(); unsigned h = obnCle(nom) % OBJ_NOMS;
    while (OBN[h][0]) { if (!strcmp(OBN[h][0], nom)) return OBN[h][1]; h = (h + 1) % OBJ_NOMS; }
    return NULL;
}
static const char *objetDuTexte(const char *s) {
    char b[80]; const char *id = objetDuNom(s); if (id) return id;
    const char *p = s; while (*p >= '0' && *p <= '9') p++;
    if (p > s) { while (*p == ' ') p++; if (*p == 'x' && p[1] == ' ') p += 2; while (*p == ' ') p++; } else p = s;
    snprintf(b, sizeof b, "%s", p); size_t n = strlen(b);
    while (n && b[n - 1] >= '0' && b[n - 1] <= '9') n--;
    if (n < strlen(b)) { while (n && b[n - 1] == ' ') n--; if (n > 1 && b[n - 1] == 'x' && b[n - 2] == ' ') { n -= 2; while (n && b[n - 1] == ' ') n--; b[n] = 0; } }
    return b[0] ? objetDuNom(b) : NULL;
}

/* ---------------------------------------------------------------- ce qu'on vient de recevoir */
#define NRECUS 5
static struct { char id[32]; int n; float t; } RECU[NRECUS]; static int nrecus; static float RECUS_BAS;      /* sous la quête suivie, quand elle est à l'écran (quetes3d.h) */
static int RECUS_OFF;                        /* 1 : on ne dit rien (une partie qu'on lit, le sac d'un essai) */
static void objetRecu(const char *id, int n) {
    if (RECUS_OFF || n <= 0) return;
    for (int i = 0; i < nrecus; i++) if (!strcmp(RECU[i].id, id)) { RECU[i].n += n; RECU[i].t = fminf(RECU[i].t, .3f); return; }
    if (nrecus == NRECUS) { memmove(RECU, RECU + 1, sizeof RECU[0] * (NRECUS - 1)); nrecus--; }
    snprintf(RECU[nrecus].id, sizeof RECU[0].id, "%s", id); RECU[nrecus].n = n; RECU[nrecus++].t = 0;
}
static void objetRecuNom(const char *id, char *b, size_t cap) { snprintf(b, cap, "%s", jstr(objetDe(id), "nom", !strcmp(id, "bulle") ? "Bulle" : id)); }
/* visible : on voit le monde (sans menu ni écran par-dessus) ; dans un menu, la page dit déjà ce qu'on a eu */
static void recusDessiner(int visible) {
    static float avant; float dt = clampf(TEMPS - avant, 0, .1f); avant = TEMPS;
    if (!visible) { nrecus = 0; return; }
    for (int i = 0; i < nrecus; i++) {
        float t = RECU[i].t += dt, e = clampf(t / .25f, 0, 1), a = clampf((3.6f - t) / .5f, 0, 1); char b[96], nom[64];
        e = 1 - (1 - e) * (1 - e);
        objetRecuNom(RECU[i].id, nom, sizeof nom); snprintf(b, sizeof b, RECU[i].n > 1 ? "%s  x%d" : "%s", nom, RECU[i].n);
        float w = largeurTexte(b, 21 * ECH) + 88 * ECH, x = -w + (w + 18 * ECH) * e, y = fmaxf(170 * ECH, RECUS_BAS) + i * 60 * ECH, h = 50 * ECH;
        rectR(x, y + 3 * ECH, w, h, 25 * ECH, C4(0x3c2314, .2f * a)); rectR(x, y, w, h, 25 * ECH, C4(0x8a5a3c, a));
        rectR(x + 2.5f * ECH, y + 2.5f * ECH, w - 5 * ECH, h - 5 * ECH, 22 * ECH, C4(0xfff8ea, a));
        iconeObjet(RECU[i].id, x + 34 * ECH, y + h / 2, (52 + 12 * sinf(fminf(t * 6, PI))) * ECH, a);
        texte(b, x + 66 * ECH, y + 11 * ECH, 21 * ECH, C4(0x5b3a29, a));
    }
    int k = 0; for (int i = 0; i < nrecus; i++) if (RECU[i].t < 3.6f) RECU[k++] = RECU[i]; nrecus = k; RECUS_BAS = 0;
}

/* dans les pages (menus2d.h) : l'image de la prochaine ligne de liste (« ui:… » ou l'id d'un objet, ou un Animone), l'objet choisi en grand
   dans le panneau de droite, ce qu'il faut pour le faire, une ligne « icône + texte » ; y et le résultat : en points de l'écran */
static void ligneIco(const char *id); static void ligneEsp(int esp);
static float pageObjet(const char *id, const char *nom, const char *sous, const char *desc);
static float pageBesoins(const char *titre, float y, int n, const char *const *ids, const int *q);
static float pageLigneIco(const char *id, const char *t, float y, unsigned coul);
