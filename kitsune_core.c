/*
 * Kitsune Fly - núcleo do app
 * Autor: Mr.Kitsune9 (raposas, músicas e código originais)
 */
#include "kitsune_core.h"
#include "body_sprites.h"
#include "kitsune_text.inc"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define PI 3.14159265f
#define RGB(r, g, b) (0xFF000000u | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

#define FW 36
#define FH 24
#define FOX_X 82
#define HORIZON 88

/* ------------------------------------------------------------------ */
/* Estilos                                                            */
/* ------------------------------------------------------------------ */
typedef struct { uint32_t k, o, d, w, n, p, t; } FoxPal; /* contorno, corpo, sombra, claro, nariz, rosa/detalhe, ponta da cauda */

enum { BG_STARS, BG_PETALS, BG_EMBERS, BG_GRID, BG_SPIRITS };
enum { SKY_CRESCENT, SKY_SUNSET, SKY_MOON_PINK, SKY_SYNTH_SUN, SKY_MOON_BLUE, SKY_MOON_GOLD };
enum { TR_RIBBON, TR_FLAME, TR_TWIN, TR_BEADS, TR_PETALS, TR_AURORA, TR_STRIPES, TR_SHIDE };
enum { W_PULSE, W_TRI, W_SAW };

typedef struct {
    const char *name;
    FoxPal fp;
    int tails;
    float ta0, ta1, tail_rx, tail_ry;   /* ângulos (graus) do leque de caudas */
    uint32_t sky_top, sky_bot;
    int bg, sky, trail_kind;
    uint32_t trail[6];
    /* música */
    int mel, bpm, transpose, wave;
    float duty, drums;
    /* corpo (veja body_sprites.h): qual desenho e as 5 cores dele */
    int body;
    uint32_t bp[5];
} Style;

static const Style STYLES[] = {
    { "CLASSICA",
      { RGB(58, 26, 20), RGB(244, 134, 38), RGB(196, 88, 24), RGB(255, 244, 228), RGB(28, 18, 22), RGB(255, 160, 170), RGB(255, 244, 228) },
      1, 35, 35, 9.5f, 4.6f,
      RGB(8, 8, 34), RGB(40, 22, 84),
      BG_STARS, SKY_CRESCENT, TR_RIBBON,
      { RGB(120, 255, 170), RGB(70, 230, 230), RGB(90, 160, 255), RGB(150, 110, 255), RGB(220, 100, 240), RGB(255, 130, 190) },
      0, 144, 0, W_PULSE, 0.375f, 1.0f,
      BODY_ONIGIRI,
      { RGB(255, 252, 244), RGB(214, 222, 236), RGB(30, 48, 44), RGB(236, 70, 96), RGB(255, 255, 255) } },

    { "FOGO",
      { RGB(70, 16, 12), RGB(255, 112, 28), RGB(205, 52, 20), RGB(255, 224, 140), RGB(30, 14, 14), RGB(255, 200, 90), RGB(255, 236, 150) },
      1, 35, 35, 9.5f, 4.6f,
      RGB(28, 6, 16), RGB(120, 36, 28),
      BG_EMBERS, SKY_SUNSET, TR_FLAME,
      { RGB(255, 240, 120), RGB(255, 196, 50), RGB(255, 140, 30), RGB(255, 90, 30), RGB(220, 50, 40), RGB(160, 30, 60) },
      1, 164, 0, W_PULSE, 0.25f, 1.0f,
      BODY_TAIYAKI,
      { RGB(214, 138, 56), RGB(246, 186, 92), RGB(160, 86, 34), RGB(120, 36, 40), RGB(40, 20, 20) } },

    { "SAKURA",
      { RGB(96, 40, 60), RGB(255, 168, 150), RGB(226, 116, 120), RGB(255, 242, 246), RGB(60, 28, 40), RGB(255, 120, 160), RGB(255, 242, 246) },
      1, 35, 35, 9.5f, 4.6f,
      RGB(52, 26, 72), RGB(150, 84, 128),
      BG_PETALS, SKY_MOON_PINK, TR_PETALS,
      { RGB(255, 240, 245), RGB(255, 215, 230), RGB(255, 190, 215), RGB(255, 160, 200), RGB(235, 130, 180), RGB(200, 100, 160) },
      2, 104, 0, W_TRI, 0.5f, 0.5f,
      BODY_DANGO,
      { RGB(255, 160, 196), RGB(255, 248, 240), RGB(150, 210, 124), RGB(196, 150, 96), RGB(255, 255, 255) } },

    { "YOKAI",
      { RGB(36, 48, 100), RGB(232, 238, 255), RGB(160, 176, 224), RGB(255, 255, 255), RGB(30, 30, 60), RGB(140, 200, 255), RGB(120, 190, 255) },
      3, 18, 58, 9.3f, 3.4f,
      RGB(4, 8, 28), RGB(18, 44, 86),
      BG_SPIRITS, SKY_MOON_BLUE, TR_FLAME,
      { RGB(236, 248, 255), RGB(160, 205, 255), RGB(110, 150, 255), RGB(130, 110, 255), RGB(150, 90, 230), RGB(110, 50, 170) },
      2, 92, -5, W_TRI, 0.5f, 0.35f,
      BODY_CHOCHIN,
      { RGB(222, 56, 70), RGB(150, 26, 56), RGB(28, 20, 36), RGB(255, 196, 96), RGB(255, 250, 220) } },

    { "CINCO CAUDAS",
      { RGB(96, 44, 12), RGB(255, 192, 64), RGB(222, 134, 32), RGB(255, 250, 222), RGB(40, 24, 14), RGB(255, 170, 120), RGB(255, 250, 222) },
      5, 6, 56, 9.f, 2.8f,
      RGB(16, 8, 34), RGB(66, 30, 56),
      BG_STARS, SKY_MOON_GOLD, TR_AURORA,
      { RGB(120, 255, 190), RGB(90, 230, 240), RGB(130, 170, 255), RGB(190, 130, 255), RGB(255, 150, 220), RGB(255, 220, 150) },
      0, 128, 3, W_PULSE, 0.25f, 1.0f,
      BODY_CRISTAL,
      { RGB(150, 120, 255), RGB(226, 214, 255), RGB(84, 64, 200), RGB(255, 255, 255), RGB(255, 255, 255) } },

    { "NEON",
      { RGB(40, 10, 70), RGB(255, 96, 204), RGB(170, 44, 170), RGB(130, 244, 255), RGB(30, 8, 50), RGB(120, 240, 255), RGB(130, 244, 255) },
      1, 35, 35, 9.5f, 4.6f,
      RGB(10, 4, 40), RGB(84, 14, 100),
      BG_GRID, SKY_SYNTH_SUN, TR_STRIPES,
      { RGB(80, 255, 255), RGB(70, 200, 255), RGB(120, 150, 255), RGB(180, 100, 255), RGB(255, 70, 220), RGB(255, 60, 160) },
      3, 118, 0, W_SAW, 0.5f, 1.2f,
      BODY_NUCLEO,
      { RGB(36, 24, 80), RGB(255, 70, 220), RGB(80, 255, 255), RGB(255, 255, 255), RGB(255, 255, 255) } },

    { "SANTUARIO",
      { RGB(80, 16, 32), RGB(252, 244, 240), RGB(214, 190, 204), RGB(255, 255, 255), RGB(60, 20, 30), RGB(230, 60, 76), RGB(230, 60, 76) },
      2, 24, 46, 9.2f, 3.6f,
      RGB(20, 8, 40), RGB(150, 50, 60),
      BG_STARS, SKY_SUNSET, TR_SHIDE,
      { RGB(226, 48, 64), RGB(255, 250, 246), RGB(150, 30, 50), RGB(255, 214, 96), RGB(255, 255, 255), RGB(226, 48, 64) },
      2, 100, 2, W_PULSE, 0.125f, 0.6f,
      BODY_OMAMORI,
      { RGB(226, 48, 64), RGB(255, 214, 96), RGB(110, 22, 40), RGB(255, 255, 255), RGB(255, 170, 170) } },
};
#define NSTYLES ((int)(sizeof STYLES / sizeof STYLES[0]))

/* ------------------------------------------------------------------ */
/* Raposa em pixel art, gerada por formas (sem arquivos de imagem).    */
/* Cada parte (caudas, patas, cabeça, orelhas) é uma camada própria;   */
/* compose_fox() monta o quadro animado: caudas ondulando, galope das  */
/* patas, orelhas que mexem, piscar de olhos, expressões e pelos.      */
/* ------------------------------------------------------------------ */
enum { C_NONE = 0, C_K, C_O, C_D, C_W, C_N, C_P, C_T, C_B1, C_B2, C_B3, C_B4, C_B5 };

#define CW (FW + 8)    /* tela de montagem: sobra de espaço para as partes se mexerem */
#define CH (FH + 10)
#define CX0 4          /* onde o sprite começa dentro dessa tela */
#define CY0 6

typedef uint8_t Layer[FH][FW];
static Layer L_tail[5], L_body, L_leg[4], L_head, L_ear[2];
static uint8_t (*T)[FW];            /* camada que ell()/tri() estão pintando agora */
static uint8_t fox[FH][FW];         /* pose parada (ícone e testes) */
static uint32_t foxpal[24];
static int cur_tails = 1;
static int cur_skin = 0;      /* skin escolhida (0 = a do estilo) */

static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static uint32_t hash2(int a, int b);
static uint32_t lerp_c(uint32_t a, uint32_t b, float k);

/* elipse girada; u,v em [-1,1] permitem pintar só uma parte dela */
static void ell(float cx, float cy, float rx, float ry, float ang,
                float umin, float umax, float vmin, float vmax, uint8_t c)
{
    float a = ang * PI / 180.f, ca = cosf(a), sa = sinf(a);
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float u = (dx * ca + dy * sa) / rx;
            float v = (-dx * sa + dy * ca) / ry;
            if (u * u + v * v <= 1.f && u >= umin && u <= umax && v >= vmin && v <= vmax)
                T[y][x] = c;
        }
}

static void tri(float x0, float y0, float x1, float y1, float x2, float y2, uint8_t c)
{
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float d1 = (px - x1) * (y0 - y1) - (x0 - x1) * (py - y1);
            float d2 = (px - x2) * (y1 - y2) - (x1 - x2) * (py - y2);
            float d3 = (px - x0) * (y2 - y0) - (x2 - x0) * (py - y0);
            int neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
            int pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
            if (!(neg && pos)) T[y][x] = c;
        }
}

typedef struct { float t, speed, vy; int mood, blink; int crown; float flat; int visor; } FoxPose;   /* mood: 0 normal, 1 feliz, 2 dor, 3 medo; flat: orelhas deitadas (0..1) */

static void cv_put(uint8_t cv[CH][CW], int x, int y, uint8_t c)
{
    if (c && x >= 0 && y >= 0 && x < CW && y < CH) cv[y][x] = c;
}

static void blit_layer(uint8_t cv[CH][CW], uint8_t (*L)[FW], int dx, int dy)
{
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) cv_put(cv, CX0 + x + dx, CY0 + y + dy, L[y][x]);
}

static void blit_leg(uint8_t cv[CH][CW], int i, float g, float sp, int by)
{
    static const float LP[4] = { 0.f, PI, 1.6f, PI + 1.6f };   /* trás perto, frente perto, trás longe, frente longe */
    float a = g + LP[i];
    int dx = (int)lroundf(sinf(a) * (1.2f + 1.0f * sp));
    int dy = -(int)lroundf(fmaxf(0.f, cosf(a)) * (1.0f + 1.2f * sp));
    blit_layer(cv, L_leg[i], dx, dy + by);
}

static void compose_fox(uint8_t cv[CH][CW], const FoxPose *p)
{
    const float t = p->t, sp = p->speed;
    memset(cv, 0, (size_t)CH * CW);

    /* caudas: cada uma ondula com a sua fase; mais rápido e mais largo quando a raposa voa rápido */
    const float amp = 1.5f + 1.6f * sp;
    for (int i = 0; i < cur_tails; i++)
        for (int y = 0; y < FH; y++)
            for (int x = 0; x < FW; x++) {
                uint8_t c = L_tail[i][y][x];
                if (!c) continue;
                float k = clampf((16.f - x) / 18.f, 0.f, 1.3f);
                float ph = t * (5.5f + 2.5f * sp) + (16.f - x) * 0.42f + i * 1.25f;
                cv_put(cv, CX0 + x, CY0 + y + (int)lroundf(amp * k * sinf(ph)), c);
            }

    /* galope: as patas se alternam; corpo e cabeça balançam em ritmos diferentes */
    const float g = t * (7.f + 5.f * sp);
    const int by = (int)lroundf(sinf(g * 2.f) * 0.6f);
    const int pitch = (int)lroundf(clampf(p->vy * 0.012f, -1.f, 1.f));
    const int hdy = (int)lroundf(sinf(g * 2.f + 1.f) * 0.8f) + pitch;
    blit_leg(cv, 2, g, sp, by);
    blit_leg(cv, 3, g, sp, by);
    blit_layer(cv, L_body, 0, by);
    blit_leg(cv, 0, g, sp, by);
    blit_leg(cv, 1, g, sp, by);
    blit_layer(cv, L_head, 0, hdy);

    /* orelhas: balançam, deitam para trás com a velocidade e dão "tiques" de vez em quando */
    for (int e = 0; e < 2; e++) {
        float P = 2.7f + 0.8f * e, tt = t + e * 1.3f;
        int cyc = (int)(tt / P);
        float u = (tt - cyc * P) / P, flick = 0.f;
        if (u < 0.09f && (hash2(cyc, e + 11) % 3u) == 0) flick = -3.2f * sinf(PI * u / 0.09f);
        float tilt = 0.8f * sinf(t * 2.3f + e * 1.7f) - 1.8f * sp + flick - 4.2f * p->flat;
        for (int y = 0; y < FH; y++)
            for (int x = 0; x < FW; x++) {
                uint8_t c = L_ear[e][y][x];
                if (!c) continue;
                int sh = (y <= 9) ? (int)lroundf((9 - y) * tilt / 7.f) : 0;
                cv_put(cv, CX0 + x + sh, CY0 + y + hdy, c);
            }
    }

    /* rosto: olho (aberto, piscando, feliz ou de dor), nariz, boca e bochecha */
#define FPX(px, py, col) cv_put(cv, CX0 + (px), CY0 + (py) + hdy, (col))
    if (p->mood == 3) { FPX(29, 9, C_W); FPX(30, 9, C_W); FPX(29, 10, C_N); FPX(30, 10, C_N); FPX(29, 11, C_N); FPX(30, 11, C_N); }
    else if (p->mood == 2) { FPX(29, 10, C_N); FPX(30, 11, C_N); FPX(29, 12, C_N); }
    else if (p->mood == 1) { FPX(29, 11, C_N); FPX(30, 10, C_N); FPX(31, 11, C_N); }
    else if (p->blink) { FPX(29, 11, C_N); FPX(30, 11, C_N); }
    else { FPX(29, 10, C_N); FPX(30, 10, C_N); FPX(29, 11, C_N); FPX(30, 11, C_N); FPX(29, 10, C_W); }
    FPX(34, 13, C_N);
    if (p->mood == 1) { FPX(32, 15, C_N); FPX(33, 15, C_N); FPX(33, 16, C_P); FPX(29, 13, C_P); FPX(30, 13, C_P); }
    else if (p->mood == 3) { FPX(32, 15, C_N); FPX(33, 15, C_N); FPX(32, 16, C_N); FPX(33, 16, C_N); }
    else if (p->mood == 2) { FPX(32, 15, C_N); }
    else { FPX(32, 15, C_D); FPX(33, 15, C_D); }
#undef FPX

    /* pelos ao vento: de vez em quando um pixel de pelo "escapa" para trás e para cima nas bordas */
    uint8_t src[CH][CW];
    memcpy(src, cv, sizeof src);
    const int tick = (int)(t * 12.f);
    for (int y = 0; y < CH - 1; y++)
        for (int x = 0; x < CW - 1; x++) {
            if (src[y][x]) continue;
            uint8_t r = src[y][x + 1], d = src[y + 1][x];
            if ((r == C_O || r == C_W || r == C_T) && hash2(tick * 131 + x, y) % 11u == 0) cv[y][x] = r;
            else if ((d == C_O || d == C_T) && hash2(tick * 71 + x, y + 977) % 19u == 0) cv[y][x] = d;
        }

    /* contorno: todo pixel vazio encostado na raposa vira contorno */
    memcpy(src, cv, sizeof src);
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) {
            if (src[y][x]) continue;
            int near = (x > 0 && src[y][x - 1]) || (x < CW - 1 && src[y][x + 1]) ||
                       (y > 0 && src[y - 1][x]) || (y < CH - 1 && src[y + 1][x]);
            if (near) cv[y][x] = C_K;
        }

    /* bigodes: balançam fininhos na frente do focinho (por cima do contorno) */
    int wy = (int)lroundf(sinf(t * 9.f) * 0.8f);
    cv_put(cv, CX0 + 36, CY0 + 13 + hdy + wy, C_W);
    cv_put(cv, CX0 + 37, CY0 + 12 + hdy + wy, C_W);
    cv_put(cv, CX0 + 36, CY0 + 15 + hdy - wy, C_W);
    cv_put(cv, CX0 + 37, CY0 + 16 + hdy - wy, C_W);

    /* visor de LED da skin cyber */
    if (p->visor) {
        foxpal[17] = RGB(8, 12, 30); foxpal[18] = RGB(0, 255, 230); foxpal[19] = RGB(0, 120, 140);
        const int sc = (int)(t * 9.f) % 8;
        for (int y = 9; y <= 12; y++)
            for (int x = 26; x <= 34; x++) {
                int edge = (y == 9 || y == 12 || x == 26 || x == 34);
                uint8_t c = edge ? 17 : ((x - 27) == sc || (x - 27) == 7 - sc ? 18 : 19);
                if (!edge && y == 11 && x > 28 && x < 33) c = 17;      /* "boca" do visor, mais escura no meio */
                cv_put(cv, CX0 + x, CY0 + y + hdy, c);
            }
    }

    /* coroa dourada da skin "1 milhao" */
    if (p->crown) {
        static const char *CR[5] = { "X..X.X..X", "XX.XXX.XX", "XXXXXXXXX", "XRXXGXXRX", "kkkkkkkkk" };
        for (int r = 0; r < 5; r++)
            for (int k = 0; k < 9; k++) {
                char ch = CR[r][k];
                if (ch == '.') continue;
                uint32_t col = ch == 'X' ? RGB(255, 205, 40) : (ch == 'R' ? RGB(235, 60, 80) : (ch == 'G' ? RGB(90, 200, 255) : RGB(150, 100, 20)));
                int idx = C_B5 + 1 + (ch == 'X' ? 0 : (ch == 'R' ? 1 : (ch == 'G' ? 2 : 3)));
                foxpal[idx] = col;
                cv_put(cv, CX0 + 23 + k, CY0 + 2 + r + hdy, (uint8_t)idx);
            }
    }
}

/* cores do corpo que pulsam: chama do lampião, núcleo de energia, brilho do cristal */
static void body_anim(const Style *s, float t)
{
    for (int i = 0; i < 5; i++) foxpal[C_B1 + i] = s->bp[i];
    switch (s->body) {
    case BODY_CHOCHIN: {
        float k = 0.5f + 0.5f * sinf(t * 9.f) * sinf(t * 3.7f);
        foxpal[C_B4] = lerp_c(s->bp[3], s->bp[4], k);
        break; }
    case BODY_NUCLEO: {
        float k = 0.5f + 0.5f * sinf(t * 5.f);
        foxpal[C_B3] = lerp_c(s->bp[2], s->bp[3], k * 0.6f);
        foxpal[C_B2] = lerp_c(s->bp[1], s->bp[2], 0.5f - 0.5f * k);
        break; }
    case BODY_CRISTAL: {
        float k = 0.5f + 0.5f * sinf(t * 4.f);
        foxpal[C_B4] = lerp_c(s->bp[1], s->bp[3], k);
        break; }
    default: break;
    }
}

static void build_fox(const Style *s)
{
    FoxPal fp = s->fp;
    int ntails = s->tails;
    float ta0 = s->ta0, ta1 = s->ta1;
    switch (cur_skin) {
    case 1:      /* branca de duas caudas, detalhes vermelhos e azul claro */
        fp = (FoxPal){ RGB(62, 70, 118), RGB(250, 250, 255), RGB(196, 208, 236), RGB(255, 255, 255), RGB(40, 40, 74), RGB(236, 78, 100), RGB(140, 200, 255) };
        ntails = 2; ta0 = 18.f; ta1 = 54.f; break;
    case 2:      /* cyber / protogen */
        fp = (FoxPal){ RGB(8, 12, 30), RGB(44, 50, 84), RGB(26, 30, 60), RGB(120, 132, 180), RGB(0, 230, 210), RGB(255, 60, 200), RGB(0, 240, 255) };
        break;
    case 3:      /* monocromatica estilo Game Boy */
        fp = (FoxPal){ RGB(15, 56, 15), RGB(139, 172, 15), RGB(48, 98, 48), RGB(196, 222, 90), RGB(15, 56, 15), RGB(48, 98, 48), RGB(196, 222, 90) };
        break;
    default: break;
    }
    foxpal[0] = 0;
    foxpal[C_K] = fp.k; foxpal[C_O] = fp.o; foxpal[C_D] = fp.d; foxpal[C_W] = fp.w;
    foxpal[C_N] = fp.n; foxpal[C_P] = fp.p; foxpal[C_T] = fp.t;
    memset(L_tail, 0, sizeof L_tail); memset(L_body, 0, sizeof L_body); memset(L_leg, 0, sizeof L_leg);
    memset(L_head, 0, sizeof L_head); memset(L_ear, 0, sizeof L_ear);
    cur_tails = ntails;

    /* caudas em leque: cada uma é uma elipse presa ao fim das costas */
    const float px = 16.f, py = 16.3f;
    for (int i = 0; i < ntails; i++) {
        float a = (ntails == 1) ? ta0 : ta0 + (ta1 - ta0) * i / (float)(ntails - 1);
        float ar = a * PI / 180.f;
        float cx = px - s->tail_rx * cosf(ar), cy = py - s->tail_rx * sinf(ar);
        T = L_tail[i];
        ell(cx, cy, s->tail_rx, s->tail_ry, a, -1, 1, -1, 1, C_O);
        ell(cx, cy, s->tail_rx, s->tail_ry, a, -1, -0.45f, -1, 1, C_T);
        ell(cx, cy, s->tail_rx, s->tail_ry, a, -0.45f, 1, ntails > 3 ? 0.05f : 0.45f, 1, C_D);
    }

    /* corpo: o desenho vem de body_sprites.h (a raposa "voa" montada nele) */
    for (int i = 0; i < 5; i++) foxpal[C_B1 + i] = s->bp[i];
    for (int y = 0; y < BODY_H; y++)
        for (int x = 0; x < BODY_W; x++) {
            char ch = BODY_ART[s->body][y][x];
            uint8_t c = 0;
            switch (ch) {
            case '1': case '2': case '3': case '4': case '5': c = (uint8_t)(C_B1 + (ch - '1')); break;
            case 'k': c = C_K; break; case 'o': c = C_O; break; case 'd': c = C_D; break;
            case 'w': c = C_W; break; case 'n': c = C_N; break; case 'p': c = C_P; break;
            case 't': c = C_T; break;
            default: break;
            }
            int X = BODY_X0 + x, Y = BODY_Y0 + y;
            if (c && X >= 0 && Y >= 0 && X < FW && Y < FH) L_body[Y][X] = c;
        }

    /* patas esticadas: [0] trás perto, [1] frente perto, [2] trás longe, [3] frente longe (as longes são mais escuras) */
    T = L_leg[0];
    ell(10.5f, 20.5f, 4.f, 1.7f, -12, -1, 1, -1, 1, C_D);
    ell(10.5f, 20.5f, 4.f, 1.7f, -12, -1, -0.55f, -1, 1, C_W);
    T = L_leg[1];
    ell(23.5f, 20.5f, 3.8f, 1.7f, 12, -1, 1, -1, 1, C_D);
    ell(23.5f, 20.5f, 3.8f, 1.7f, 12, 0.55f, 1, -1, 1, C_W);
    T = L_leg[2];
    ell(8.4f, 19.6f, 4.f, 1.7f, -12, -1, 1, -1, 1, C_D);
    T = L_leg[3];
    ell(25.3f, 19.6f, 3.8f, 1.7f, 12, -1, 1, -1, 1, C_D);

    /* cabeça, bochecha clara e focinho */
    T = L_head;
    ell(27, 12, 6.5f, 5.f, 0, -1, 1, -1, 1, C_O);
    ell(27, 12, 6.5f, 5.f, 0, -0.3f, 1, 0.3f, 1, C_W);
    ell(31.5f, 13.5f, 3.6f, 2.3f, 0, -1, 1, -1, 1, C_W);

    /* orelhas */
    T = L_ear[0];
    tri(22, 9, 27, 8, 23.5f, 2, C_O);
    tri(23.6f, 8, 25.8f, 7.6f, 24.1f, 4.6f, C_P);
    T = L_ear[1];
    tri(28, 8, 32, 9.5f, 30.5f, 2, C_O);
    tri(29.2f, 7.6f, 30.8f, 8.2f, 30.3f, 4.6f, C_P);

    /* pose parada para o ícone e os testes */
    static uint8_t cv[CH][CW];
    FoxPose neutral = { 0.f, 0.f, 0.f, 0, 0, 0, 0.f, 0 };
    compose_fox(cv, &neutral);
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) fox[y][x] = cv[CY0 + y][CX0 + x];
}

void kf_fox_size(int *w, int *h) { *w = FW; *h = FH; }
uint32_t kf_fox_pixel(int x, int y) { return foxpal[fox[y][x]]; }

/* ------------------------------------------------------------------ */
/* Estado                                                             */
/* ------------------------------------------------------------------ */
#define NSTARS 96
#define NSPARK 48

typedef struct { float x, y, speed, vy, phase; int layer; } Star;
typedef struct { float x, y, life, maxlife; } Spark;

/* minigame: objetos que cruzam a tela e efeitos de "pop" ao coletar */
#define NOBJ 28
#define NPOP 10
enum { GS_OFF = 0, GS_TITLE, GS_PLAY, GS_OVER };
typedef struct { int on, kind; float x, y, vx, vy, r, ph, y0; } Obj;   /* kind: 0 asteroide, 1 estrela, 2 coração, 3 cometa */
typedef struct { float x, y, t; } Pop;

/* tipos dos objetos do minigame (Obj.kind) */
#define K_AST    0
#define K_STAR   1
#define K_HEART  2
#define K_COMET  3
#define K_SHIELD 4   /* escudo: aguenta uma batida */
#define K_MAGNET 5   /* ímã: puxa as estrelas */
#define K_X2     6   /* pontos em dobro */
#define K_SLOW   7   /* câmera lenta */
#define K_BLAST  8   /* fogo-fátuo: limpa a tela */
#define K_UFO    9   /* disco voador: voa em ondas */
#define K_GOLD  10   /* estrela dourada: vale 50 pontos e enche o combo */

#define NWISP 3
#define NFX 72
#define NSL 16
typedef struct { float x, y, vx, vy; } Wisp;                       /* vagalume amigo */
typedef struct { float x, y, vx, vy, life, maxlife; uint32_t c; } Fx;  /* faísca */
typedef struct { float x, y, len, spd; } SLine;                    /* linha de velocidade */

static struct {
    float t, banner, lang_banner, lang_last;
    int lang_streak;
    int style, pending, credits, paused;
    float spark_acc;
    uint32_t rng;
    Star stars[NSTARS];
    Spark sp[NSPARK];

    /* minigame */
    int gs, p_game, p_act, lives, orbs, level, best, newbest, hidx;
    float gx, gy, gvx, gvy, ix, iy, inv, shake, flash, spawn_t, sc_f, lvl_banner, hacc;
    float hist[256];
    Obj ob[NOBJ];
    Pop pop[NPOP];

    /* vida extra: velocidade, itens, expressões e enfeites do cenário */
    float gt, vis, wmul, tp, happy, hurt, item_cd, boom, shoot_t;
    int dif, bests[3];
    float sh_t, mg_t, x2_t, sl_t;
    int bonus;
    Wisp wi[NWISP];
    Fx fx[NFX];
    SLine sl[NSL];
    struct { int on; float x, y, vx, vy, life; } shoot;

    /* segredos da comemoração de 1 milhão de views */
    int flags, plays, hi, seen, hour;
    int mirror, xmb, storm, virus_on, hof;
    float rt, storm_t, storm_next, bolt, bolt_x, bolt_next, scare, thunder_t, virus_t, bark_t;
    float mash_t, pmash_t, code_t, toast_t;
    int skin, trail, song, cos, menu_row, dpad_frame;
    float noitem_t;
    int combo, combo_best;
    float combo_t, shower_next, shower_t, shower_acc;
    int mash_n, pmash_n, code_pos, toast_a, toast_b, toast_arg, toast_on;
    struct { float x, y, r; int pal, ring; } planet;
} G;

static const Style *ST = &STYLES[0];

static uint32_t rnd(void)
{
    uint32_t x = G.rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return G.rng = x;
}
static float rndf(void) { return (rnd() & 0xFFFFFF) / 16777216.f; }

static uint32_t hash2(int a, int b)
{
    uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

/* ------------------------------------------------------------------ */
/* Áudio (chiptune sintetizado por código)                            */
/* ------------------------------------------------------------------ */
static struct { double pl, pb, pk, p2, lp; uint32_t noise; int64_t n; int sfx; double st, sp; } A;

static void sfx(int k) { A.sfx = k; A.st = 0.0; A.sp = 0.0; }

/* 4 melodias originais de 32 colcheias (0 = pausa), com baixo e bumbo próprios */
static const uint8_t LEADS[6][32] = {
    { 69, 72, 76, 72, 74, 72, 69, 67,   69, 72, 76, 79, 76, 74, 72, 69,
      67, 71, 74, 71, 72, 69, 67, 64,   64, 67, 69, 72, 71, 69, 67, 0 },
    { 74, 0, 77, 74, 81, 0, 77, 74,     72, 0, 76, 72, 79, 0, 76, 72,
      70, 0, 74, 70, 77, 0, 74, 70,     69, 72, 76, 0, 74, 72, 69, 0 },
    { 78, 0, 81, 0, 83, 81, 78, 0,      76, 0, 78, 0, 81, 78, 76, 0,
      74, 0, 76, 0, 78, 76, 74, 0,      69, 0, 73, 76, 74, 0, 0, 0 },
    { 69, 72, 76, 72, 69, 72, 76, 72,   65, 69, 72, 69, 65, 69, 72, 69,
      67, 71, 74, 71, 67, 71, 74, 71,   64, 67, 71, 67, 64, 67, 71, 76 },
    /* 4: FESTA (alegre, em dó maior) */
    { 72, 0, 72, 76, 79, 0, 76, 0,      77, 0, 77, 81, 84, 0, 81, 0,
      79, 0, 79, 83, 86, 0, 83, 0,      84, 83, 81, 79, 76, 74, 72, 0 },
    /* 5: ESPACO (lenta e sonhadora) */
    { 69, 0, 0, 72, 76, 0, 0, 0,        74, 0, 0, 72, 69, 0, 0, 0,
      67, 0, 0, 71, 74, 0, 0, 0,        72, 0, 71, 69, 64, 0, 0, 0 },
};
static const uint8_t BASS_ROOT[6][4] = { { 45, 41, 43, 40 }, { 38, 36, 34, 33 }, { 38, 35, 43, 45 }, { 45, 41, 43, 40 }, { 48, 41, 43, 48 }, { 45, 41, 43, 45 } };
static const int8_t BASS_OFF[6][8] = {
    { 0, 0, 12, 0, 0, 0, 7, 12 }, { 0, 0, 12, 0, 0, 12, 0, 7 },
    { 0, 0, 0, 0, 7, 7, 0, 0 },   { 0, 12, 0, 12, 0, 12, 0, 12 },
    { 0, 0, 12, 0, 0, 0, 12, 7 }, { 0, 0, 0, 0, 7, 7, 0, 0 },
};
static const uint8_t KICK_MASK[6] = { 0x11, 0x59, 0x11, 0x55, 0x55, 0x11 };

/* 5: KON POP (do Mr.Kitsune9; 64 semicolcheias a 142 BPM, em loop; notas em MIDI, 0 = pausa) */
#define N5 64
static const uint8_t LEAD5[N5] = {
    76, 79, 81, 76,  79, 81, 83, 84,  83, 79, 76, 74,  76, 79, 81, 83,
    84, 83, 81, 79,  81, 76, 79, 81,  83, 81, 79, 76,  79, 76, 74, 72,
    81, 84, 81, 79,  81, 84, 86, 88,  86, 84, 81, 79,  76, 79, 81, 84,
    86, 84, 83, 81,  79, 81, 83, 84,  86, 83, 79, 83,  84,  0, 79,  0,
};
static const uint8_t BASS5[N5] = {
    48, 60, 48, 60,  55, 67, 55, 67,  57, 69, 57, 69,  52, 64, 52, 64,
    53, 65, 53, 65,  48, 60, 48, 60,  53, 65, 53, 65,  55, 67, 55, 67,
    53, 65, 53, 65,  48, 60, 48, 60,  57, 69, 57, 69,  52, 64, 52, 64,
    53, 65, 53, 65,  53, 65, 53, 65,  55, 67, 55, 67,  55, 67, 55, 67,
};

static double note_freq(int m) { return 440.0 * pow(2.0, (m - 69) / 12.0); }

void kf_audio(int16_t *out, int frames)
{
    if (G.paused) { memset(out, 0, (size_t)frames * 4); return; }

    const Style *st = ST;
    const int song = G.song;      /* 0 original, 1 remix acelerado, 2 lo-fi calmo */
    const int mel = song == 5 ? 0 : (song >= 3 ? song + 1 : st->mel);   /* músicas 3 e 4 trazem melodia própria */
    const double step_len = KF_AUDIO_RATE * 60.0 / st->bpm / 2.0 * (song == 1 ? 0.76 : (song == 2 ? 1.38 : (song == 3 ? 0.88 : (song == 4 ? 1.18 : 1.0)))); /* colcheias */
    const double pop_len = KF_AUDIO_RATE * 60.0 / 142.0 / 4.0;   /* musica 5: semicolcheias */
    const double lead_vol = st->wave == W_PULSE ? 0.12 : st->wave == W_TRI ? 0.20 : 0.09;

    for (int i = 0; i < frames; i++) {
        double s = (double)A.n / (song == 5 ? pop_len : step_len);
        int abs_step = (int)s;
        double frac = s - abs_step;
        int step = abs_step % (song == 5 ? N5 : 32);
        int bar = step / 8;
        double tsec = frac * (song == 5 ? pop_len : step_len) / KF_AUDIO_RATE;
        double mix = 0.0, lead_acc = 0.0;

        /* lead */
        int m = song == 5 ? LEAD5[step] : LEADS[mel][step];
        if (m) {
            A.pl += note_freq(m + (song == 5 ? 0 : st->transpose)) / KF_AUDIO_RATE;
            A.pl -= floor(A.pl);
            double env = song == 5 ? 1.0 - frac * 0.65 : 1.0 - frac * 0.8;
            if (frac > 0.9) env *= (1.0 - frac) * 10.0;
            double w;
            if (song == 5) w = A.pl < 0.25 ? 1.0 : -1.0;
            else if (st->wave == W_PULSE) w = A.pl < st->duty ? 1.0 : -1.0;
            else if (st->wave == W_TRI) w = 4.0 * fabs(A.pl - 0.5) - 1.0;
            else w = 2.0 * A.pl - 1.0;
            lead_acc += w * (song == 5 ? 0.12 : lead_vol) * env;
            if (song == 1) {          /* remix: eco uma oitava acima */
                A.p2 += note_freq(m + 12 + st->transpose) / KF_AUDIO_RATE; A.p2 -= floor(A.p2);
                lead_acc += (A.p2 < 0.25 ? 1.0 : -1.0) * 0.035 * env;
            }
        }
        if (song == 2) {              /* lo-fi: lead abafado + chiado de vinil */
            A.lp += (lead_acc - A.lp) * 0.07;
            mix += A.lp * 1.15;
            A.noise ^= A.noise << 13; A.noise ^= A.noise >> 17; A.noise ^= A.noise << 5;
            if ((A.noise & 0x3FFF) == 0) mix += ((A.noise >> 20) & 1 ? 0.05 : -0.05);
        } else mix += lead_acc;

        /* baixo: triangular */
        int bm = song == 5 ? BASS5[step] : BASS_ROOT[mel][bar] + BASS_OFF[mel][step & 7] + st->transpose;
        A.pb += note_freq(bm) / KF_AUDIO_RATE;
        A.pb -= floor(A.pb);
        double tri_w = 4.0 * fabs(A.pb - 0.5) - 1.0;
        double benv = (frac > 0.92) ? (1.0 - frac) * 12.5 : 1.0;
        mix += tri_w * 0.20 * benv;

        /* bumbo */
        if (song == 5 ? (step & 7) == 0 : ((KICK_MASK[mel] >> (step & 7)) & 1)) {
            if (tsec < 0.14) {
                double f = 45.0 + 90.0 * exp(-tsec * 35.0);
                A.pk += f / KF_AUDIO_RATE;
                mix += sin(2.0 * 3.14159265358979 * A.pk) * exp(-tsec * 22.0) * 0.34 * st->drums;
            }
        } else {
            A.pk = 0.0;
        }

        /* chimbal nas colcheias ímpares */
        if (((song == 5 ? (step & 3) == 2 : (step & 1)) || song == 1) && tsec < 0.04) {
            A.noise ^= A.noise << 13; A.noise ^= A.noise >> 17; A.noise ^= A.noise << 5;
            double nz = ((A.noise & 0xFFFF) / 32768.0) - 1.0;
            mix += nz * exp(-tsec * 120.0) * 0.07 * st->drums;
        }

        /* efeitos sonoros do minigame */
        if (A.sfx) {
            const double t = A.st;
            double v = 0.0, f = 0.0;
            switch (A.sfx) {
            case 1: /* estrela */
                f = t < 0.07 ? 988.0 : 1319.0;
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (A.sp < 0.5 ? 1.0 : -1.0) * 0.13 * (1.0 - t / 0.16);
                if (t > 0.16) A.sfx = 0;
                break;
            case 2: { /* batida */
                A.noise ^= A.noise << 13; A.noise ^= A.noise >> 17; A.noise ^= A.noise << 5;
                double nz = ((A.noise & 0xFFFF) / 32768.0) - 1.0;
                A.sp += (110.0 * exp(-t * 4.0)) / KF_AUDIO_RATE;
                v = nz * 0.22 * exp(-t * 9.0) + sin(2.0 * 3.14159265358979 * A.sp) * 0.25 * exp(-t * 7.0);
                if (t > 0.4) A.sfx = 0;
                break;
            }
            case 3: /* fim de jogo */
                f = 392.0 * (1.0 - 0.6 * t);
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (4.0 * fabs(A.sp - 0.5) - 1.0) * 0.18 * (1.0 - t);
                if (t > 1.0) A.sfx = 0;
                break;
            case 4: /* coração */
                f = t < 0.08 ? 659.0 : (t < 0.16 ? 880.0 : 1319.0);
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (A.sp < 0.5 ? 1.0 : -1.0) * 0.12 * (1.0 - t / 0.26);
                if (t > 0.26) A.sfx = 0;
                break;
            case 6: /* item: arpejo brilhante subindo */
                f = t < 0.06 ? 659.0 : (t < 0.12 ? 784.0 : (t < 0.18 ? 988.0 : (t < 0.24 ? 1319.0 : 1568.0)));
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (A.sp < 0.5 ? 1.0 : -1.0) * 0.12 * (1.0 - t / 0.38);
                if (t > 0.38) A.sfx = 0;
                break;
            case 7: { /* escudo estourando / fogo-fátuo */
                A.noise ^= A.noise << 13; A.noise ^= A.noise >> 17; A.noise ^= A.noise << 5;
                double nz = ((A.noise & 0xFFFF) / 32768.0) - 1.0;
                A.sp += (900.0 * exp(-t * 7.0) + 120.0) / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = sin(2.0 * 3.14159265358979 * A.sp) * 0.2 * exp(-t * 6.0) + nz * 0.1 * exp(-t * 14.0);
                if (t > 0.4) A.sfx = 0;
                break;
            }
            case 8: { /* trovao distante */
                A.noise ^= A.noise << 13; A.noise ^= A.noise >> 17; A.noise ^= A.noise << 5;
                double nz = ((A.noise & 0xFFFF) / 32768.0) - 1.0;
                A.sp += (55.0 + 25.0 * sin(t * 9.0)) / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                double env = (t < 0.05 ? t / 0.05 : exp(-(t - 0.05) * 2.2));
                v = (nz * 0.16 + sin(2.0 * 3.14159265358979 * A.sp) * 0.22) * env;
                if (t > 1.6) A.sfx = 0;
                break;
            }
            case 9: { /* latido: dois "kon" */
                double u = t < 0.16 ? t : (t >= 0.22 && t < 0.4 ? t - 0.22 : -1.0);
                if (u >= 0.0) {
                    f = (t < 0.2 ? 760.0 : 900.0) * (1.0 - 1.6 * u) + 40.0 * sin(u * 60.0);
                    A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                    v = (A.sp < 0.35 ? 1.0 : -1.0) * 0.14 * exp(-u * 9.0);
                } else v = 0.0;
                if (t > 0.42) A.sfx = 0;
                break;
            }
            default: /* fase nova */
                f = t < 0.08 ? 523.0 : (t < 0.16 ? 659.0 : (t < 0.24 ? 784.0 : 1047.0));
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (A.sp < 0.25 ? 1.0 : -1.0) * 0.12 * (1.0 - t / 0.34);
                if (t > 0.32) A.sfx = 0;
                break;
            }
            mix += v;
            A.st += 1.0 / KF_AUDIO_RATE;
        }

        if (mix > 0.95) mix = 0.95;
        if (mix < -0.95) mix = -0.95;
        int16_t v = (int16_t)(mix * 30000.0);
        out[i * 2] = v;
        out[i * 2 + 1] = v;
        A.n++;
    }
}

/* ------------------------------------------------------------------ */
/* Texto: fonte 3x5 (letras sem acento)                               */
/* ------------------------------------------------------------------ */
static const char GCH[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.- !,<>/?+%'";
static const char *GLY[] = {
    "25755", "65656", "34443", "65556", "74647", "74644", "34553", "55755", "72227",
    "11152", "55655", "44447", "57755", "65555", "25552", "65644", "25573", "65655",
    "34216", "72222", "55557", "55552", "55775", "55255", "55222", "71247",
    "75557", "26227", "61247", "61216", "55711", "74616", "34757", "71222", "75757", "75716",
    "02020", "00002", "00700", "00000", "22202", "00024",
    "12421", "42124", "11244", "61202", "02720", "51245", "22000",
};

static inline void put(uint32_t *fb, int x, int y, uint32_t c)
{
    if (x >= 0 && y >= 0 && x < KF_W && y < KF_H) fb[y * KF_W + x] = c;
}

static inline void blend(uint32_t *fb, int x, int y, uint32_t c, float a)
{
    if (x < 0 || y < 0 || x >= KF_W || y >= KF_H || a <= 0.f) return;
    if (a > 1.f) a = 1.f;
    uint32_t d = fb[y * KF_W + x];
    int dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255;
    int sr = (c >> 16) & 255, sg = (c >> 8) & 255, sb = c & 255;
    put(fb, x, y, RGB(dr + (int)((sr - dr) * a), dg + (int)((sg - dg) * a), db + (int)((sb - db) * a)));
}

static uint32_t lerp_c(uint32_t a, uint32_t b, float k)
{
    int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255;
    int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
    return RGB(ar + (int)((br - ar) * k), ag + (int)((bg - ag) * k), ab + (int)((bb - ab) * k));
}

static void draw_glyph(uint32_t *fb, int x, int y, int sc, uint32_t col, char ch)
{
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    const char *p = strchr(GCH, ch);
    if (!p || !ch) return;
    const char *g = GLY[p - GCH];
    for (int r = 0; r < 5; r++) {
        int bits = g[r] - '0';
        for (int c = 0; c < 3; c++)
            if (bits & (4 >> c))
                for (int dy = 0; dy < sc; dy++)
                    for (int dx = 0; dx < sc; dx++)
                        put(fb, x + c * sc + dx, y + r * sc + dy, col);
    }
}

static int text_w(const char *s, int sc) { return (int)strlen(s) * 4 * sc - sc; }

static void draw_text(uint32_t *fb, int x, int y, int sc, uint32_t col, const char *s)
{
    for (; *s; s++, x += 4 * sc) draw_glyph(fb, x, y, sc, col, *s);
}

static void draw_text_shadow(uint32_t *fb, int x, int y, int sc, uint32_t col, const char *s)
{
    draw_text(fb, x + 1, y + 1, sc, RGB(10, 6, 30), s);
    draw_text(fb, x, y, sc, col, s);
}

static void draw_text_center(uint32_t *fb, int y, int sc, uint32_t col, const char *s)
{
    draw_text_shadow(fb, (KF_W - text_w(s, sc)) / 2, y, sc, col, s);
}

/* ------------------------------------------------------------------ */
/* Estilo atual                                                       */
/* ------------------------------------------------------------------ */
static int fox_x(void) { return G.gs ? (int)G.gx : FOX_X; }

/* altura do centro do rastro na coluna x. No jogo ele segue o caminho que a raposa fez */
static float trail_y(float x)
{
    if (G.gs) {
        int d = (int)((float)fox_x() + 12.f - x);
        if (d < 0) d = 0;
        if (d > 255) d = 255;
        return G.hist[(G.hidx - d) & 255] + 2.f * sinf((x + G.tp) * 0.07f);
    }
    return 66.f + 4.f * sinf((x + G.tp) * 0.07f);
}

static void apply_style(int i)
{
    G.style = i;
    G.seen |= 1 << i;
    cur_skin = G.skin;
    ST = &STYLES[i];
    build_fox(ST);
    for (int k = 0; k < NSTARS; k++) {
        Star *s = &G.stars[k];
        switch (ST->bg) {
        case BG_PETALS: s->vy = (s->layer == 0) ? 0.f : 6.f + 9.f * s->layer; break;
        case BG_EMBERS: s->vy = (s->layer == 0) ? 0.f : -(8.f + 12.f * s->layer); break;
        case BG_SPIRITS: s->vy = (s->layer == 0) ? 0.f : -(3.f + 3.f * s->layer); break;
        default: s->vy = 0.f; break;
        }
    }
    A.n = 0;
    A.pk = 0.0;
    G.banner = 1.8f;
}

/* ------------------------------------------------------------------ */
/* Minigame escondido (botão Options)                                 */
/* ------------------------------------------------------------------ */
static int game_score(void) { return (int)G.sc_f + G.orbs * 10 + G.bonus; }

/* fator de velocidade: começa em 1.0 e sobe aos poucos com o tempo de jogo e a fase */
typedef struct {
    const char *name;
    float f0, grow, cap;     /* velocidade inicial, ganho por segundo, teto */
    int lives, maxlives;
    float spawn, items;      /* multiplicadores: intervalo entre obstáculos, espera entre itens */
    int comet_lvl;           /* fase em que os cometas aparecem */
    uint32_t col;
} Diff;
static const Diff DIFS[3] = {
    { "FACIL",   1.00f, 0.008f, 2.2f, 4, 5, 1.25f, 0.75f, 3, RGB(110, 255, 170) },
    { "NORMAL",  1.25f, 0.010f, 2.6f, 3, 5, 1.10f, 1.00f, 2, RGB(255, 226, 110) },
    { "DIFICIL", 1.65f, 0.014f, 3.2f, 3, 4, 0.90f, 1.30f, 1, RGB(255, 90, 100) },
};
#define DF (DIFS[G.dif])

static float game_factor(void)
{
    float f = DF.f0 + DF.grow * G.gt + 0.04f * (float)(G.level - 1);
    return f > DF.cap ? DF.cap : f;
}
static float game_speed(void) { return 105.f * game_factor(); }

static const uint32_t PU_COL[5] = {
    RGB(110, 200, 255), RGB(255, 90, 110), RGB(255, 214, 80), RGB(150, 150, 255), RGB(190, 120, 255)
};

static void game_reset_trail(void)
{
    for (int i = 0; i < 256; i++) G.hist[i] = G.gy + 15.f;
}

static void game_reset_state(void)
{
    G.gt = 0.f; G.bonus = 0;
    G.sh_t = G.mg_t = G.x2_t = G.sl_t = 0.f;
    G.item_cd = 7.f; G.boom = 0.f; G.happy = 0.f; G.hurt = 0.f;
    memset(G.fx, 0, sizeof G.fx);
}

static void game_toggle(void)
{
    if (G.gs) { G.gs = GS_OFF; game_reset_state(); return; }
    G.gs = GS_TITLE;
    G.credits = 0;
    G.gx = FOX_X; G.gy = 51.f; G.gvx = 0.f; G.gvy = 0.f;
    G.inv = 0.f; G.shake = 0.f; G.flash = 0.f;
    memset(G.ob, 0, sizeof G.ob);
    memset(G.pop, 0, sizeof G.pop);
    game_reset_state();
    game_reset_trail();
}

static void game_start(void)
{
    G.gs = GS_PLAY;
    G.plays++;
    G.noitem_t = 0.f;
    G.combo = 0; G.combo_t = 0.f; G.shower_t = 0.f; G.shower_next = 40.f;
    G.lives = DF.lives; G.orbs = 0; G.level = 1; G.sc_f = 0.f; G.newbest = 0;
    G.inv = 0.f; G.shake = 0.f; G.flash = 0.f;
    G.spawn_t = 1.2f; G.lvl_banner = 1.6f;
    G.gx = 28.f; G.gy = 51.f; G.gvx = 0.f; G.gvy = 0.f;
    memset(G.ob, 0, sizeof G.ob);
    memset(G.pop, 0, sizeof G.pop);
    game_reset_state();
    game_reset_trail();
}

static Obj *obj_new(void)
{
    for (int i = 0; i < NOBJ; i++)
        if (!G.ob[i].on) { memset(&G.ob[i], 0, sizeof(Obj)); G.ob[i].on = 1; return &G.ob[i]; }
    return NULL;
}

static void add_pop(float x, float y)
{
    for (int i = 0; i < NPOP; i++)
        if (G.pop[i].t <= 0.f) { G.pop[i].x = x; G.pop[i].y = y; G.pop[i].t = 0.35f; return; }
}

/* faíscas que saem de um ponto (coleta, batida, explosão) */
static void add_burst(float x, float y, int n, uint32_t c, float spd)
{
    for (int k = 0; k < n; k++)
        for (int i = 0; i < NFX; i++)
            if (G.fx[i].life <= 0.f) {
                float a = rndf() * 6.2832f, v = spd * (0.4f + 0.6f * rndf());
                G.fx[i].x = x; G.fx[i].y = y;
                G.fx[i].vx = cosf(a) * v; G.fx[i].vy = sinf(a) * v;
                G.fx[i].maxlife = G.fx[i].life = 0.35f + 0.4f * rndf();
                G.fx[i].c = c;
                break;
            }
}

static void spawn_item(float sp, float ymin, float ymax)
{
    Obj *o = obj_new();
    if (!o) return;
    int k = K_SHIELD + (int)(rnd() % 5u);
    if (k == K_SHIELD && G.sh_t > 0.f) k = K_MAGNET;   /* não oferece escudo se já tem um */
    o->kind = k; o->x = KF_W + 8.f; o->y = ymin + 6.f + rndf() * (ymax - ymin - 12.f);
    o->vx = -sp; o->r = 5.f; o->ph = rndf() * 6.28f;
    G.item_cd = (9.f + 5.f * rndf()) * DF.items;
}

static void spawn(void)
{
    const float sp = game_speed();
    const float ymin = 18.f, ymax = KF_H - 22.f;

    if (G.item_cd <= 0.f && rndf() < 0.22f) { spawn_item(sp, ymin, ymax); return; }

    const float r = rndf();
    if (r < 0.36f) {                                   /* fileira de estrelas */
        int n = 3 + (int)(rnd() % 3);
        float y0 = ymin + 8.f + rndf() * (ymax - ymin - 16.f), amp = rndf() * 9.f;
        for (int k = 0; k < n; k++) {
            Obj *o = obj_new();
            if (!o) return;
            o->kind = K_STAR; o->x = KF_W + 8.f + k * 13.f; o->y = y0 + sinf(k * 0.9f) * amp;
            o->vx = -sp; o->r = 3.f; o->ph = rndf() * 6.28f;
        }
    } else if (r < 0.385f && r >= 0.36f) {                        /* estrela dourada */
        Obj *o = obj_new();
        if (!o) return;
        o->kind = K_GOLD; o->x = KF_W + 8.f; o->y = ymin + 8.f + rndf() * (ymax - ymin - 16.f);
        o->vx = -sp; o->r = 4.f; o->ph = rndf() * 6.28f;
    } else if (r < 0.39f && G.lives < DF.maxlives) {             /* coração (vida extra) */
        Obj *o = obj_new();
        if (!o) return;
        o->kind = K_HEART; o->x = KF_W + 8.f; o->y = ymin + rndf() * (ymax - ymin);
        o->vx = -sp; o->r = 4.f;
    } else if (r > 0.86f && G.level >= DF.comet_lvl) {            /* cometa rápido */
        Obj *o = obj_new();
        if (!o) return;
        o->kind = K_COMET; o->x = KF_W + 8.f; o->y = ymin + rndf() * (ymax - ymin);
        o->vx = -sp * 2.3f; o->r = 2.5f;
    } else if (r > 0.76f && r <= 0.86f && G.level >= DF.comet_lvl + 2) {   /* disco voador */
        Obj *o = obj_new();
        if (!o) return;
        o->kind = K_UFO; o->x = KF_W + 10.f; o->y0 = o->y = 34.f + rndf() * (ymax - ymin - 40.f) + ymin * 0.5f;
        o->vx = -sp * 0.85f; o->r = 5.f; o->ph = rndf() * 6.28f;
    } else {                                            /* asteroides */
        int n = (G.level >= 4 && (rnd() % 3) == 0) ? 2 : 1;
        for (int k = 0; k < n; k++) {
            Obj *o = obj_new();
            if (!o) return;
            o->kind = K_AST; o->r = 4.f + rndf() * 5.f; o->x = KF_W + 10.f + k * 26.f;
            o->y = ymin + rndf() * (ymax - ymin);
            o->vx = -sp * (0.8f + rndf() * 0.3f);
            o->vy = G.level >= 3 ? (rndf() - 0.5f) * 16.f : 0.f;
            o->ph = rndf() * 6.28f;
        }
    }
}

static void pickup_item(const Obj *o)
{
    const uint32_t c = PU_COL[o->kind - K_SHIELD];
    G.noitem_t = 0.f;
    add_pop(o->x, o->y);
    add_burst(o->x, o->y, 14, c, 70.f);
    G.happy = 1.0f;
    switch (o->kind) {
    case K_SHIELD: G.sh_t = 20.f; sfx(6); break;
    case K_MAGNET: G.mg_t = 9.f; sfx(6); break;
    case K_X2: G.x2_t = 10.f; sfx(6); break;
    case K_SLOW: G.sl_t = 5.f; sfx(6); break;
    default:   /* fogo-fátuo: queima asteroides e cometas da tela */
        for (int i = 0; i < NOBJ; i++) {
            Obj *q = &G.ob[i];
            if (q->on && (q->kind == K_AST || q->kind == K_COMET || q->kind == K_UFO)) {
                add_burst(q->x, q->y, 6, RGB(190, 120, 255), 50.f);
                G.sc_f += 5.f;
                q->on = 0;
            }
        }
        G.boom = 0.6f;
        sfx(7);
        break;
    }
}

static void game_update(float dt)
{
    const float f = game_factor();

    /* entrada e movimento da raposa (com um pouco de inércia; ela fica mais ágil junto com o jogo) */
    float ix = G.ix, iy = G.iy;
    if (G.gs != GS_PLAY) { ix = 0.f; iy = 0.f; }
    float mag = sqrtf(ix * ix + iy * iy);
    if (mag > 1.f) { ix /= mag; iy /= mag; }
    const float ease = 1.f - expf(-12.f * dt);
    const float vmax = 120.f + 22.f * f;
    G.gvx += (ix * vmax - G.gvx) * ease;
    G.gvy += (iy * vmax - G.gvy) * ease;
    G.gx = clampf(G.gx + G.gvx * dt, 6.f, 150.f);
    G.gy = clampf(G.gy + G.gvy * dt, 12.f, 100.f);
    if (G.gs == GS_TITLE) G.gy = 51.f + 3.f * sinf(G.t * 2.f);

    /* histórico de altura: é ele que faz o rastro seguir a raposa (e rolar na velocidade do jogo) */
    G.hacc += dt * 70.f * G.vis;
    while (G.hacc >= 1.f) {
        G.hacc -= 1.f;
        G.hidx = (G.hidx + 1) & 255;
        G.hist[G.hidx] = G.gy + 15.f;
    }

    if (G.inv > 0.f) G.inv -= dt;
    if (G.shake > 0.f) G.shake -= dt;
    if (G.flash > 0.f) G.flash -= dt;
    if (G.lvl_banner > 0.f) G.lvl_banner -= dt;
    if (G.boom > 0.f) G.boom -= dt;
    if (G.item_cd > 0.f) G.item_cd -= dt;
    if (G.sh_t > 0.f) G.sh_t -= dt;
    if (G.mg_t > 0.f) G.mg_t -= dt;
    if (G.x2_t > 0.f) G.x2_t -= dt;
    if (G.sl_t > 0.f) G.sl_t -= dt;
    for (int i = 0; i < NPOP; i++)
        if (G.pop[i].t > 0.f) G.pop[i].t -= dt;

    if (G.gs != GS_PLAY) return;

    G.gt += dt;
    if (G.combo_t > 0.f) { G.combo_t -= dt; if (G.combo_t <= 0.f) G.combo = 0; }

    /* chuva de meteoros: aviso de 1,6 s e depois uma saraivada de asteroides pequenos na diagonal */
    if (G.level >= 4) {
        if (G.shower_t <= 0.f) {
            G.shower_next -= dt;
            if (G.shower_next <= 0.f) { G.shower_t = 7.f; G.shower_acc = 0.f; G.shower_next = 45.f + 20.f * rndf(); sfx(5); }
        } else {
            G.shower_t -= dt;
            if (G.shower_t < 5.4f) {
                G.shower_acc -= dt;
                if (G.shower_acc <= 0.f) {
                    G.shower_acc = 0.30f * DF.spawn;
                    Obj *o = obj_new();
                    if (o) {
                        o->kind = K_AST; o->r = 2.5f + rndf() * 2.f;
                        o->x = 150.f + rndf() * 110.f; o->y = 8.f + rndf() * 10.f;
                        o->vx = -game_speed() * 1.3f; o->vy = 34.f + 22.f * rndf(); o->ph = rndf() * 6.28f;
                    }
                }
            }
        }
    }
    G.sc_f += dt * 4.f * f * (G.x2_t > 0.f ? 2.f : 1.f);
    int lvl = 1 + game_score() / 150;
    if (lvl > G.level) { G.level = lvl; G.lvl_banner = 1.6f; sfx(5); }

    const float wdt = dt * G.wmul;      /* o mundo anda mais devagar na câmera lenta */
    G.spawn_t -= wdt;
    if (G.spawn_t <= 0.f) {
        spawn();
        float base = 1.05f / powf(f, 0.75f);
        base = clampf(base, 0.38f, 1.1f);
        G.spawn_t = base * DF.spawn * (0.7f + 0.6f * rndf());
    }

    /* "caixa" de colisão menor que o sprite, para ser justo com quem joga */
    const float rx0 = G.gx + 8.f, rx1 = G.gx + 32.f, ry0 = G.gy + 7.f, ry1 = G.gy + 20.f;
    const float cx0 = G.gx + 20.f, cy0 = G.gy + 13.f;
    for (int i = 0; i < NOBJ; i++) {
        Obj *o = &G.ob[i];
        if (!o->on) continue;
        o->x += o->vx * wdt;
        o->y += o->vy * wdt;
        if (o->kind == K_UFO) o->y = o->y0 + sinf(G.gt * 2.4f + o->ph) * 17.f;
        if (o->vy != 0.f && (o->y < 14.f || o->y > KF_H - 18.f)) o->vy = -o->vy;
        if (o->x < -30.f) { o->on = 0; continue; }

        /* ímã: estrelas e corações perto da raposa vêm até ela */
        if (G.mg_t > 0.f && (o->kind == K_STAR || o->kind == K_HEART)) {
            float mx = cx0 - o->x, my = cy0 - o->y;
            if (mx * mx + my * my < 56.f * 56.f) {
                float k = fminf(1.f, 7.f * dt);
                o->x += mx * k; o->y += my * k;
            }
        }

        float cx = clampf(o->x, rx0, rx1), cy = clampf(o->y, ry0, ry1);
        float dx = o->x - cx, dy = o->y - cy;
        float rr = (o->kind == K_AST || o->kind == K_COMET || o->kind == K_UFO) ? o->r - 1.f : o->r + 3.f;
        if (dx * dx + dy * dy > rr * rr) continue;

        if (o->kind == K_STAR || o->kind == K_GOLD) {
            G.orbs++;
            if (G.x2_t > 0.f) G.bonus += 10;
            G.combo = (G.combo_t > 0.f) ? G.combo + 1 : 1;
            G.combo_t = o->kind == K_GOLD ? 2.4f : 1.5f;
            if (G.combo > G.combo_best) G.combo_best = G.combo;
            if (G.combo >= 3) G.bonus += (G.combo > 10 ? 10 : G.combo);
            if (o->kind == K_GOLD) { G.bonus += 50; G.combo += 2; sfx(6); }
            G.happy = 0.6f;
            add_pop(o->x, o->y); add_burst(o->x, o->y, 5, RGB(255, 226, 110), 45.f);
            if (o->kind == K_STAR) sfx(1);
            o->on = 0;
        } else if (o->kind == K_HEART) {
            if (G.lives < DF.maxlives) G.lives++;
            G.happy = 0.9f;
            add_pop(o->x, o->y); add_burst(o->x, o->y, 8, RGB(255, 96, 140), 55.f);
            sfx(4); o->on = 0;
        } else if (o->kind >= K_SHIELD && o->kind <= K_BLAST) {
            pickup_item(o);
            o->on = 0;
        } else if (G.inv <= 0.f) {
            if (G.sh_t > 0.f) {           /* o escudo estoura no lugar da vida */
                G.sh_t = 0.f; G.inv = 0.9f; G.shake = 0.15f; G.happy = 0.f;
                add_burst(cx0, cy0, 16, PU_COL[0], 80.f);
                sfx(7);
                if (o->kind == K_COMET || o->kind == K_UFO) o->on = 0;
                continue;
            }
            G.lives--; G.inv = 1.6f; G.shake = 0.3f; G.flash = 0.25f; G.hurt = 0.9f; G.happy = 0.f; sfx(2);
            add_burst(cx0, cy0, 12, RGB(255, 120, 100), 70.f);
            G.combo = 0; G.combo_t = 0.f;
            if (o->kind == K_COMET || o->kind == K_UFO) o->on = 0;
            if (G.lives <= 0) {
                G.lives = 0; G.gs = GS_OVER; G.shake = 0.5f; sfx(3);
                G.sh_t = G.mg_t = G.x2_t = G.sl_t = 0.f;
                G.newbest = game_score() > G.bests[G.dif];
                if (G.newbest) G.bests[G.dif] = game_score();
                break;
            }
        }
    }
}


/* continua em kitsune_core_2.inc (cenário vivo, minigame e desenho) */
#include "kitsune_core_2.inc"
