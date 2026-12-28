/*
 * Teste no PC (sem SDL): gera imagens PPM e confere o áudio de todos os estilos.
 *   ./test_host   -> jogo.ppm (minigame), estilos.ppm (folha com todos os estilos), estilo_N.ppm,
 *                    creditos.ppm, icon.ppm e um resumo do áudio
 */
#include "kitsune_core.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t fb[KF_W * KF_H];

static void save_ppm(const char *name, const uint32_t *px, int w, int h)
{
    FILE *f = fopen(name, "wb");
    if (!f) { perror(name); exit(1); }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        uint8_t rgb[3] = { (px[i] >> 16) & 255, (px[i] >> 8) & 255, px[i] & 255 };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void save_scaled(const char *name, int scale)
{
    int w = KF_W * scale, h = KF_H * scale;
    uint32_t *big = malloc((size_t)w * h * 4);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) big[y * w + x] = fb[(y / scale) * KF_W + x / scale];
    save_ppm(name, big, w, h);
    free(big);
}

int main(void)
{
    kf_init();
    {   /* idiomas: textos completos, cabem na tela; e o ciclo / idioma secreto */
        int bad = kf_test_text();
        if (bad) { printf("ERRO: %d problema(s) nos textos\n", bad); return 1; }
        kf_set_language(KF_LANG_PT);
        for (int i = 0; i < 4; i++) kf_next_language();           /* PT>EN>ES>FR>PT */
        if (kf_get_language() != KF_LANG_PT) { puts("ERRO: ciclo de idiomas"); return 1; }
        for (int i = 0; i < 100; i++) kf_update(0.05f);            /* passa o tempo: a sequencia recomeca */
        for (int i = 0; i < 8; i++) kf_next_language();
        if (kf_get_language() == KF_LANG_KON) { puts("ERRO: idioma secreto abriu cedo"); return 1; }
        kf_next_language();
        if (kf_get_language() != KF_LANG_KON) { puts("ERRO: idioma secreto nao abriu com 9 toques"); return 1; }
        kf_next_language();
        if (kf_get_language() != KF_LANG_PT) { puts("ERRO: nao saiu do idioma secreto"); return 1; }
        for (int l = 0; l < 5; l++)
            for (int k = 0; k < 5; k++) {                          /* renderiza tudo: passeio, creditos, jogo */
                kf_set_language(l); kf_set_input_kind(k);
                kf_render(fb); kf_toggle_credits(); kf_render(fb); kf_toggle_credits();
                kf_toggle_game(); kf_update(0.1f); kf_render(fb); kf_toggle_game();
            }
        kf_set_language(KF_LANG_EN); kf_set_input_kind(KF_INPUT_KEYS);
        puts("idiomas: ok");
    }
    {   /* segredos da comemoração de 1 milhão de views */
        #define FAIL(m) do { puts("ERRO: " m); return 1; } while (0)
        kf_init(); kf_set_language(KF_LANG_PT);
        int ex[KF_EXTRA_N]; kf_get_extra(ex);
        if (ex[0] != 0 || kf_secrets_found() != 0) FAIL("comeco sem segredos");

        /* codigo secreto (cima cima baixo baixo esq dir esq dir) libera a skin 1 milhao */
        const int code[8] = { 0, 0, 1, 1, 2, 3, 2, 3 };
        for (int i = 0; i < 8; i++) { kf_secret(code[i]); kf_update(0.1f); }
        kf_render(fb); save_scaled("seg_milhao.ppm", 4);
        kf_get_extra(ex);
        if (!(ex[0] & 3)) FAIL("codigo nao liberou a skin 1 milhao");
        for (int i = 0; i < 40; i++) kf_update(0.1f);
        for (int i = 0; i < 8; i++) { kf_secret(code[i]); kf_update(0.1f); }       /* de novo: desliga */
        kf_get_extra(ex);
        if (ex[0] & 2) FAIL("codigo nao desligou a skin");
        for (int i = 0; i < 8; i++) { kf_secret(code[i]); kf_update(0.1f); }       /* liga */
        for (int i = 0; i < 40; i++) kf_update(0.1f);

        /* latido: aperta o botao sem parar na tela de voo */
        for (int i = 0; i < 5; i++) { kf_next_style(); kf_update(0.1f); }
        kf_get_extra(ex);
        if (ex[0] & 8) FAIL("latido cedo demais");
        kf_next_style(); kf_update(0.1f); kf_render(fb); save_scaled("seg_latido.ppm", 4);
        kf_get_extra(ex);
        if (!(ex[0] & 8)) FAIL("latido nao veio");
        for (int i = 0; i < 40; i++) kf_update(0.1f);

        /* virus: aperta sem parar nos creditos; o botao so fecha depois de 1,2 s */
        kf_toggle_credits(); kf_render(fb); save_scaled("seg_creditos.ppm", 4);
        kf_next_style();                                    /* pagina do Hall da Fama */
        kf_update(0.1f); kf_render(fb); save_scaled("seg_hall.ppm", 4);
        kf_next_style();
        for (int i = 0; i < 6; i++) { kf_next_style(); kf_update(0.1f); }
        kf_get_extra(ex);
        if (!(ex[0] & 4)) FAIL("virus nao apareceu");
        for (int i = 0; i < 30; i++) kf_update(0.1f);
        kf_render(fb); save_scaled("seg_virus.ppm", 4);
        kf_next_style();
        for (int i = 0; i < 20; i++) kf_update(0.1f);
        kf_next_style();                                    /* fecha */
        kf_render(fb);
        for (int i = 0; i < 4; i++) kf_update(0.1f);

        /* orbis */
        kf_toggle_xmb(); for (int i = 0; i < 20; i++) kf_update(0.1f); kf_render(fb); save_scaled("seg_xmb.ppm", 4);
        kf_toggle_xmb();

        /* tempestade */
        kf_toggle_storm();
        for (int i = 0; i < 60; i++) kf_update(0.1f);
        float worst = 0.f; (void)worst;
        int shot = 0;
        for (int i = 0; i < 200 && !shot; i++) {
            kf_update(0.05f); kf_render(fb);
            if (i > 5) { save_scaled("seg_tempestade.ppm", 4); shot = 1; }
        }
        kf_toggle_storm();

        /* modo espelho: 5 toques seguidos de pausa no titulo do minigame */
        kf_toggle_game(); kf_update(0.1f);
        for (int i = 0; i < 5; i++) { kf_toggle_pause(); kf_update(0.1f); }
        if (kf_is_paused()) FAIL("modo espelho deixou o jogo pausado");
        kf_get_extra(ex);
        if (!(ex[0] & 32)) FAIL("modo espelho nao ligou");
        kf_game_action(); kf_set_input(1.f, 0.f);
        for (int i = 0; i < 10; i++) kf_update(0.05f);
        kf_render(fb); save_scaled("seg_espelho.ppm", 4);
        kf_toggle_game();

        /* a skin tambem vale no minigame; salvar e carregar */
        kf_toggle_game(); kf_update(0.1f); kf_game_action();
        for (int i = 0; i < 40; i++) kf_update(0.05f);
        kf_render(fb); save_scaled("seg_jogo_milhao.ppm", 4);
        kf_get_extra(ex);
        int found = kf_secrets_found();
        if (found != 6) { printf("segredos achados: %d (esperado 6)\n", found); return 1; }
        kf_init(); kf_set_extra(ex);
        int ex2[KF_EXTRA_N]; kf_get_extra(ex2);
        if (ex2[0] != ex[0] || ex2[1] != ex[1]) FAIL("salvar/carregar nao bate");
        if (kf_secrets_found() != 6) FAIL("carregar perdeu segredos");

        /* 1000 pontos liberam a skin sozinhos */
        kf_init();
        kf_toggle_game(); kf_update(0.1f); kf_game_action();
        for (int i = 0; i < 10; i++) { kf_test_set_game(3, 60); kf_update(0.02f); }
        kf_get_extra(ex);
        if (ex[0] & 1) FAIL("skin liberou cedo");
        for (int i = 0; i < 10; i++) { kf_test_set_game(3, 100); kf_update(0.02f); }
        kf_get_extra(ex);
        if (!(ex[0] & 1)) FAIL("1000 pontos nao liberaram a skin");
        kf_init();
        /* renderiza todo estado novo em todos os idiomas/dispositivos (sem estourar a memoria) */
        for (int l = 0; l < 5; l++) {
            kf_set_language(l);
            kf_toggle_storm(); kf_toggle_xmb();
            for (int i = 0; i < 80; i++) kf_update(0.05f);
            kf_toggle_credits(); kf_render(fb); kf_next_style(); kf_render(fb); kf_toggle_credits();
            kf_render(fb);
            kf_toggle_storm(); kf_toggle_xmb();
        }
        puts("segredos: ok");
    }
    {   /* cosmeticos: desbloqueios, menu, skins, rastros e musicas */
        int ex[KF_EXTRA_N];
        kf_init(); kf_set_language(KF_LANG_PT);
        kf_get_extra(ex);
        if (ex[4] != 0 || ex[5] != 0) FAIL("cosmeticos comecam bloqueados");
        /* pontuacao -> skins */
        kf_toggle_game(); kf_update(0.1f); kf_game_action();
        for (int i = 0; i < 6; i++) { kf_test_set_game(3, 40); kf_update(0.02f); }
        kf_get_extra(ex);
        if ((ex[4] & 7) != 1) FAIL("skin branca (300) nao liberou so ela");
        for (int i = 0; i < 6; i++) { kf_test_set_game(3, 70); kf_update(0.02f); }
        for (int i = 0; i < 6; i++) { kf_test_set_game(3, 95); kf_update(0.02f); }
        kf_get_extra(ex);
        if ((ex[4] & 7) != 7) FAIL("skins cyber/pixel nao liberaram");
        kf_toggle_game(); kf_update(0.1f);
        /* partidas -> onigiri/dango */
        for (int g = 0; g < 5; g++) { kf_toggle_game(); kf_update(0.1f); kf_game_action(); kf_update(0.1f); kf_toggle_game(); kf_update(0.1f); }
        kf_get_extra(ex);
        if (!(ex[4] & (2 << 4))) FAIL("onigiri/dango nao liberou com 5 partidas");
        /* estilos vistos -> sakura */
        for (int i = 0; i < 7; i++) { kf_set_style(i); kf_update(0.1f); }
        kf_get_extra(ex);
        if (!(ex[4] & (1 << 4))) FAIL("sakura nao liberou ao ver todos os estilos");
        /* virus -> binario */
        kf_toggle_credits();
        for (int i = 0; i < 6; i++) { kf_next_style(); kf_update(0.1f); }
        for (int i = 0; i < 30; i++) kf_update(0.1f);
        kf_next_style(); kf_update(0.1f);
        kf_get_extra(ex);
        if (!(ex[4] & (4 << 4))) FAIL("binario nao liberou com o virus");
        /* tempestade que passa -> lo-fi */
        for (int tries = 0; tries < 2; tries++) {      /* (se uma tempestade natural estava no ar, o 1o toque so a desliga) */
            kf_toggle_storm();
            for (int i = 0; i < 450; i++) kf_update(0.1f);
        }
        kf_get_extra(ex);
        if (!(ex[4] & (2 << 8))) FAIL("lo-fi nao liberou depois da tempestade");
        /* 60 s sem pegar item -> remix */
        kf_toggle_game(); kf_update(0.1f); kf_game_action();
        for (int i = 0; i < 1300; i++) { kf_test_set_game(99, 0); kf_test_no_items(); kf_update(0.05f); }
        kf_get_extra(ex);
        if (!(ex[4] & (1 << 8))) FAIL("remix nao liberou com 60 s sem item");
        kf_toggle_game(); kf_update(0.1f);

        /* menu: cima/baixo escolhe a linha, lados trocam */
        kf_toggle_credits(); kf_update(0.1f);
        kf_next_style(); kf_next_style();                  /* pagina 3 */
        if (!kf_menu_open()) FAIL("menu nao abriu na 3a pagina");
        kf_secret(3); kf_update(0.1f);                     /* raposa: proxima skin */
        kf_secret(1); kf_update(0.1f);                     /* linha rastro */
        kf_secret(3); kf_update(0.1f);
        kf_secret(1); kf_update(0.1f);                     /* linha musica */
        kf_secret(3); kf_update(0.1f);
        kf_get_extra(ex);
        if ((ex[5] & 15) != 1 || ((ex[5] >> 4) & 15) != 1 || ((ex[5] >> 8) & 15) != 1) { printf("selecao: %x\n", ex[5]); FAIL("menu nao trocou as opcoes"); }
        kf_secret(2); kf_secret(2); kf_update(0.1f);       /* musica: volta ate a original (pula o bloqueado) e ciclo */
        if (!kf_menu_open()) FAIL("direcional nao deve mudar de pagina no menu");
        kf_tap(60.f, 36.f); kf_update(0.1f);                /* toque na linha da raposa, lado esquerdo: skin anterior */
        kf_get_extra(ex);
        if ((ex[5] & 15) != 0) FAIL("toque no menu nao trocou");
        kf_render(fb); save_scaled("cos_menu.ppm", 4);
        kf_toggle_credits();

        /* cada skin e cada rastro: imagens e render sem estourar */
        for (int v = 0; v < 8; v++) {
            int e2[KF_EXTRA_N] = { 1, 9, 2000, 127, 0x377, 0, 0, 0 };
            e2[5] = v < 4 ? v : ((v - 3) << 4);
            kf_init(); kf_set_extra(e2);
            for (int i = 0; i < 90; i++) kf_update(1.f / 30.f);
            kf_render(fb);
            char nm[48]; snprintf(nm, sizeof nm, "cos_%d.ppm", v);
            save_scaled(nm, 4);
        }
        puts("cosmeticos: ok");
    }
    {   /* rodada 3: disco voador, estrela dourada, chuva de meteoros, combo e musicas novas */
        kf_init(); kf_set_language(KF_LANG_PT);
        kf_toggle_game(); kf_update(0.1f); kf_game_action(); kf_update(0.1f);
        int ufo = 0, gold = 0, shower = 0, shot = 0;
        for (int i = 0; i < 12000; i++) {
            kf_test_set_game(99, -1);
            kf_set_input(0.f, (float)sin(i * 0.02) );
            kf_update(0.05f);
            ufo |= kf_test_stat(0) > 0; gold |= kf_test_stat(1) > 0; shower |= kf_test_stat(2);
            if (!shot && kf_test_stat(0) && kf_test_stat(1)) { kf_render(fb); save_scaled("r3_cena.ppm", 4); shot = 1; }
            if (shot == 1 && kf_test_stat(2)) { for (int k = 0; k < 40; k++) kf_update(0.05f); kf_render(fb); save_scaled("r3_chuva.ppm", 4); shot = 2; }
        }
        if (!ufo) FAIL("disco voador nunca apareceu");
        if (!gold) FAIL("estrela dourada nunca apareceu");
        if (!shower) FAIL("chuva de meteoros nunca veio");
        if (kf_test_stat(3) < 3) FAIL("combo nunca passou de 2");
        printf("rodada 3: ufo=%d ouro=%d chuva=%d combo=%d fase=%d\n", ufo, gold, shower, kf_test_stat(3), kf_test_stat(4));
        for (int sg = 3; sg <= 5; sg++) {       /* musicas novas: som limpo */
            int e2[KF_EXTRA_N] = { 0, 0, 0, 127, 0x1F77, sg << 8, 0, 0 };
            kf_init(); kf_set_extra(e2);
            static int16_t au[48000 * 2 * 6];
            kf_audio(au, 48000 * 6);
            int pk = 0, clip = 0;
            for (int i = 0; i < 48000 * 12; i++) { int v = abs(au[i]); if (v > pk) pk = v; if (v >= 29000) clip++; }
            printf("musica %d: pico=%d\n", sg, pk);
            if (pk < 3000 || clip > 50) FAIL("musica nova muito baixa ou estourando");
        }
        puts("rodada 3: ok");
    }
    kf_init(); kf_set_language(KF_LANG_EN);
    int n = kf_style_count();

    /* folha de contato: 2 colunas, cada quadro em 2x */
    const int S = 2, cols = 2, rows = (n + cols - 1) / cols;
    const int cw = KF_W * S, ch = KF_H * S;
    uint32_t *sheet = calloc((size_t)cols * cw * rows * ch, 4);

    for (int i = 0; i < n; i++) {
        kf_set_style(i);
        kf_update(0.f);
        for (int k = 0; k < 240; k++) kf_update(1.f / 60.f);   /* 4 s de voo */
        kf_render(fb);

        char name[64];
        snprintf(name, sizeof name, "estilo_%d.ppm", i + 1);
        save_scaled(name, 4);

        int ox = (i % cols) * cw, oy = (i / cols) * ch;
        for (int y = 0; y < ch; y++)
            for (int x = 0; x < cw; x++)
                sheet[(oy + y) * cols * cw + ox + x] = fb[(y / S) * KF_W + x / S];

        /* áudio deste estilo: 14 s (mais de uma volta da melodia) */
        int frames = KF_AUDIO_RATE * 14;
        int16_t *pcm = malloc((size_t)frames * 4);
        kf_audio(pcm, frames);
        long peak = 0; double sum = 0; long clip = 0;
        for (int k = 0; k < frames * 2; k++) {
            long a = labs(pcm[k]);
            if (a > peak) peak = a;
            if (a >= 28500) clip++;
            sum += (double)pcm[k] * pcm[k];
        }
        printf("estilo %d: pico=%ld rms=%.0f amostras_no_limite=%ld\n", i + 1, peak, sqrt(sum / (frames * 2.0)), clip);
        free(pcm);
    }
    save_ppm("estilos.ppm", sheet, cols * cw, rows * ch);
    free(sheet);

    /* ---- minigame escondido: joga sozinho com entradas aleatórias ---- */
    {
        static uint32_t shots[4][KF_W * KF_H];
        int score, lives, level, orbs;

        kf_set_style(0);
        kf_update(0.f);
        kf_toggle_game();
        kf_update(0.f);
        if (!kf_in_game()) { puts("ERRO: o jogo nao abriu"); return 1; }
        for (int k = 0; k < 40; k++) kf_update(1.f / 60.f);
        kf_render(fb); memcpy(shots[0], fb, sizeof fb);

        kf_game_action();
        kf_update(0.f);
        kf_game_info(&score, &lives, &level, &orbs);
        if (lives != 3 || level != 1) { printf("ERRO: estado inicial lives=%d level=%d\n", lives, level); return 1; }

        /* 99 vidas e 70 estrelas (fase 5) para aguentar 2 min de teste com tudo aparecendo */
        kf_test_set_game(99, 70);
        uint32_t seed = 2024u;
        float ix = 0.f, iy = 0.f;
        long peak = 0;
        static int16_t abuf[800 * 2];
        for (int step = 0; step < 60 * 120; step++) {
            if (step % 24 == 0) {
                seed = seed * 1664525u + 1013904223u; ix = ((seed >> 16) & 255) / 127.5f - 1.f;
                seed = seed * 1664525u + 1013904223u; iy = ((seed >> 16) & 255) / 127.5f - 1.f;
            }
            kf_set_input(ix, iy);
            kf_update(1.f / 60.f);
            kf_audio(abuf, 800);
            for (int i = 0; i < 1600; i++) { long a = labs(abuf[i]); if (a > peak) peak = a; }
            if (step == 60 * 10) { kf_render(fb); memcpy(shots[1], fb, sizeof fb); }
            if (step == 60 * 20) kf_set_style(5);
            if (step == 60 * 26) { kf_render(fb); memcpy(shots[2], fb, sizeof fb); }
        }
        kf_game_info(&score, &lives, &level, &orbs);
        printf("minigame: score=%d lives=%d level=%d estrelas=%d pico_audio=%ld\n", score, lives, level, orbs, peak);
        if (orbs <= 70) { puts("ERRO: nenhuma estrela coletada em 2 min"); return 1; }
        if (lives >= 99) { puts("ERRO: nenhuma colisao em 2 min"); return 1; }
        if (peak > 30000) { puts("ERRO: audio estourou"); return 1; }

        /* morrer de verdade: 1 vida e continuar até acabar */
        kf_test_set_game(1, -1);
        int died = 0;
        for (int step = 0; step < 60 * 300 && !died; step++) {
            if (step % 24 == 0) {
                seed = seed * 1664525u + 1013904223u; ix = ((seed >> 16) & 255) / 127.5f - 1.f;
                seed = seed * 1664525u + 1013904223u; iy = ((seed >> 16) & 255) / 127.5f - 1.f;
            }
            kf_set_input(ix, iy);
            kf_update(1.f / 60.f);
            kf_game_info(&score, &lives, &level, &orbs);
            if (lives == 0) died = 1;
        }
        if (!died) { puts("ERRO: nao chegou ao fim de jogo"); return 1; }
        for (int k = 0; k < 20; k++) kf_update(1.f / 60.f);
        kf_render(fb); memcpy(shots[3], fb, sizeof fb);
        kf_game_action();
        kf_update(0.f);
        kf_game_info(&score, &lives, &level, &orbs);
        if (lives != 3) { puts("ERRO: reiniciar nao devolveu 3 vidas"); return 1; }
        puts("minigame: fim de jogo e reinicio ok");

        /* sair do jogo volta ao passeio normal */
        kf_toggle_game();
        kf_update(0.f);
        if (kf_in_game()) { puts("ERRO: nao saiu do jogo"); return 1; }

        /* folha 2x2 */
        const int gs = 2, gw = KF_W * gs, gh = KF_H * gs;
        uint32_t *gsheet = calloc((size_t)2 * gw * 2 * gh, 4);
        for (int i = 0; i < 4; i++) {
            int ox = (i % 2) * gw, oy = (i / 2) * gh;
            for (int y = 0; y < gh; y++)
                for (int x = 0; x < gw; x++)
                    gsheet[(oy + y) * 2 * gw + ox + x] = shots[i][(y / gs) * KF_W + x / gs];
        }
        save_ppm("jogo.ppm", gsheet, 2 * gw, 2 * gh);
        free(gsheet);
        for (int i = 0; i < 4; i++) {
            memcpy(fb, shots[i], sizeof fb);
            char nm[32];
            snprintf(nm, sizeof nm, "jogo_%d.ppm", i + 1);
            save_scaled(nm, 4);
        }
    }

    /* créditos no estilo 1 */
    kf_set_style(0);
    kf_update(0.f);
    kf_toggle_credits();
    kf_render(fb);
    save_scaled("creditos.ppm", 4);
    kf_toggle_credits();

    /* itens e poderes do minigame: um de cada na tela, com todos os poderes ligados */
    {
        for (int st = 0; st < 2; st++) {
            kf_set_style(st == 0 ? 0 : 3);
            kf_update(0.f);
            kf_toggle_game();
            kf_update(0.f);
            kf_game_action();
            kf_update(0.f);
            kf_test_items();
            if (kf_test_powers() != 4) { puts("ERRO: poderes nao ligaram"); return 1; }
            kf_set_input(0.f, 0.f);
            for (int k = 0; k < 40; k++) kf_update(1.f / 60.f);
            kf_render(fb);
            save_scaled(st == 0 ? "itens.ppm" : "itens_yokai.ppm", 4);
            kf_toggle_game();
            kf_update(0.f);
        }
        puts("itens: ok");
    }

    /* ícone 512x512: raposa clássica sobre o céu */
    {
        enum { SZ = 512, K = 13 };
        static uint32_t ic[SZ * SZ];
        for (int y = 0; y < SZ; y++)
            for (int x = 0; x < SZ; x++) {
                int r = 10 + y * 30 / SZ, g = 8 + y * 10 / SZ, b = 40 + y * 40 / SZ;
                ic[y * SZ + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
            }
        int fw, fh; kf_fox_size(&fw, &fh);
        int ox = (SZ - fw * K) / 2, oy = (SZ - fh * K) / 2;
        const uint32_t band[6] = { 0xFF78FFAA, 0xFF46E6E6, 0xFF5AA0FF, 0xFF966EFF, 0xFFDC64F0, 0xFFFF82BE };
        for (int b = 0; b < 6; b++)
            for (int y = oy + 9 * K + b * 2 * K; y < oy + 9 * K + (b + 1) * 2 * K; y++)
                for (int x = 0; x < ox + 9 * K; x++)
                    if (y >= 0 && y < SZ) ic[y * SZ + x] = band[b];
        for (int y = 0; y < fh; y++)
            for (int x = 0; x < fw; x++) {
                uint32_t c = kf_fox_pixel(x, y);
                if (!c) continue;
                for (int dy = 0; dy < K; dy++)
                    for (int dx = 0; dx < K; dx++) ic[(oy + y * K + dy) * SZ + ox + x * K + dx] = c;
            }
        save_ppm("icon.ppm", ic, SZ, SZ);
    }

    puts("ok");
    return 0;
}
