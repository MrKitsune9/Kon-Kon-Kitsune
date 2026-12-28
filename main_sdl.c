/*
 * Kon-Kon Kitsune - front-end SDL2 (Windows, Linux e Android)
 * Autor: Mr.Kitsune9
 *
 * Teclado / controle (PC):
 *   Z / Espaço / X do controle .... próximo estilo (no jogo: começar / jogar de novo)
 *   Setas ou WASD ................ mover no jogo; fora do jogo, setas trocam o estilo
 *   L1 / R1 (ou Q / E) ........... estilo anterior / próximo (no título: dificuldade)
 *   C / Quadrado ................. pausa      V / Triângulo ... créditos
 *   G / Enter / Options .......... abre e fecha o minigame escondido
 *   L / Back (controle) .......... troca o idioma (PT, EN, ES, FR)
 *   F11 / Alt+Enter .............. tela cheia   ESC / Círculo .. voltar ou sair
 *
 * Toque (Android): botões na parte de baixo da tela; no jogo, arraste o dedo
 * na metade esquerda para mover a raposa (analógico virtual). O botão voltar do
 * Android faz o mesmo que ESC.
 */
#if defined(__has_include)
#  if __has_include(<SDL2/SDL.h>)
#    include <SDL2/SDL.h>
#  else
#    include <SDL.h>
#  endif
#else
#  include <SDL2/SDL.h>
#endif
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "kitsune_core.h"

static SDL_GameController *pad;      /* controle usado para ler direcional e analógico */
static SDL_AudioDeviceID dev;

/* ------------------------------------------------------------------ */
/* Recordes salvos em arquivo                                          */
/* ------------------------------------------------------------------ */
static char save_path[1024];
static int saved_bests[3];
static int saved_lang = -1;
static int saved_extra[KF_EXTRA_N];

static void bests_load(void)
{
    char *pref = SDL_GetPrefPath("MrKitsune9", "KonKonKitsune");
    if (!pref) return;
    snprintf(save_path, sizeof save_path, "%sbest.txt", pref);
    SDL_free(pref);
    FILE *f = fopen(save_path, "r");
    if (!f) return;
    int b[3] = { 0, 0, 0 }, lang = -1;
    int ex[KF_EXTRA_N] = { 0 };
    int n = fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d", &b[0], &b[1], &b[2], &lang, &ex[0], &ex[1], &ex[2], &ex[3], &ex[4], &ex[5], &ex[6], &ex[7]);
    if (n >= 3) {
        kf_set_bests(b);
        memcpy(saved_bests, b, sizeof b);
    }
    if (n >= 4 && lang >= 0 && lang <= KF_LANG_KON) { kf_set_language(lang); saved_lang = lang; }
    if (n >= 8) { kf_set_extra(ex); memcpy(saved_extra, ex, sizeof ex); }
    fclose(f);
}

static void bests_save_if_changed(void)
{
    if (!save_path[0]) return;
    int b[3];
    kf_get_bests(b);
    const int lang = kf_get_language();
    int ex[KF_EXTRA_N];
    kf_get_extra(ex);
    if (!memcmp(b, saved_bests, sizeof b) && lang == saved_lang && !memcmp(ex, saved_extra, sizeof ex)) return;
    FILE *f = fopen(save_path, "w");
    if (!f) return;
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d %d\n", b[0], b[1], b[2], lang, ex[0], ex[1], ex[2], ex[3], ex[4], ex[5], ex[6], ex[7]);
    fclose(f);
    memcpy(saved_bests, b, sizeof b);
    memcpy(saved_extra, ex, sizeof ex);
    saved_lang = lang;
}

/* ------------------------------------------------------------------ */
/* Áudio                                                               */
/* ------------------------------------------------------------------ */
static void audio_cb(void *ud, Uint8 *stream, int len)
{
    (void)ud;
    kf_audio((int16_t *)stream, len / 4);
}

static void use_any_pad(void)
{
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i)) {
            SDL_GameController *c = SDL_GameControllerOpen(i); /* devolve o mesmo se já estiver aberto */
            if (c) { pad = c; return; }
        }
}

static float clamp1(float v) { return v < -1.f ? -1.f : (v > 1.f ? 1.f : v); }

/* ------------------------------------------------------------------ */
/* Controles na tela (toque)                                           */
/* ------------------------------------------------------------------ */
enum { B_PREV, B_GAME, B_PAUSE, B_CREDITS, B_LANG, B_NEXT, NBTN };
#define BW_ 16
#define BH_ 14
static const int BX[NBTN] = { 4, 88, 112, 136, 160, KF_W - 4 - BW_ };
#define BY (KF_H - 4 - BH_)

/* ícones 7x7 */
static const char *const ICON[NBTN][7] = {
    { "...#...", "..##...", ".###...", "#####..", ".###...", "..##...", "...#..." },   /* < */
    { ".#...#.", "#######", "#.#.#.#", "#######", "#.....#", "#.###.#", ".#####." },    /* joystick/jogo (caricatura) */
    { "..#.#..", "..#.#..", "..#.#..", "..#.#..", "..#.#..", "..#.#..", "..#.#.." },   /* pausa */
    { "..###..", ".#...#.", "....#..", "...#...", "...#...", ".......", "...#..." },   /* ? (créditos) */
    { "..###..", ".#.#.#.", "#..#..#", "#######", "#..#..#", ".#.#.#.", "..###.." },   /* idioma (globo) */
    { "..#....", "..##...", "..###..", "..#####", "..###..", "..##...", "..#...." },   /* > */
};

static int cur_kind = KF_INPUT_KEYS;     /* dispositivo em uso: muda os nomes dos botões na tela */
static void set_kind(int k)
{
    if (k == cur_kind) return;
    cur_kind = k;
    kf_set_input_kind(k);
}

static int pad_kind(SDL_GameController *c)
{
    switch (c ? SDL_GameControllerGetType(c) : SDL_CONTROLLER_TYPE_UNKNOWN) {
    case SDL_CONTROLLER_TYPE_PS3: case SDL_CONTROLLER_TYPE_PS4: case SDL_CONTROLLER_TYPE_PS5:
        return KF_INPUT_PS;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
        return KF_INPUT_NINTENDO;
    default:
        return KF_INPUT_XBOX;
    }
}
static SDL_FingerID stick_id = -1;
static float stick_x0, stick_y0, stick_x, stick_y;   /* em pixels da janela */
static float stick_ix, stick_iy;

static int btn_visible(int b) { return !(b == B_CREDITS && kf_in_game()); }

static int btn_hit(int b, float lx, float ly)
{
    if (!btn_visible(b)) return 0;
    return lx >= BX[b] - 4 && lx <= BX[b] + BW_ + 4 && ly >= BY - 4 && ly <= BY + BH_ + 4;
}

/* janela (pixels) -> coordenadas logicas; SDL < 2.0.18 (ex.: Debian 11) nao tem SDL_RenderWindowToLogical */
static void win_to_logical(SDL_Renderer *ren, float px, float py, float *lx, float *ly)
{
#if SDL_VERSION_ATLEAST(2, 0, 18)
    SDL_RenderWindowToLogical(ren, (int)px, (int)py, lx, ly);
#else
    int w = 0, h = 0, lw = 0, lh = 0;
    SDL_GetRendererOutputSize(ren, &w, &h);
    SDL_RenderGetLogicalSize(ren, &lw, &lh);
    if (lw <= 0 || lh <= 0 || w <= 0 || h <= 0) { *lx = px; *ly = py; return; }
    float sc = (float)w / (float)lw, sy = (float)h / (float)lh;
    if (sy < sc) sc = sy;
    float ox = ((float)w - (float)lw * sc) * 0.5f, oy = ((float)h - (float)lh * sc) * 0.5f;
    *lx = (px - ox) / sc;
    *ly = (py - oy) / sc;
#endif
}

static void to_logical(SDL_Renderer *ren, SDL_Window *win, float nx, float ny, float *lx, float *ly)
{
    int w, h;
    SDL_GetWindowSize(win, &w, &h);
    win_to_logical(ren, (float)(int)(nx * (float)w), (float)(int)(ny * (float)h), lx, ly);
}

static void draw_overlay(SDL_Renderer *ren, SDL_Window *win)
{
    if (cur_kind != KF_INPUT_TOUCH) return;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    const int base_a = kf_in_game() ? 70 : 120;
    for (int b = 0; b < NBTN; b++) {
        if (!btn_visible(b)) continue;
        SDL_SetRenderDrawColor(ren, 12, 8, 40, base_a);
        SDL_Rect r = { BX[b], BY, BW_, BH_ };
        SDL_RenderFillRect(ren, &r);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, base_a + 80);
        for (int y = 0; y < 7; y++)
            for (int x = 0; x < 7; x++)
                if (ICON[b][y][x] == '#') {
                    SDL_Rect p = { BX[b] + 4 + x, BY + 3 + y, 1, 1 };
                    SDL_RenderFillRect(ren, &p);
                }
    }
    if (stick_id != -1) {
        int w, h;
        SDL_GetWindowSize(win, &w, &h);
        float bx, by, kx, ky;
        win_to_logical(ren, stick_x0, stick_y0, &bx, &by);
        float dx = stick_x - stick_x0, dy = stick_y - stick_y0;
        float R = 0.12f * (float)h, m = sqrtf(dx * dx + dy * dy);
        if (m > R) { dx *= R / m; dy *= R / m; }
        win_to_logical(ren, stick_x0 + dx, stick_y0 + dy, &kx, &ky);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 45);
        SDL_Rect base = { (int)bx - 12, (int)by - 12, 24, 24 };
        SDL_RenderFillRect(ren, &base);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 150);
        SDL_Rect knob = { (int)kx - 4, (int)ky - 4, 8, 8 };
        SDL_RenderFillRect(ren, &knob);
    }
}

static int g_running = 1;

static void do_prev(void) { if (!kf_difficulty_step(-1)) kf_prev_style(); }
static void do_next(void) { if (!kf_difficulty_step(1)) kf_next_style(); }
static void do_back(void) { if (kf_in_game()) kf_toggle_game(); else g_running = 0; }

static void button_action(int b)
{
    switch (b) {
    case B_PREV: do_prev(); break;
    case B_NEXT: do_next(); break;
    case B_GAME: kf_toggle_game(); break;
    case B_PAUSE: kf_toggle_pause(); break;
    case B_CREDITS: kf_toggle_credits(); break;
    case B_LANG: kf_next_language(); break;
    default: break;
    }
}

static void touch_event(SDL_Renderer *ren, SDL_Window *win, const SDL_Event *e)
{
    int w, h;
    SDL_GetWindowSize(win, &w, &h);
    float px = e->tfinger.x * (float)w, py = e->tfinger.y * (float)h;
    set_kind(KF_INPUT_TOUCH);

    if (e->type == SDL_FINGERDOWN) {
        float lx, ly;
        to_logical(ren, win, e->tfinger.x, e->tfinger.y, &lx, &ly);
        for (int b = 0; b < NBTN; b++)
            if (btn_hit(b, lx, ly)) { button_action(b); return; }
        if (kf_menu_open()) { kf_tap(lx, ly); return; }
        if (kf_in_game()) {
            kf_game_action();                       /* começar / jogar de novo */
            if (stick_id == -1 && e->tfinger.x < 0.6f) {
                stick_id = e->tfinger.fingerId;
                stick_x0 = stick_x = px; stick_y0 = stick_y = py;
            }
        } else if (e->tfinger.x < 0.3f) {
            kf_prev_style();
        } else {
            kf_next_style();
        }
    } else if (e->type == SDL_FINGERMOTION) {
        if (e->tfinger.fingerId == stick_id) { stick_x = px; stick_y = py; }
    } else if (e->type == SDL_FINGERUP) {
        if (e->tfinger.fingerId == stick_id) { stick_id = -1; stick_ix = stick_iy = 0.f; }
    }
    if (stick_id != -1) {
        float R = 0.12f * (float)h;
        stick_ix = clamp1((stick_x - stick_x0) / R);
        stick_iy = clamp1((stick_y - stick_y0) / R);
        if (fabsf(stick_ix) < 0.15f) stick_ix = 0.f;
        if (fabsf(stick_iy) < 0.15f) stick_iy = 0.f;
    }
}

/* ------------------------------------------------------------------ */
/* Entrada contínua                                                    */
/* ------------------------------------------------------------------ */
static void poll_input(void)
{
    float ix = stick_ix, iy = stick_iy;
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    if (ks[SDL_SCANCODE_LEFT] || ks[SDL_SCANCODE_A]) ix -= 1.f;
    if (ks[SDL_SCANCODE_RIGHT] || ks[SDL_SCANCODE_D]) ix += 1.f;
    if (ks[SDL_SCANCODE_UP] || ks[SDL_SCANCODE_W]) iy -= 1.f;
    if (ks[SDL_SCANCODE_DOWN] || ks[SDL_SCANCODE_S]) iy += 1.f;

    if (pad) {
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) ix -= 1.f;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) ix += 1.f;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP)) iy -= 1.f;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) iy += 1.f;
        float ax = (float)SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f;
        float ay = (float)SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f;
        if (ax > 0.25f || ax < -0.25f) ix += ax;
        if (ay > 0.25f || ay < -0.25f) iy += ay;
    }
    kf_set_input(clamp1(ix), clamp1(iy));
}

static void set_window_icon(SDL_Window *win)
{
    int w, h;
    kf_fox_size(&w, &h);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return;
    uint32_t *px = (uint32_t *)s->pixels;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint32_t c = kf_fox_pixel(x, y);
            px[y * (s->pitch / 4) + x] = c ? (0xFF000000u | c) : 0u;
        }
    SDL_SetWindowIcon(win, s);
    SDL_FreeSurface(s);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");   /* pixel art: sem suavizar */

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    Uint32 wflags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;
#if defined(__ANDROID__) || defined(__IPHONEOS__)
    wflags = SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_ALLOW_HIGHDPI;
#endif
    if (getenv("KF_FULLSCREEN")) wflags = SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP;   /* consoles portateis (PortMaster) */
    SDL_Window *win = SDL_CreateWindow("Kon-Kon Kitsune", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, 1280, 720, wflags);
    if (!win) { fprintf(stderr, "janela: %s\n", SDL_GetError()); return 1; }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(ren, KF_W, KF_H);
    SDL_RenderSetIntegerScale(ren, SDL_FALSE);

    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888,
                                         SDL_TEXTUREACCESS_STREAMING, KF_W, KF_H);
    if (!tex) { fprintf(stderr, "textura: %s\n", SDL_GetError()); return 1; }

    kf_init();
#if defined(__ANDROID__) || defined(__IPHONEOS__)
    cur_kind = KF_INPUT_TOUCH;               /* celular: começa com os botões de toque na tela */
    kf_set_input_kind(KF_INPUT_TOUCH);
#endif
    {   /* idioma: o do sistema; se o jogador já escolheu outro, bests_load() sobrescreve */
        SDL_Locale *loc = SDL_GetPreferredLocales();
        kf_set_language(loc && loc[0].language ? kf_language_from_code(loc[0].language) : KF_LANG_EN);
        if (loc) SDL_free(loc);
    }
    bests_load();
    {   time_t tt = time(NULL); struct tm *lt = localtime(&tt); kf_set_hour(lt ? lt->tm_hour : -1); }
    set_window_icon(win);
    SDL_ShowCursor(SDL_DISABLE);

    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i)) {
            SDL_GameController *c = SDL_GameControllerOpen(i);
            if (c && !pad) pad = c;
        }

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = KF_AUDIO_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = audio_cb;
    dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (dev == 0) fprintf(stderr, "sem áudio: %s\n", SDL_GetError());
    else SDL_PauseAudioDevice(dev, 0);

    static uint32_t fb[KF_W * KF_H];
    Uint64 last = SDL_GetPerformanceCounter();
    Uint32 save_tick = SDL_GetTicks();
    int auto_paused = 0;
    int max_frames = 0, frames = 0;           /* KF_FRAMES=N: sai depois de N quadros (testes) */
    { const char *mf = SDL_getenv("KF_FRAMES"); if (mf) max_frames = atoi(mf); }

    while (g_running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_QUIT: g_running = 0; break;
            case SDL_FINGERDOWN: case SDL_FINGERMOTION: case SDL_FINGERUP:
                touch_event(ren, win, &e);
                break;
            case SDL_APP_WILLENTERBACKGROUND:
                if (!kf_is_paused()) { kf_toggle_pause(); auto_paused = 1; }
                if (dev) SDL_PauseAudioDevice(dev, 1);
                bests_save_if_changed();
                break;
            case SDL_APP_DIDENTERFOREGROUND:
                if (dev) SDL_PauseAudioDevice(dev, 0);
                last = SDL_GetPerformanceCounter();
                if (auto_paused) { auto_paused = 0; if (kf_is_paused()) kf_toggle_pause(); }
                break;
            case SDL_CONTROLLERDEVICEADDED: {
                SDL_GameController *c = SDL_GameControllerOpen(e.cdevice.which);
                if (c && !pad) pad = c;
                break;
            }
            case SDL_CONTROLLERDEVICEREMOVED: {
                SDL_GameController *c = SDL_GameControllerFromInstanceID(e.cdevice.which);
                if (c) {
                    if (c == pad) pad = NULL;
                    SDL_GameControllerClose(c);
                }
                if (!pad) use_any_pad();
                break;
            }
            case SDL_CONTROLLERBUTTONDOWN:
                set_kind(pad_kind(SDL_GameControllerFromInstanceID(e.cbutton.which)));
                switch (e.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_A:              /* X */
                    if (kf_in_game()) kf_game_action(); else kf_next_style();
                    break;
                case SDL_CONTROLLER_BUTTON_DPAD_UP: kf_secret(0); break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN: kf_secret(1); break;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:     /* no jogo o direcional move a raposa */
                    kf_secret(3);
                    if (!kf_in_game()) kf_next_style();
                    break;
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                    kf_secret(2);
                    if (!kf_in_game()) kf_prev_style();
                    break;
                case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: do_next(); break;
                case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: do_prev(); break;
                case SDL_CONTROLLER_BUTTON_X: kf_toggle_pause(); break;       /* Quadrado */
                case SDL_CONTROLLER_BUTTON_Y:                                  /* Triângulo */
                    if (!kf_in_game()) kf_toggle_credits();
                    break;
                case SDL_CONTROLLER_BUTTON_B: do_back(); break;                /* Círculo */
                case SDL_CONTROLLER_BUTTON_START:                              /* Options */
                    if (SDL_GameControllerGetButton(SDL_GameControllerFromInstanceID(e.cbutton.which), SDL_CONTROLLER_BUTTON_BACK)) g_running = 0;   /* Select + Start sai (consoles portateis) */
                    else kf_toggle_game();
                    break;
                case SDL_CONTROLLER_BUTTON_BACK:                               /* Share / Select / Back */
                    if (SDL_GameControllerGetButton(SDL_GameControllerFromInstanceID(e.cbutton.which), SDL_CONTROLLER_BUTTON_START)) g_running = 0;
                    else kf_next_language();
                    break;
                case SDL_CONTROLLER_BUTTON_GUIDE: g_running = 0; break;
                default: break;
                }
                break;
            case SDL_KEYDOWN:
                if (e.key.repeat) break;
                set_kind(KF_INPUT_KEYS);
                switch (e.key.keysym.sym) {
                case SDLK_z: case SDLK_SPACE:
                    if (kf_in_game()) kf_game_action(); else kf_next_style();
                    break;
                case SDLK_UP: kf_secret(0); break;
                case SDLK_DOWN: kf_secret(1); break;
                case SDLK_RIGHT: kf_secret(3); if (!kf_in_game()) kf_next_style(); break;
                case SDLK_LEFT: kf_secret(2); if (!kf_in_game()) kf_prev_style(); break;
                case SDLK_x: kf_toggle_xmb(); break;
                case SDLK_t: kf_toggle_storm(); break;
                case SDLK_e: do_next(); break;
                case SDLK_q: do_prev(); break;
                case SDLK_c: kf_toggle_pause(); break;
                case SDLK_v: if (!kf_in_game()) kf_toggle_credits(); break;
                case SDLK_g: kf_toggle_game(); break;
                case SDLK_l: kf_next_language(); break;
                case SDLK_RETURN:
                    if (e.key.keysym.mod & KMOD_ALT) {
                        Uint32 fl = SDL_GetWindowFlags(win);
                        SDL_SetWindowFullscreen(win, (fl & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
                    } else kf_toggle_game();
                    break;
                case SDLK_F11: {
                    Uint32 fl = SDL_GetWindowFlags(win);
                    SDL_SetWindowFullscreen(win, (fl & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
                    break;
                }
                case SDLK_ESCAPE: case SDLK_AC_BACK: do_back(); break;
                default: break;
                }
                break;
            }
        }

        poll_input();

        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)((double)(now - last) / (double)SDL_GetPerformanceFrequency());
        last = now;

        if (dev) SDL_LockAudioDevice(dev);
        kf_update(dt);
        if (dev) SDL_UnlockAudioDevice(dev);

        kf_render(fb);
        SDL_UpdateTexture(tex, NULL, fb, KF_W * (int)sizeof(uint32_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        draw_overlay(ren, win);
        SDL_RenderPresent(ren);

        if (SDL_GetTicks() - save_tick > 1000) { save_tick = SDL_GetTicks(); bests_save_if_changed(); }
        if (max_frames && ++frames >= max_frames) g_running = 0;
    }

    bests_save_if_changed();
    if (dev) SDL_CloseAudioDevice(dev);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
