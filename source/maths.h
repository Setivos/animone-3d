/* maths.h — vecteurs, matrices 4x4 (rangées par colonnes, comme OpenGL) et quaternions */
#pragma once

#define PI 3.14159265f
typedef struct { float x, y, z; } V3;
typedef struct { float m[16]; } M4;

static V3 v3(float x, float y, float z) { V3 v = {x, y, z}; return v; }
static V3 vadd(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static V3 vsub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static V3 vmul(V3 a, float k) { return v3(a.x * k, a.y * k, a.z * k); }
static float vdot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 vcross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static float vlen(V3 a) { return sqrtf(vdot(a, a)); }
static V3 vnorm(V3 a) { float l = vlen(a); return l > 1e-6f ? vmul(a, 1 / l) : v3(0, 1, 0); }
static V3 vlerp(V3 a, V3 b, float t) { return v3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t); }
static float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float hasard(void) { return (float)rand() / (float)RAND_MAX; }
/* l'angle le plus court de a vers b */
static float angleVers(float a, float b, float t) {
    float d = fmodf(b - a + 3 * PI, 2 * PI) - PI; return a + d * t;
}

static M4 m4id(void) { M4 r; memset(&r, 0, sizeof r); r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1; return r; }
static M4 m4mul(M4 a, M4 b) {
    M4 r;
    for (int c = 0; c < 4; c++) for (int l = 0; l < 4; l++) {
        float s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + l] * b.m[c * 4 + k];
        r.m[c * 4 + l] = s;
    }
    return r;
}
static M4 m4trans(V3 t) { M4 r = m4id(); r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
static M4 m4echelle(V3 s) { M4 r = m4id(); r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z; return r; }
static M4 m4rotX(float a) { M4 r = m4id(); float c = cosf(a), s = sinf(a); r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r; }
static M4 m4rotY(float a) { M4 r = m4id(); float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r; }
static M4 m4rotZ(float a) { M4 r = m4id(); float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r; }
/* rotation d'un quaternion (x, y, z, w), comme dans glTF */
static M4 m4quat(float x, float y, float z, float w) {
    M4 r = m4id();
    r.m[0] = 1 - 2 * (y * y + z * z); r.m[1] = 2 * (x * y + z * w);     r.m[2] = 2 * (x * z - y * w);
    r.m[4] = 2 * (x * y - z * w);     r.m[5] = 1 - 2 * (x * x + z * z); r.m[6] = 2 * (y * z + x * w);
    r.m[8] = 2 * (x * z + y * w);     r.m[9] = 2 * (y * z - x * w);     r.m[10] = 1 - 2 * (x * x + y * y);
    return r;
}
static M4 m4persp(float fov, float asp, float n, float f) {
    M4 r; memset(&r, 0, sizeof r); float t = 1 / tanf(fov / 2);
    r.m[0] = t / asp; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f); return r;
}
static M4 m4ortho(float l, float rr, float b, float t, float n, float f) {
    M4 r = m4id(); r.m[0] = 2 / (rr - l); r.m[5] = 2 / (t - b); r.m[10] = -2 / (f - n);
    r.m[12] = -(rr + l) / (rr - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n); return r;
}
static M4 m4regard(V3 oeil, V3 cible, V3 haut) {
    V3 f = vnorm(vsub(cible, oeil)), s = vnorm(vcross(f, haut)), u = vcross(s, f);
    M4 r = m4id();
    r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
    r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -vdot(s, oeil); r.m[13] = -vdot(u, oeil); r.m[14] = vdot(f, oeil);
    return r;
}
static V3 m4point(M4 a, V3 p) {
    return v3(a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z + a.m[12], a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z + a.m[13],
              a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z + a.m[14]);
}
static V3 m4dir(M4 a, V3 p) {
    return v3(a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z, a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z, a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z);
}
/* un point du monde vers l'écran (pixels) ; renvoie 0 s'il est derrière la caméra */
static int m4ecran(M4 vp, V3 p, float *sx, float *sy) {
    float x = vp.m[0] * p.x + vp.m[4] * p.y + vp.m[8] * p.z + vp.m[12], y = vp.m[1] * p.x + vp.m[5] * p.y + vp.m[9] * p.z + vp.m[13];
    float w = vp.m[3] * p.x + vp.m[7] * p.y + vp.m[11] * p.z + vp.m[15];
    if (w <= 0.01f) return 0;
    *sx = (x / w * 0.5f + 0.5f) * ECR_L; *sy = (1 - (y / w * 0.5f + 0.5f)) * ECR_H; return 1;
}
static V3 couleurHex(const char *h) {
    unsigned v = 0x888888; if (h && *h == '#') v = (unsigned)strtoul(h + 1, NULL, 16);
    return v3(((v >> 16) & 255) / 255.f, ((v >> 8) & 255) / 255.f, (v & 255) / 255.f);
}
