/*
 * Kitsune Fly - núcleo do app (independente de plataforma)
 * Autor: Mr.Kitsune9 (raposas, músicas e código originais)
 *
 * Este núcleo só calcula pixels e áudio. Quem desenha na tela e toca o som
 * é o "front-end" (main_sdl.c), então o mesmo código roda no PC e no PS4.
 */
#ifndef KITSUNE_CORE_H
#define KITSUNE_CORE_H

#include <stdint.h>

#define KF_W 240          /* resolução lógica; 8x = 1920x1080 exato */
#define KF_H 135
#define KF_AUDIO_RATE 48000

void kf_init(void);
void kf_update(float dt);                 /* dt em segundos */
void kf_render(uint32_t *fb);             /* fb: KF_W*KF_H pixels ARGB8888 */
void kf_audio(int16_t *out, int frames);  /* estéreo intercalado, 48 kHz */

/* estilos (raposa + rastro + fundo + música). A troca vale no próximo kf_update */
int  kf_style_count(void);
void kf_set_style(int i);
void kf_next_style(void);
void kf_prev_style(void);

void kf_toggle_pause(void);

/* minigame escondido (botão Options): fuja dos asteroides, colete estrelas, 3 vidas */
void kf_toggle_game(void);               /* abre/fecha */
int  kf_in_game(void);
void kf_set_input(float dx, float dy);   /* -1..1, chamar todo quadro */
int  kf_difficulty_step(int dir);        /* L1/R1 no título e no fim de jogo: 1 se usou o botão */
void kf_get_bests(int out[3]);           /* recordes (fácil, normal, difícil) para o front-end salvar */
void kf_set_bests(const int in[3]);      /* ...e carregar na abertura */
enum { KF_LANG_PT, KF_LANG_EN, KF_LANG_ES, KF_LANG_FR, KF_LANG_KON };
enum { KF_INPUT_KEYS, KF_INPUT_PS, KF_INPUT_XBOX, KF_INPUT_NINTENDO, KF_INPUT_TOUCH };
void kf_set_input_kind(int kind);        /* qual dispositivo está em uso (muda os nomes dos botões na tela) */
void kf_set_language(int lang);
int  kf_get_language(void);
int  kf_language_from_code(const char *code);   /* "pt-BR", "en", "es"... -> KF_LANG_* */
void kf_next_language(void);             /* botão de idioma (9 toques seguidos = segredo) */
int  kf_difficulty(void);                /* 0 fácil, 1 normal, 2 difícil */
void kf_game_action(void);               /* X: começar / jogar de novo */
int  kf_game_score(void);
void kf_game_info(int *score, int *lives, int *level, int *orbs);
#ifdef KF_TEST
void kf_test_set_game(int lives, int orbs);   /* só para testes: -1 mantém o valor */
int  kf_test_stat(int what);                  /* só para testes: 0 discos voadores, 1 estrelas douradas, 2 chuva de meteoros, 3 melhor combo, 4 fase */
void kf_test_no_items(void);                  /* só para testes: impede o surgimento de itens */
void kf_test_items(void);                     /* só para testes: liga todos os poderes e põe um de cada item na tela */
int  kf_test_powers(void);
int  kf_test_text(void);                      /* só para testes: confere os textos dos idiomas (0 = tudo certo) */                    /* só para testes: quantos poderes estão ativos (0..4) */
#endif

void kf_toggle_credits(void);

/* segredos da comemoração de 1 milhão de views */
void kf_secret(int dir);                  /* direcional fora do jogo: 0 cima, 1 baixo, 2 esquerda, 3 direita (código secreto) */
void kf_toggle_xmb(void);                 /* fundo "Orbis" */
void kf_toggle_storm(void);               /* tempestade (tecla T no PC) */
void kf_set_hour(int hour);               /* hora local 0..23 (de noite a tempestade é mais comum); -1 = desconhecida */
#define KF_EXTRA_N 8
void kf_get_extra(int out[KF_EXTRA_N]);   /* progresso para o front-end salvar: segredos, partidas, recorde, estilos vistos, cosmeticos */
void kf_set_extra(const int in[KF_EXTRA_N]);
int  kf_tap(float x, float y);            /* toque na pagina de personalizar (pixels logicos); 1 se usou */
int  kf_menu_open(void);
int  kf_secrets_found(void);
int  kf_is_paused(void);

/* usado só para gerar o ícone */
void     kf_fox_size(int *w, int *h);
uint32_t kf_fox_pixel(int x, int y);      /* 0 = transparente */

#endif
