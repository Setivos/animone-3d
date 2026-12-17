/* voyage.h — la petite scène de voyage (bateau ou train) entre les régions, recopiée d'Animone 2D : une action « aller » d'une
   réplique avec « voyage »: "bateau" ou "train" (et « texte ») montre la mer (ou les rails) qui défile avant d'arriver. */
#pragma once
static struct { int on, type; float t; char texte[120], carte[40]; float x, z; } VOY;

static void voyageLancer(const char *type, const char *texte, const char *carte, float x, float z) {
    VOY.on = 1; VOY.type = !strcmp(type, "train"); VOY.t = 0; VOY.x = x; VOY.z = z; snprintf(VOY.carte, sizeof VOY.carte, "%s", carte);
    snprintf(VOY.texte, sizeof VOY.texte, "%s", texte && texte[0] ? texte : VOY.type ? "Le train file à travers la campagne..." : "Le bateau vogue vers l'horizon...");
    sfx_ok();
}
/* chaque image ; renvoie 1 pendant le voyage (le monde attend) */
static int voyageMaj(float dt) {
    if (!VOY.on) return 0;
    VOY.t += dt;
    if (VOY.t >= 3.2f || ((IN.a || IN.b || IN.tap) && VOY.t > .8f)) {
        VOY.on = 0; sfx_door(); mondeEntrer(VOY.carte, VOY.x, VOY.z); P.x = M.x; P.z = M.z; sauvegarder(); }
    return 1;
}
static void voyageDessiner2D(void) {
    if (!VOY.on) return;
    float t = VOY.t; e2Toile();
    if (!VOY.type) {
        fillRect(0, 0, W, DH * .55f, HEX(0x9fd8ff)); fillRect(0, DH * .55f, W, DH * .45f, HEX(0x3a8ad8));
        fillCircle(W * .8f, DH * .18f, 60, HEX(0xffe27a));
        for (int k = 0; k < 9; k++) { float x = fmodf(k * 230 - t * 160 + 4000, W + 200) - 100; fillRRect(x, DH * .55f + 30 + (k % 3) * 70, 120, 10, 5, RGBA(255, 255, 255, .5f)); }
        for (int k = 0; k < 4; k++) { float x = fmodf(k * 420 - t * 40 + 3000, W + 300) - 150; fillCircle(x, DH * .15f + k % 2 * 50, 40, HEX(0xffffff)); fillCircle(x + 40, DH * .15f + k % 2 * 50, 30, HEX(0xffffff)); }
        float by = DH * .55f - 20 + sinf(t * 3) * 8, bx = W * .42f;
        fillRRect(bx - 160, by, 320, 60, 26, HEX(0x8a5a3a)); fillRect(bx - 4, by - 170, 8, 172, HEX(0x5a3a2a));
        for (int k = 0; k < 33; k++) fillRect(bx + 4, by - 160 + k * 4, 3.5f * (k + 1), 4.5f, HEX(0xffffff));      /* la voile */
    } else {
        fillRect(0, 0, W, DH, HEX(0xbfe8a8)); fillRect(0, DH * .62f, W, 70, HEX(0x8a7a6a));
        for (int k = 0; k < 30; k++) { float x = fmodf(k * 80 - t * 500 + 8000, W + 80) - 40; fillRect(x, DH * .62f + 6, 18, 58, HEX(0x5a4a3a)); }
        for (int k = 0; k < 6; k++) { float x = fmodf(k * 300 - t * 260 + 6000, W + 200) - 100; fillCircle(x, DH * .5f, 50, HEX(0x5fae52)); }
        float bx = W * .3f, by = DH * .62f - 110 + sinf(t * 20) * 2;
        for (int k = 0; k < 3; k++) fillRRect(bx + k * 230, by, 210, 110, 14, k ? HEX(0x4a7ad8) : HEX(0xe84a4a));
        fillCircle(bx + 30, by - 30 - fmodf(t * 60, 60), 20 + fmodf(t * 30, 20), RGBA(255, 255, 255, .7f));
    }
    panel(W / 2 - 420, DH - 150, 840, 90, 22);
    text(VOY.texte, W / 2, DH - 105, 28, INK, 1, 0, INK);
}
