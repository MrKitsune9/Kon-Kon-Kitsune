/*
 * Kon-Kon Kitsune - parte 2 do núcleo (vida do cenário, minigame e desenho).
 * Este arquivo é incluído no fim de kitsune_core.c (é a mesma unidade de
 * compilação; foi separado só para ficar de um tamanho mais fácil de editar).
 * Não compile este arquivo sozinho.
 */
/* ------------------------------------------------------------------ */
/* Vida do cenário: vagalumes amigos, estrela cadente, planetas        */
/* ------------------------------------------------------------------ */
static void planet_new(int first)
{
    G.planet.r = 7.f + rndf() * 9.f;
    G.planet.x = KF_W + G.planet.r * 2.f + (first ? rndf() * KF_W : rndf() * 60.f);
    G.planet.y = 12.f + rndf() * 52.f;
    G.planet.pal = (int)(rnd() % 3u);
    G.planet.ring = (rnd() % 3u) == 0;
}

static void life_update(float dt)
{
    /* vagalumes (fogo-fátuo amigo): seguem a raposa com mola, sempre um pouco atrasados */
    float fx0 = (float)fox_x() + 18.f;
    float fy0 = (G.gs ? G.gy : trail_y(FOX_X + 10) - 15.f) + 11.f;
    const float damp = expf(-4.f * dt);
    for (int i = 0; i < NWISP; i++) {
        Wisp *w = &G.wi[i];
        float tx = fx0 + cosf(G.t * (1.3f + 0.25f * i) + i * 2.1f) * (20.f + 4.f * i);
        float ty = fy0 + sinf(G.t * (1.7f + 0.2f * i) + i * 2.1f) * (13.f + 3.f * i) - 6.f;
        w->vx += (tx - w->x) * 9.f * dt; w->vy += (ty - w->y) * 9.f * dt;
        w->vx *= damp; w->vy *= damp;
        w->x += w->vx * dt; w->y += w->vy * dt;
    }

    /* estrela cadente de vez em quando */
    G.shoot_t -= dt;
    if (!G.shoot.on && G.shoot_t <= 0.f) {
        G.shoot.on = 1;
        G.shoot.x = KF_W * (0.45f + 0.6f * rndf()); G.shoot.y = 4.f + rndf() * 40.f;
        G.shoot.vx = -(150.f + 80.f * rndf()); G.shoot.vy = 40.f + 30.f * rndf();
        G.shoot.life = 1.2f;
        G.shoot_t = 3.f + 6.f * rndf();
    }
    if (G.shoot.on) {
        G.shoot.x += G.shoot.vx * dt; G.shoot.y += G.shoot.vy * dt; G.shoot.life -= dt;
        if (G.shoot.life <= 0.f || G.shoot.x < -30.f) G.shoot.on = 0;
    }

    /* planeta passando devagar lá no fundo */
    G.planet.x -= (4.f + G.planet.r * 0.35f) * dt * G.vis;
    if (G.planet.x < -G.planet.r * 3.f) planet_new(0);

    /* linhas de velocidade */
    for (int i = 0; i < NSL; i++) {
        SLine *l = &G.sl[i];
        l->x -= l->spd * dt * G.vis;
        if (l->x < -l->len) {
            l->x = KF_W + rndf() * 80.f; l->y = 14.f + rndf() * (KF_H - 28.f);
            l->len = 8.f + rndf() * 22.f; l->spd = 220.f + 160.f * rndf();
        }
    }

    /* faíscas */
    for (int i = 0; i < NFX; i++) {
        Fx *p = &G.fx[i];
        if (p->life <= 0.f) continue;
        p->life -= dt;
        p->x += p->vx * dt; p->y += p->vy * dt;
        p->vy += 40.f * dt; p->vx -= 40.f * dt;
    }
}

void kf_init(void)
{
    memset(&G, 0, sizeof G);
    memset(&A, 0, sizeof A);
    A.noise = 0x1234567u;
    G.rng = 0x9E3779B9u;
    G.pending = -1;
    G.dif = 1;
    G.lang_last = -10.f;
    G.storm_next = 4.f;

    for (int i = 0; i < NSTARS; i++) {
        Star *s = &G.stars[i];
        s->layer = i % 3;
        s->x = rndf() * KF_W;
        s->y = rndf() * KF_H;
        s->speed = (s->layer == 0) ? 12.f : (s->layer == 1) ? 35.f : 95.f;
        s->phase = rndf() * 6.28f;
    }
    G.vis = 1.f; G.wmul = 1.f; G.shoot_t = 2.f;
    planet_new(1);
    for (int i = 0; i < NSL; i++) {
        G.sl[i].x = rndf() * KF_W; G.sl[i].y = 14.f + rndf() * (KF_H - 28.f);
        G.sl[i].len = 8.f + rndf() * 22.f; G.sl[i].spd = 220.f + 160.f * rndf();
    }
    for (int i = 0; i < NWISP; i++) { G.wi[i].x = FOX_X + 10.f * i; G.wi[i].y = 60.f; }
    apply_style(0);
}

int kf_style_count(void) { return NSTYLES; }
void kf_set_style(int i) { G.pending = ((i % NSTYLES) + NSTYLES) % NSTYLES; }
/* ------------------------------------------------------------------ */
/* Segredos da comemoração de 1 milhão de views                       */
/* ------------------------------------------------------------------ */
#define F_MIL_UNLOCK 1
#define F_MIL_ON     2
#define F_VIRUS      4
#define F_BARK       8
#define F_XMB       16
#define F_MIRROR    32
#define F_STORM     64
#define F_CALM     128     /* viu uma tempestade passar (nao conta como segredo) */
#define F_SECRETS   (F_MIL_UNLOCK | F_VIRUS | F_BARK | F_XMB | F_MIRROR | F_STORM)

static int mil_on(void) { return (G.flags & F_MIL_UNLOCK) && (G.flags & F_MIL_ON); }

static void toast(int a, int b, int arg, float secs);

/* ---- cosmeticos: raposas, rastros e musicas desbloqueaveis ---- */
enum { ROW_SKIN, ROW_TRAIL, ROW_SONG, NROWS };
#define N_SKIN 4
#define N_TRAIL 5      /* 0 do estilo, 1 sakura, 2 onigiri/dango, 3 binario, 4 1 milhao */
#define N_SONG 6
static const int ROW_N[NROWS] = { N_SKIN, N_TRAIL, N_SONG };

static int cos_bit(int row, int i)
{
    if (i <= 0) return 0;
    return row == ROW_SKIN ? 1 << (i - 1) : (row == ROW_TRAIL ? 1 << (4 + i - 1) : 1 << (8 + i - 1));
}
static int cos_has(int row, int i)
{
    if (i == 0) return 1;
    if (row == ROW_TRAIL && i == 4) return (G.flags & F_MIL_UNLOCK) != 0;
    return (G.cos & cos_bit(row, i)) != 0;
}
static int cos_get(int row) { return row == ROW_SKIN ? G.skin : (row == ROW_TRAIL ? G.trail : G.song); }
static void cos_set(int row, int i)
{
    if (!cos_has(row, i)) return;
    if (row == ROW_SKIN) { G.skin = i; G.pending = G.style; }
    else if (row == ROW_TRAIL) {
        G.trail = i;
        if (i == 4) G.flags |= F_MIL_ON; else G.flags &= ~F_MIL_ON;
    } else G.song = i;
}

static void cos_unlock(int row, int i, int name_id)
{
    if (G.cos & cos_bit(row, i)) return;
    G.cos |= cos_bit(row, i);
    toast(T_UNLOCKED, name_id, -1, 4.f);
    sfx(6);
}

/* confere as condicoes de cada item secreto/de pontuacao */
static void cos_check(void)
{
    if (G.hi >= 300) cos_unlock(ROW_SKIN, 1, T_SK1);
    if (G.hi >= 600) cos_unlock(ROW_SKIN, 2, T_SK2);
    if (G.hi >= 900) cos_unlock(ROW_SKIN, 3, T_SK3);
    if (G.seen == 127) cos_unlock(ROW_TRAIL, 1, T_TR1);
    if (G.plays >= 5) cos_unlock(ROW_TRAIL, 2, T_TR2);
    if (G.flags & F_VIRUS) cos_unlock(ROW_TRAIL, 3, T_TR3);
    if (G.noitem_t >= 60.f) cos_unlock(ROW_SONG, 1, T_SG1);
    if ((G.flags & F_CALM) || G.hi >= 1200) cos_unlock(ROW_SONG, 2, T_SG2);
    if (kf_secrets_found() >= 6) cos_unlock(ROW_SONG, 3, T_SG3);
    if (G.hi >= 1650) cos_unlock(ROW_SONG, 4, T_SG4);
    if (G.plays >= 10) cos_unlock(ROW_SONG, 5, T_SG5);
}

/* aviso no meio da tela: duas linhas de texto (b = -1 não tem 2a linha); arg 0/1 preenche o %s com DESLIGADO/LIGADO */
static void toast(int a, int b, int arg, float secs)
{
    G.toast_a = a; G.toast_b = b; G.toast_arg = arg; G.toast_t = secs; G.toast_on = 1;
}

static void mil_unlock(void)
{
    G.flags |= F_MIL_UNLOCK | F_MIL_ON;
    G.trail = 4;
    toast(T_THX1, T_THX2, -1, 6.f);
    sfx(6);
}

static void storm_start(void)
{
    G.storm_t = 40.f; G.bolt_next = 1.2f; G.bolt = 0.f;
    G.flags |= F_STORM;
    toast(T_TOAST_STORM, -1, -1, 2.5f);
}

static void storm_roll(void)
{
    const int night = (G.hour >= 23 || (G.hour >= 0 && G.hour < 5));
    if ((int)(rnd() % 100u) < (night ? 30 : 5)) storm_start();
}

static void virus_start(void)
{
    G.virus_on = 1; G.virus_t = 0.f; G.credits = 0; G.hof = 0;
    G.flags |= F_VIRUS;
    sfx(3);
}

/* com o "vírus" na tela, o primeiro botão depois de 1,2 s fecha; antes disso os botões são ignorados */
static int eat_virus(void)
{
    if (!G.virus_on) return 0;
    if (G.virus_t > 1.2f) G.virus_on = 0;
    return 1;
}

static void bark_start(void)
{
    G.bark_t = 1.3f; G.happy = 1.3f;
    G.flags |= F_BARK;
    sfx(9);
}

/* apertar o botão de ação sem parar: nos créditos vira "vírus"; na tela de voo vira o latido */
static void mash(void)
{
    G.mash_n = (G.rt - G.mash_t < 0.45f) ? G.mash_n + 1 : 1;
    G.mash_t = G.rt;
    if (G.mash_n >= 6) {
        G.mash_n = 0;
        if (G.credits) virus_start();
        else if (!G.gs) bark_start();
    }
}

void kf_next_style(void)
{
    if (eat_virus()) return;
    mash();
    if (G.virus_on) return;
    if (G.credits) { if (!G.dpad_frame) G.hof = (G.hof + 1) % 3; return; }
    kf_set_style((G.pending >= 0 ? G.pending : G.style) + 1);
}
void kf_prev_style(void)
{
    if (eat_virus()) return;
    if (G.credits) { if (!G.dpad_frame) G.hof = (G.hof + 2) % 3; return; }
    kf_set_style((G.pending >= 0 ? G.pending : G.style) - 1);
}
void kf_toggle_pause(void)
{
    if (eat_virus()) return;
    if (G.gs == GS_TITLE) {          /* 5 toques seguidos no título do minigame: modo espelho */
        G.pmash_n = (G.rt - G.pmash_t < 1.2f) ? G.pmash_n + 1 : 1;
        G.pmash_t = G.rt;
        if (G.pmash_n >= 5) {
            G.pmash_n = 0;
            G.mirror ^= 1; G.flags |= F_MIRROR; G.paused = 0;
            toast(T_TOAST_MIRROR, -1, G.mirror, 2.5f);
            sfx(6);
            return;
        }
    }
    G.paused = !G.paused;
}
void kf_toggle_credits(void)
{
    if (eat_virus()) return;
    G.credits = !G.credits; G.hof = 0; G.menu_row = 0;
}
int kf_is_paused(void) { return G.paused; }

void kf_toggle_xmb(void)
{
    if (eat_virus()) return;
    G.xmb ^= 1; G.flags |= F_XMB;
    toast(T_TOAST_XMB, -1, G.xmb, 2.5f);
    sfx(5);
}

void kf_toggle_storm(void)
{
    if (G.storm_t > 0.f) { G.storm_t = 0.f; G.bolt = 0.f; }
    else storm_start();
}

/* muda a opcao de uma linha do menu para o proximo item liberado */
static void menu_change(int row, int dir)
{
    const int n = ROW_N[row];
    int i = cos_get(row);
    for (int k = 0; k < n; k++) {
        i = (i + dir + n) % n;
        if (cos_has(row, i)) { cos_set(row, i); sfx(5); return; }
    }
}

/* toque na pagina de personalizar (x, y em pixels logicos); devolve 1 se usou o toque */
int kf_tap(float x, float y)
{
    if (!(G.credits && G.hof == 2) || G.virus_on) return 0;
    int row = (int)((y - 36.f) / 24.f);
    if (row < 0 || row >= NROWS) return 0;
    G.menu_row = row;
    menu_change(row, x < KF_W / 2 ? -1 : 1);
    return 1;
}
int kf_menu_open(void) { return G.credits && G.hof == 2; }

/* código secreto no direcional: cima cima baixo baixo esquerda direita esquerda direita (0 cima, 1 baixo, 2 esquerda, 3 direita) */
void kf_secret(int dir)
{
    static const int8_t CODE[8] = { 0, 0, 1, 1, 2, 3, 2, 3 };
    if (G.credits) G.dpad_frame = 1;                 /* o direcional nao vira pagina nos creditos */
    if (G.credits && G.hof == 2 && !G.virus_on) {    /* pagina de personalizar */
        if (dir < 2) G.menu_row = (G.menu_row + (dir == 0 ? NROWS - 1 : 1)) % NROWS;
        else menu_change(G.menu_row, dir == 3 ? 1 : -1);
        return;
    }
    if (G.gs == GS_PLAY || G.virus_on) return;
    if (G.rt - G.code_t > 2.f) G.code_pos = 0;
    G.code_t = G.rt;
    if (dir == CODE[G.code_pos]) {
        if (++G.code_pos == 8) {
            G.code_pos = 0;
            if (!(G.flags & F_MIL_UNLOCK)) mil_unlock();
            else { G.flags ^= F_MIL_ON; toast(T_TOAST_MIL, -1, mil_on(), 2.5f); sfx(6); }
            G.trail = mil_on() ? 4 : (G.trail == 4 ? 0 : G.trail);
        }
    } else {
        G.code_pos = (dir == CODE[0]) ? 1 : 0;
    }
}

void kf_set_hour(int h) { G.hour = h; }
void kf_get_extra(int out[KF_EXTRA_N])
{
    out[0] = G.flags; out[1] = G.plays; out[2] = G.hi; out[3] = G.seen;
    out[4] = G.cos; out[5] = G.skin | (G.trail << 4) | (G.song << 8); out[6] = out[7] = 0;
}
void kf_set_extra(const int in[KF_EXTRA_N])
{
    G.cos = in[4] & 0xF77;
    {
        int sk = in[5] & 15, tr = (in[5] >> 4) & 15, sg = (in[5] >> 8) & 15;
        G.flags = in[0] & 255;
        if (!in[5] && (G.flags & F_MIL_UNLOCK) && (G.flags & F_MIL_ON)) tr = 4;   /* arquivo da versao anterior */
        G.skin = (sk < N_SKIN && cos_has(ROW_SKIN, sk)) ? sk : 0;
        G.trail = (tr < N_TRAIL && cos_has(ROW_TRAIL, tr)) ? tr : 0;
        G.song = (sg < N_SONG && cos_has(ROW_SONG, sg)) ? sg : 0;
        if (G.trail == 4) G.flags |= F_MIL_ON; else G.flags &= ~F_MIL_ON;
        G.pending = G.style;
    }
    G.flags = (G.flags & ~F_MIL_ON) | (G.trail == 4 ? F_MIL_ON : 0);
    G.plays = in[1] > 0 ? in[1] : 0;
    G.hi = in[2] > 0 ? in[2] : 0;
    G.seen |= in[3] & 127;
}
int kf_secrets_found(void)
{
    int n = 0;
    for (int b = 1; b <= F_STORM; b <<= 1) if (b & F_SECRETS & G.flags) n++;
    return n;
}

/* minigame: os pedidos só viram ação dentro de kf_update (que roda com o áudio travado) */
void kf_toggle_game(void) { if (eat_virus()) return; G.p_game = 1; }
int kf_in_game(void) { return G.gs != GS_OFF; }
void kf_set_input(float dx, float dy) { G.ix = G.mirror ? -dx : dx; G.iy = dy; }
void kf_game_action(void) { if (eat_virus()) return; G.p_act = 1; }
int kf_difficulty_step(int dir)     /* só vale na tela de título e no fim de jogo; devolve 1 se usou o botão */
{
    if (G.gs != GS_TITLE && G.gs != GS_OVER) return 0;
    G.dif = (G.dif + (dir > 0 ? 1 : 2)) % 3;
    sfx(5);
    return 1;
}
int kf_difficulty(void) { return G.dif; }

void kf_set_input_kind(int kind) { if (kind >= 0 && kind < KF_IN_COUNT) g_kind = kind; }
void kf_set_language(int lang) { if (lang >= 0 && lang < LANG_COUNT) g_lang = lang; }
int  kf_get_language(void) { return g_lang; }
int  kf_language_from_code(const char *code) { return lang_from_code(code); }
/* botão de idioma: PT > EN > ES > FR > PT...  Nove toques seguidos (as nove caudas) abrem o idioma secreto. */
void kf_next_language(void)
{
    G.lang_streak = (G.t - G.lang_last < 1.5f) ? G.lang_streak + 1 : 1;
    G.lang_last = G.t;
    if (G.lang_streak >= 9) {
        g_lang = LANG_KON;
        G.lang_streak = 0;
        sfx(6);
    } else if (g_lang >= LANG_VISIBLE - 1) {
        g_lang = LANG_PT;
    } else {
        g_lang++;
    }
    G.lang_banner = 1.6f;
}
void kf_get_bests(int out[3]) { for (int i = 0; i < 3; i++) out[i] = G.bests[i]; }
void kf_set_bests(const int in[3]) { for (int i = 0; i < 3; i++) G.bests[i] = in[i] > 0 ? in[i] : 0; }
int kf_game_score(void) { return game_score(); }

void kf_game_info(int *score, int *lives, int *level, int *orbs)
{
    *score = game_score(); *lives = G.lives; *level = G.level; *orbs = G.orbs;
}

#ifdef KF_TEST
void kf_test_set_game(int lives, int orbs)
{
    if (lives >= 0) G.lives = lives;
    if (orbs >= 0) G.orbs = orbs;
}

void kf_test_items(void)
{
    memset(G.ob, 0, sizeof G.ob);
    for (int k = 0; k < 5; k++) {
        Obj *o = obj_new();
        if (!o) break;
        o->kind = K_SHIELD + k; o->x = 118.f + 24.f * (float)k; o->y = 44.f + 14.f * (float)(k & 1);
        o->vx = 0.f; o->r = 5.f; o->ph = 0.7f * (float)k;
    }
    G.sh_t = 15.f; G.mg_t = 5.f; G.x2_t = 6.f; G.sl_t = 3.f;
}

int kf_test_stat(int what)
{
    int n = 0;
    switch (what) {
    case 0: case 1:
        for (int i = 0; i < NOBJ; i++) if (G.ob[i].on && G.ob[i].kind == (what ? K_GOLD : K_UFO)) n++;
        return n;
    case 2: return G.shower_t > 0.f;
    case 3: return G.combo_best;
    default: return G.level;
    }
}
void kf_test_no_items(void) { G.item_cd = 999.f; }

int kf_test_powers(void)
{
    return (G.sh_t > 0.f) + (G.mg_t > 0.f) + (G.x2_t > 0.f) + (G.sl_t > 0.f);
}
#endif

static void kf_step(float dt);

/* Se o aparelho for lento e o quadro demorar, o tempo é dividido em passos de até 1/30 s:
   o jogo continua na velocidade certa (só fica menos fluido), em vez de virar câmera lenta. */
void kf_update(float dt)
{
    if (G.pending >= 0) { apply_style(G.pending); G.pending = -1; }
    G.dpad_frame = 0;
    {   /* relógio que não para nem na pausa (vale para os toques seguidos dos segredos) */
        float r = dt > 0.25f ? 0.25f : dt;
        G.rt += r;
        if (G.toast_t > 0.f) { G.toast_t -= r; if (G.toast_t <= 0.f) G.toast_on = 0; }
    }
    if (G.p_game) { G.p_game = 0; game_toggle(); }
    if (G.p_act) {
        G.p_act = 0;
        if (!G.paused && (G.gs == GS_TITLE || G.gs == GS_OVER)) game_start();
    }
    if (G.paused) return;
    if (dt > 0.25f) dt = 0.25f;
    while (dt > 0.034f) { kf_step(0.033f); dt -= 0.033f; }
    kf_step(dt);
}

static void kf_step(float dt)
{
    if (dt > 0.05f) dt = 0.05f;
    G.t += dt;
    if (G.banner > 0.f) G.banner -= dt;
    if (G.lang_banner > 0.f) G.lang_banner -= dt;

    /* câmera lenta suaviza o ritmo do mundo; a velocidade visual acompanha o fator do jogo */
    {
        float tw = (G.gs == GS_PLAY && G.sl_t > 0.f) ? 0.55f : 1.f;
        G.wmul += (tw - G.wmul) * (1.f - expf(-6.f * dt));
    }
    if (G.gs) game_update(dt);
    {
        float tv = (G.gs == GS_PLAY) ? game_factor() * G.wmul : 1.f;
        G.vis += (tv - G.vis) * (1.f - expf(-3.f * dt));
    }
    G.tp += dt * 70.f * G.vis;
    if (G.happy > 0.f) G.happy -= dt;
    if (G.hurt > 0.f) G.hurt -= dt;
    if (G.bark_t > 0.f) G.bark_t -= dt;
    if (G.virus_on) { G.virus_t += dt; if (G.virus_t > 8.f) G.virus_on = 0; }

    /* progresso do jogo: recorde geral e a skin de 1 milhão (1000 pontos) */
    if (G.gs == GS_PLAY) {
        int sc = game_score();
        if (sc > G.hi) G.hi = sc;
        G.noitem_t += dt;
        if (sc >= 1000 && !(G.flags & F_MIL_UNLOCK)) mil_unlock();
    }

    cos_check();

    /* tempestade rara: chuva, raios suaves e raposa assustada */
    if (G.storm_t > 0.f) {
        G.storm_t -= dt;
        if (G.storm_t <= 0.f) { G.storm_t = 0.f; G.bolt = 0.f; G.flags |= F_CALM; }
        else {
            G.bolt_next -= dt;
            if (G.bolt_next <= 0.f) {
                G.bolt = 1.f; G.bolt_x = 24.f + rndf() * (KF_W - 48.f);
                G.bolt_next = 2.5f + rndf() * 4.f;
                G.scare = 1.3f; G.thunder_t = 0.4f + rndf() * 0.4f;
            }
        }
    } else {
        G.storm_next -= dt;
        if (G.storm_next <= 0.f) { G.storm_next = 90.f; storm_roll(); }
    }
    if (G.bolt > 0.f) G.bolt -= dt * 2.2f;
    if (G.scare > 0.f) G.scare -= dt;
    if (G.thunder_t > 0.f) { G.thunder_t -= dt; if (G.thunder_t <= 0.f) sfx(8); }

    for (int i = 0; i < NSTARS; i++) {
        Star *s = &G.stars[i];
        s->x -= s->speed * dt * G.vis;
        s->y += s->vy * dt;
        if (s->x < -4.f) { s->x += KF_W + 4; s->y = rndf() * KF_H; }
        if (s->y < -4.f) s->y += KF_H + 8;
        if (s->y > KF_H + 4.f) s->y -= KF_H + 8;
    }

    for (int i = 0; i < NSPARK; i++) {
        Spark *p = &G.sp[i];
        if (p->life > 0.f) { p->life -= dt; p->x -= 70.f * dt * G.vis; }
    }
    G.spark_acc += dt * 16.f * G.vis;
    while (G.spark_acc >= 1.f) {
        G.spark_acc -= 1.f;
        for (int i = 0; i < NSPARK; i++) {
            if (G.sp[i].life <= 0.f) {
                float x = rndf() * (fox_x() + 8);
                G.sp[i].x = x;
                G.sp[i].y = trail_y(x) + (rndf() - 0.5f) * 30.f;
                G.sp[i].maxlife = 0.5f + rndf() * 0.8f;
                G.sp[i].life = G.sp[i].maxlife;
                break;
            }
        }
    }

    life_update(dt);
}

/* ------------------------------------------------------------------ */
/* Desenho                                                            */
/* ------------------------------------------------------------------ */
static void draw_sky_body(uint32_t *fb)
{
    switch (ST->sky) {
    case SKY_CRESCENT:
        for (int y = 8; y < 40; y++)
            for (int x = 180; x < 222; x++) {
                float d1 = hypotf(x - 200.f, y - 22.f), d2 = hypotf(x - 204.f, y - 19.f);
                if (d1 <= 9.f && d2 > 8.f) put(fb, x, y, RGB(255, 244, 200));
            }
        break;
    case SKY_SUNSET: /* sol grande se pondo */
        for (int y = 76; y < KF_H; y++)
            for (int x = 160; x < 215; x++) {
                float d = hypotf(x - 188.f, y - 100.f);
                if (d <= 20.f) put(fb, x, y, lerp_c(RGB(255, 236, 120), RGB(255, 96, 56), (y - 80) / 40.f));
                else if (d <= 28.f) blend(fb, x, y, RGB(255, 140, 60), 0.18f * (28.f - d) / 8.f);
            }
        break;
    case SKY_MOON_PINK:
        for (int y = 10; y < 44; y++)
            for (int x = 178; x < 220; x++) {
                float d = hypotf(x - 198.f, y - 27.f);
                if (d <= 11.f) put(fb, x, y, RGB(255, 228, 238));
                else if (d <= 18.f) blend(fb, x, y, RGB(255, 200, 225), 0.2f * (18.f - d) / 7.f);
            }
        put(fb, 195, 24, RGB(238, 196, 214)); put(fb, 196, 24, RGB(238, 196, 214));
        put(fb, 201, 29, RGB(238, 196, 214)); put(fb, 200, 31, RGB(238, 196, 214));
        put(fb, 194, 30, RGB(238, 196, 214));
        break;
    case SKY_SYNTH_SUN: {
        const int cx = 120, cy = 80;
        for (int y = cy - 24; y < HORIZON; y++)
            for (int x = cx - 26; x < cx + 26; x++) {
                if (hypotf(x - (float)cx, y - (float)cy) > 23.f) continue;
                int below = y - (cy - 4);
                if (below > 0 && (below % 7) < below / 4) continue; /* listras */
                put(fb, x, y, lerp_c(RGB(255, 240, 110), RGB(255, 50, 170), (y - (cy - 23)) / 46.f));
            }
        break;
    }
    case SKY_MOON_BLUE:
        for (int y = 4; y < 60; y++)
            for (int x = 164; x < 228; x++) {
                float d = hypotf(x - 196.f, y - 30.f);
                if (d <= 13.f) put(fb, x, y, RGB(224, 240, 255));
                else if (d <= 26.f) { float k = (26.f - d) / 13.f; blend(fb, x, y, RGB(120, 170, 255), 0.22f * k * k); }
            }
        put(fb, 192, 27, RGB(196, 216, 240)); put(fb, 193, 27, RGB(196, 216, 240));
        put(fb, 199, 33, RGB(196, 216, 240)); put(fb, 198, 35, RGB(196, 216, 240));
        break;
    case SKY_MOON_GOLD:
        for (int y = 6; y < 50; y++)
            for (int x = 172; x < 220; x++) {
                float d = hypotf(x - 196.f, y - 28.f);
                if (d <= 12.f) put(fb, x, y, RGB(255, 224, 142));
                else if (d <= 20.f) blend(fb, x, y, RGB(255, 200, 100), 0.2f * (20.f - d) / 8.f);
            }
        break;
    }
}

/* fundo "Orbis": azul de menu de console com ondas suaves e bolinhas subindo */
static void draw_xmb(uint32_t *fb)
{
    for (int y = 0; y < KF_H; y++) {
        uint32_t c = lerp_c(RGB(6, 22, 96), RGB(34, 110, 230), (float)y / KF_H);
        for (int x = 0; x < KF_W; x++) fb[y * KF_W + x] = c;
    }
    for (int k = 0; k < 3; k++)
        for (int x = 0; x < KF_W; x++) {
            float yc = 58.f + 16.f * k + 12.f * sinf(x * (0.021f + 0.006f * k) + G.t * (0.6f + 0.25f * k) + k * 2.1f);
            for (int d = -5; d <= 5; d++) {
                float a = (0.20f - 0.035f * fabsf((float)d)) * (k == 1 ? 0.8f : 1.f);
                if (a > 0.f) blend(fb, x, (int)yc + d, RGB(190, 220, 255), a);
            }
        }
    for (int i = 0; i < 46; i++) {
        uint32_t h = hash2(i, 77);
        float spd = 6.f + (float)(h % 13u);
        float x = (float)((h >> 8) % KF_W) + 4.f * sinf(G.t * 0.8f + (float)i);
        float y = (float)KF_H - fmodf(G.t * spd + (float)((h >> 16) % KF_H), (float)KF_H + 6.f);
        float tw = 0.35f + 0.45f * (0.5f + 0.5f * sinf(G.t * 2.f + (float)i));
        int sz = (h & 3u) == 0 ? 2 : 1;
        for (int yy = 0; yy < sz; yy++)
            for (int xx = 0; xx < sz; xx++) blend(fb, (int)x + xx, (int)y + yy, RGB(255, 255, 255), tw);
    }
}

static void draw_background(uint32_t *fb)
{
    if (G.xmb) { draw_xmb(fb); return; }
    for (int y = 0; y < KF_H; y++) {
        float k = (float)y / KF_H;
        uint32_t c = lerp_c(ST->sky_top, ST->sky_bot, k * sqrtf(k));
        for (int x = 0; x < KF_W; x++) fb[y * KF_W + x] = c;
    }
    draw_sky_body(fb);
}

static void draw_particles(uint32_t *fb)
{
    for (int i = 0; i < NSTARS; i++) {
        Star *s = &G.stars[i];
        int x = (int)s->x, y = (int)s->y;

        if (ST->bg == BG_GRID && y >= HORIZON - 2) continue;
        if (ST->bg == BG_EMBERS && s->layer == 0 && y > 70) continue;

        int is_star = (ST->bg == BG_STARS || ST->bg == BG_GRID || s->layer == 0);
        if (is_star) {
            if (s->layer == 0) {
                int b = 70 + (int)(50 * sinf(G.t * 2.5f + s->phase));
                put(fb, x, y, RGB(b, b, b + 30));
            } else if (s->layer == 1) {
                put(fb, x, y, RGB(190, 200, 235));
            } else {
                for (int k = 0; k < 4; k++) blend(fb, x + k, y, RGB(255, 255, 255), 1.f - k * 0.27f);
            }
            continue;
        }

        switch (ST->bg) {
        case BG_PETALS: { /* pétalas girando devagar */
            int sx = x + (int)(sinf(G.t * 2.f + s->phase) * 2.f);
            uint32_t c = s->layer == 1 ? RGB(255, 170, 200) : RGB(255, 206, 224);
            put(fb, sx, y, c);
            put(fb, sx + 1, y, c);
            if (s->layer == 2) put(fb, sx, y + 1, RGB(255, 140, 180));
            break;
        }
        case BG_EMBERS: { /* brasas subindo */
            float a = 0.55f + 0.45f * sinf(G.t * 12.f + s->phase);
            uint32_t c = s->layer == 1 ? RGB(255, 150, 50) : RGB(255, 220, 110);
            blend(fb, x, y, c, a);
            if (s->layer == 2) blend(fb, x, y + 1, RGB(255, 100, 40), a * 0.6f);
            break;
        }
        case BG_SPIRITS: { /* chamas-fantasma azuis (kitsunebi) */
            float a = 0.35f + 0.4f * sinf(G.t * 2.f + s->phase);
            uint32_t c = RGB(150, 210, 255);
            blend(fb, x, y, c, a);
            blend(fb, x + 1, y, c, a * 0.6f);
            blend(fb, x, y + 1, c, a * 0.6f);
            blend(fb, x + 1, y + 1, c, a * 0.3f);
            break;
        }
        default: break;
        }
    }
}

static void draw_grid(uint32_t *fb)
{
    const uint32_t line = RGB(255, 70, 200);
    for (int y = HORIZON; y < KF_H; y++)
        for (int x = 0; x < KF_W; x++) blend(fb, x, y, RGB(20, 4, 48), 0.78f);

    float ph = fmodf(G.t * 0.9f, 1.f);
    for (int k = 0; k < 10; k++) {
        float z = (k + ph) / 10.f;
        int y = HORIZON + (int)(z * z * (KF_H - HORIZON));
        for (int x = 0; x < KF_W; x++) blend(fb, x, y, line, 0.35f + 0.5f * z);
    }
    for (int i = -14; i <= 14; i++)
        for (int y = HORIZON + 1; y < KF_H; y++) {
            int x = KF_W / 2 + (int)(i * (y - HORIZON) * 0.62f);
            blend(fb, x, y, line, 0.28f + 0.3f * (y - HORIZON) / (float)(KF_H - HORIZON));
        }
    for (int x = 0; x < KF_W; x++) blend(fb, x, HORIZON, RGB(255, 140, 230), 0.9f);
}

static void draw_heart(uint32_t *fb, int x, int y, uint32_t c);

/* trilha da skin "1 milhão": notas de dinheiro, corações e logos X voando atrás da raposa */
static void draw_trail_mil(uint32_t *fb)
{
    const int xend = fox_x() + 12;
    static const char *XL[5] = { "X...X", ".X.X.", "..X..", ".X.X.", "X...X" };
    for (int x = 0; x < xend; x++) {
        float fade = clampf(x / 50.f, 0.f, 1.f);
        int ty = (int)trail_y((float)x);
        for (int d = -2; d <= 2; d++)
            blend(fb, x, ty + d, RGB(255, 205, 60), fade * (d == 0 ? 0.5f : (d == 1 || d == -1 ? 0.28f : 0.12f)));
    }
    const float off = G.t * 60.f;
    const int base = (int)(off / 11.f);
    const float frac = off - (float)base * 11.f;
    for (int j = 0; j * 11 < xend + 11; j++) {
        float x = (float)xend - ((float)j * 11.f + frac);
        if (x < 6.f) break;
        float fade = clampf(x / 40.f, 0.f, 1.f);
        int y = (int)(trail_y(x) + sinf(x * 0.2f + G.t * 6.f) * 1.5f);
        int ix = (int)x, kind = (((base - j) % 3) + 3) % 3;
        if (fade < 0.35f) continue;
        if (kind == 0) {            /* nota de dinheiro */
            for (int yy = -2; yy <= 2; yy++)
                for (int xx = -4; xx <= 4; xx++) {
                    int edge = (yy == -2 || yy == 2 || xx == -4 || xx == 4);
                    int mid = (xx >= -1 && xx <= 1 && yy >= -1 && yy <= 1);
                    put(fb, ix + xx, y + yy, edge ? RGB(30, 120, 56) : (mid ? RGB(214, 246, 214) : RGB(84, 184, 104)));
                }
            put(fb, ix, y, RGB(40, 130, 60));
        } else if (kind == 1) {     /* coração */
            draw_heart(fb, ix - 3, y - 2, RGB(255, 80, 130));
        } else {                    /* logo X */
            for (int r = 0; r < 5; r++)
                for (int k = 0; k < 5; k++)
                    if (XL[r][k] == 'X') put(fb, ix - 2 + k, y - 2 + r, RGB(244, 244, 250));
        }
    }
}

/* rastros desbloqueaveis: sakura, onigiri/dango e codigo binario/hexadecimal */
static void draw_trail_cos(uint32_t *fb, int kind)
{
    const int xend = fox_x() + 12;
    const float S = kind == 3 ? 6.f : 11.f;
    for (int x = 0; x < xend; x++) {
        float fade = clampf(x / 50.f, 0.f, 1.f);
        int ty = (int)trail_y((float)x);
        uint32_t c = kind == 1 ? RGB(255, 170, 200) : (kind == 2 ? RGB(255, 236, 190) : RGB(60, 255, 140));
        for (int d = -1; d <= 1; d++) blend(fb, x, ty + d, c, fade * (d == 0 ? 0.30f : 0.12f));
    }
    const float off = G.t * 60.f;
    const int base = (int)(off / S);
    const float frac = off - (float)base * S;
    for (int j = 0; (float)j * S < (float)xend + S; j++) {
        float x = (float)xend - ((float)j * S + frac);
        if (x < 6.f) break;
        float fade = clampf(x / 40.f, 0.f, 1.f);
        if (fade < 0.3f) continue;
        const int n = base - j;
        int ix = (int)x;
        if (kind == 1) {            /* petalas de sakura que giram */
            int y = (int)(trail_y(x) + sinf(x * 0.17f + (float)n) * 5.f);
            int ph = (int)(G.t * 6.f + (float)n) & 3;
            uint32_t c1 = RGB(255, 170, 200), c2 = RGB(255, 222, 234);
            blend(fb, ix, y, c2, fade); blend(fb, ix + 1, y, c1, fade);
            if (ph & 1) { blend(fb, ix, y + 1, c1, fade); blend(fb, ix + 1, y - 1, c1, fade); }
            else { blend(fb, ix - 1, y + 1, c1, fade); blend(fb, ix + 1, y + 1, c1, fade); }
            if (ph == 2) blend(fb, ix + 2, y, c2, fade * 0.8f);
        } else if (kind == 2) {     /* onigiri e dango se alternando */
            int y = (int)(trail_y(x) + sinf(x * 0.2f + G.t * 5.f) * 2.f);
            if ((n & 1) == 0) {
                static const char *OG[6] = { "...X...", "..XXX..", ".XXXXX.", ".XXXXX.", "XXXXXXX", "NNNNNNN" };
                for (int r = 0; r < 6; r++)
                    for (int k = 0; k < 7; k++)
                        if (OG[r][k] != '.') put(fb, ix - 3 + k, y - 3 + r, OG[r][k] == 'N' ? RGB(24, 40, 36) : RGB(255, 252, 244));
                put(fb, ix, y, RGB(40, 40, 40));
            } else {
                for (int k = -4; k <= 4; k++) put(fb, ix + k, y, RGB(170, 120, 70));
                const uint32_t DC[3] = { RGB(255, 150, 180), RGB(255, 250, 250), RGB(140, 205, 110) };
                for (int b = 0; b < 3; b++)
                    for (int yy = -1; yy <= 1; yy++)
                        for (int xx = -1; xx <= 1; xx++)
                            if (xx * xx + yy * yy <= 2) put(fb, ix - 3 + b * 3 + xx, y + yy, DC[b]);
            }
        } else {                    /* codigo: 0 e 1, as vezes um digito hex */
            uint32_t h = hash2(n, 9);
            char ch[2] = { "01"[h & 1u], 0 };
            if (((h >> 3) & 7u) == 0u) ch[0] = "0123456789ABCDEF"[(h >> 8) & 15u];
            int y = (int)trail_y(x) - 2 + (int)((h >> 12) % 5u) - 2;
            uint32_t col = lerp_c(RGB(0, 150, 90), RGB(170, 255, 200), (h >> 16 & 15u) / 15.f);
            draw_text(fb, ix - 1, y, 1, col, ch);
        }
    }
}

static void draw_trail(uint32_t *fb)
{
    if (mil_on()) { draw_trail_mil(fb); return; }
    if (G.trail >= 1 && G.trail <= 3) { draw_trail_cos(fb, G.trail); return; }
    const uint32_t *pal = ST->trail;
    const int xend = fox_x() + 12;

    switch (ST->trail_kind) {
    case TR_RIBBON: {
        const int BH = 2, NB = 6;
        for (int x = 0; x < xend; x++) {
            float top = trail_y((float)x) - (NB * BH) / 2.f;
            float fade = x / 50.f;
            if (fade > 1.f) fade = 1.f;
            float shimmer = 0.9f + 0.1f * sinf(x * 0.3f - G.t * 10.f);
            for (int b = 0; b < NB; b++)
                for (int d = 0; d < BH; d++)
                    blend(fb, x, (int)(top + b * BH + d), pal[b], fade * shimmer);
        }
        break;
    }
    case TR_FLAME: { /* chama que cintila e vai engrossando perto da raposa */
        static const int8_t idx[8] = { 4, 2, 1, 0, 0, 1, 2, 4 };
        for (int x = 0; x < xend; x++) {
            float taper = 0.35f + 0.65f * x / (float)xend;
            float fade = x / 40.f;
            if (fade > 1.f) fade = 1.f;
            float ty = trail_y((float)x);
            for (int b = 0; b < 8; b++) {
                int j = (int)(hash2(x / 2, (int)(G.t * 24) + b) & 1);
                float a = fade * ((b == 3 || b == 4) ? 1.f : taper);
                for (int d = 0; d < 2; d++)
                    blend(fb, x, (int)(ty - 8 + b * 2 + d) + j, pal[idx[b]], a);
            }
        }
        break;
    }
    case TR_TWIN: { /* duas fitas que se enroscam */
        for (int x = 0; x < xend; x++) {
            float amp = 5.f * fminf(1.f, (xend - x) / 30.f);
            float s = sinf((x + G.tp) * 0.14f) * amp;
            float fade = fminf(1.f, x / 50.f);
            float ty = trail_y((float)x);
            for (int r = 0; r < 2; r++) {
                float cy = ty + (r ? -s : s);
                for (int b = 0; b < 3; b++)
                    for (int d = 0; d < 2; d++)
                        blend(fb, x, (int)(cy - 3 + b * 2 + d), pal[r * 3 + b], fade * 0.95f);
            }
        }
        break;
    }
    case TR_BEADS: { /* orbes de fogo-fantasma */
        for (int x = 0; x < xend; x++)
            blend(fb, x, (int)trail_y((float)x), pal[2], 0.3f * fminf(1.f, x / 60.f));
        float scroll = fmodf(G.tp, 14.f);
        for (int j = 0;; j++) {
            float xs = xend - scroll - j * 14.f;
            if (xs < 0.f) break;
            float ys = trail_y(xs);
            float fade = fminf(1.f, xs / 60.f);
            uint32_t c = pal[j % 6];
            for (int dy = -2; dy <= 2; dy++)
                for (int dx = -2; dx <= 2; dx++)
                    if (dx * dx + dy * dy <= 5)
                        blend(fb, (int)xs + dx, (int)ys + dy, c, fade * (dx == 0 && dy == 0 ? 1.f : 0.8f));
            blend(fb, (int)xs, (int)ys, RGB(255, 255, 255), fade);
        }
        break;
    }
    case TR_PETALS: { /* chuva de pétalas de sakura que balançam */
        for (int x = 0; x < xend; x++)
            blend(fb, x, (int)trail_y((float)x), pal[3], 0.3f * fminf(1.f, x / 40.f));
        const float sp = 2.5f;
        const int f = (int)(G.tp / sp);
        const float scroll = G.tp - f * sp;
        for (int j = 0;; j++) {
            float xs = xend - scroll - j * sp;
            if (xs < 0.f) break;
            int id = j - f;
            uint32_t h = hash2(id, 17);
            float fade = fminf(1.f, xs / 40.f);
            float spread = 4.f + 9.f * (1.f - xs / (float)xend);
            float off = ((float)(h % 2001u) / 1000.f - 1.f) * spread;
            float ys = trail_y(xs) + off + sinf(G.t * 5.f + id * 1.7f) * 2.f;
            float xx = xs + sinf(G.t * 3.f + id) * 1.5f;
            uint32_t c = pal[(h >> 8) % 6u];
            int ix = (int)xx, iy = (int)ys;
            blend(fb, ix, iy, c, fade);
            if ((h >> 16) & 1u) { blend(fb, ix + 1, iy, c, fade); blend(fb, ix, iy + 1, c, fade); blend(fb, ix + 1, iy - 1, c, fade * 0.7f); }
            else                { blend(fb, ix + 1, iy + 1, c, fade); blend(fb, ix, iy + 1, c, fade); blend(fb, ix - 1, iy, c, fade * 0.7f); }
        }
        break;
    }
    case TR_AURORA: { /* cortina de aurora com poeira de estrelas */
        for (int x = 0; x < xend; x++) {
            float fade = fminf(1.f, x / 40.f);
            float ty = trail_y((float)x) + 3.f * sinf(x * 0.05f + G.t * 1.3f);
            float hue = (0.5f + 0.5f * sinf(x * 0.035f + G.tp * 0.01f)) * 4.99f;
            for (int dy = -9; dy <= 9; dy++) {
                float k = 1.f - fabsf((float)dy) / 9.5f;
                float a = sqrtf(k) * fade * (0.6f + 0.4f * sinf(x * 0.45f + G.tp * 0.12f + dy * 0.15f));
                float hh = clampf(hue + dy * 0.05f, 0.f, 4.99f);
                int i0 = (int)hh;
                uint32_t c = lerp_c(pal[i0], pal[i0 + 1], hh - i0);
                blend(fb, x, (int)(ty + dy), c, a);
            }
            uint32_t u = hash2(x + (int)G.tp, 91);
            if (u % 47u == 0) {
                int dy = (int)((u >> 8) % 27u) - 13;
                float tw = 0.5f + 0.5f * sinf(G.t * 8.f + (float)(u & 255u));
                int sx = x, sy = (int)ty + dy;
                blend(fb, sx, sy, RGB(255, 255, 255), fade * tw);
                blend(fb, sx - 1, sy, RGB(255, 255, 255), fade * tw * 0.4f);
                blend(fb, sx + 1, sy, RGB(255, 255, 255), fade * tw * 0.4f);
                blend(fb, sx, sy - 1, RGB(255, 255, 255), fade * tw * 0.4f);
                blend(fb, sx, sy + 1, RGB(255, 255, 255), fade * tw * 0.4f);
            }
        }
        break;
    }
    case TR_STRIPES: { /* listras synthwave tracejadas, com linhas de varredura */
        const int NB = 6;
        for (int x = 0; x < xend; x++) {
            float fade = fminf(1.f, x / 50.f);
            float ty = trail_y((float)x);
            for (int b = 0; b < NB; b++) {
                if (((x + (int)G.tp + b * 7) % 30) >= 22) continue;
                for (int d = 0; d < 2; d++)
                    blend(fb, x, (int)(ty - 9.f + b * 3 + d), pal[b], fade * 0.95f);
            }
        }
        break;
    }
    case TR_SHIDE: { /* fita de papel shide em ziguezague, vermelha e branca */
        const float amp = 5.5f;
        for (int x = 0; x < xend; x++) {
            float fade = fminf(1.f, x / 50.f);
            float ty = trail_y((float)x);
            int ya = 0, yb = 0;
            for (int q = 0; q < 2; q++) {
                int xi = x + q + (int)G.tp;
                int seg = xi / 6;
                float ph = (xi % 6) / 5.f;
                float y = ty + (((seg & 1) ? ph : 1.f - ph) * 2.f - 1.f) * amp;
                if (q == 0) ya = (int)y; else yb = (int)y;
            }
            int lo = ya < yb ? ya : yb, hi = ya < yb ? yb : ya;
            int seg0 = (x + (int)G.tp) / 6;
            uint32_t c = (seg0 & 1) ? pal[1] : pal[0];
            for (int yy = lo - 1; yy <= hi + 3; yy++)
                blend(fb, x, yy, yy >= hi + 3 ? pal[2] : c, fade);
        }
        break;
    }
    }
}

static void draw_sparks(uint32_t *fb)
{
    for (int i = 0; i < NSPARK; i++) {
        Spark *p = &G.sp[i];
        if (p->life <= 0.f) continue;
        float f = p->life / p->maxlife;
        int x = (int)p->x, y = (int)p->y;
        uint32_t c = ST->trail[0];
        c = lerp_c(c, RGB(255, 255, 255), 0.6f);
        blend(fb, x, y, c, f + 0.2f);
        if (f > 0.5f) {
            blend(fb, x - 1, y, c, f);
            blend(fb, x + 1, y, c, f);
            blend(fb, x, y - 1, c, f);
            blend(fb, x, y + 1, c, f);
        }
    }
}

static void draw_ring(uint32_t *fb, float cx, float cy, float rx, float ry, uint32_t c, float al)
{
    int n = (int)(6.2832f * (rx > ry ? rx : ry) * 1.2f) + 8;
    for (int i = 0; i < n; i++) {
        float a = 6.2832f * (float)i / (float)n;
        blend(fb, (int)lroundf(cx + cosf(a) * rx), (int)lroundf(cy + sinf(a) * ry), c, al);
    }
}

/* ícones 7x7 dos itens: X cor do item, o versão clara, W branco, R vermelho, B azul */
static const char *PU_IMG[5][7] = {
    { "XXXXXXX", "XoooooX", "XoooooX", "XoooooX", ".XoooX.", "..XoX..", "...X..." },    /* escudo */
    { "WW...WW", "RR...RR", "RR...RR", "RR...RR", "RRR.RRR", ".RRRRR.", "..RRR.." },    /* ímã */
    { 0 },                                                                              /* x2 (texto) */
    { "XXXXXXX", ".XoooX.", "..XoX..", "...o...", "..XoX..", ".XoooX.", "XXXXXXX" },    /* ampulheta */
    { "...X...", "..XX...", ".XXoX..", ".XooXX.", "XXooXX.", "XoooXX.", ".XXXX.." },    /* fogo-fátuo */
};

static void draw_pu_icon(uint32_t *fb, int x, int y, int kind, float pulse)
{
    const uint32_t col = PU_COL[kind - K_SHIELD];
    const uint32_t lt = lerp_c(col, RGB(255, 255, 255), 0.55f);
    for (int j = 0; j < 9; j++)
        for (int i = 0; i < 9; i++) {
            if ((i == 0 || i == 8) && (j == 0 || j == 8)) continue;
            int edge = (i == 0 || i == 8 || j == 0 || j == 8);
            if (edge) blend(fb, x + i, y + j, col, 0.55f + 0.4f * pulse);
            else blend(fb, x + i, y + j, RGB(10, 8, 30), 0.78f);
        }
    if (kind == K_X2) { draw_text(fb, x + 1, y + 2, 1, col, "X2"); return; }
    for (int j = 0; j < 7; j++)
        for (int i = 0; i < 7; i++) {
            char ch = PU_IMG[kind - K_SHIELD][j][i];
            if (ch == 'X') put(fb, x + 1 + i, y + 1 + j, col);
            else if (ch == 'o') put(fb, x + 1 + i, y + 1 + j, lt);
            else if (ch == 'W') put(fb, x + 1 + i, y + 1 + j, RGB(255, 255, 255));
            else if (ch == 'R') put(fb, x + 1 + i, y + 1 + j, RGB(255, 90, 110));
            else if (ch == 'B') put(fb, x + 1 + i, y + 1 + j, RGB(120, 170, 255));
        }
}

static void draw_item(uint32_t *fb, const Obj *o)
{
    float pulse = 0.5f + 0.5f * sinf(G.t * 6.f + o->ph);
    float bob = sinf(G.t * 4.f + o->ph) * 1.2f;
    int x = (int)o->x, y = (int)(o->y + bob);
    draw_ring(fb, (float)x, (float)y, 7.f + pulse * 1.5f, 7.f + pulse * 1.5f, PU_COL[o->kind - K_SHIELD], 0.35f);
    draw_pu_icon(fb, x - 4, y - 4, o->kind, pulse);
}

/* auras dos itens ativos, desenhadas atrás da raposa */
static void draw_auras(uint32_t *fb, int fx, int fy)
{
    const float cx = (float)fx + 18.f, cy = (float)fy + 12.f;
    if (G.mg_t > 0.f) {
        for (int k = 0; k < 2; k++) {
            float ph = fmodf(G.t * 1.6f + k * 0.5f, 1.f);
            float r = 8.f + ph * 44.f;
            draw_ring(fb, cx, cy, r, r * 0.75f, PU_COL[1], (1.f - ph) * 0.55f);
        }
    }
    if (G.x2_t > 0.f) {
        for (int k = 0; k < 4; k++) {
            float a = G.t * 3.f + k * 1.5708f;
            int x = (int)(cx + cosf(a) * 24.f), y = (int)(cy + sinf(a) * 16.f);
            float tw = 0.5f + 0.5f * sinf(G.t * 14.f + k * 1.7f);
            put(fb, x, y, RGB(255, 236, 140));
            blend(fb, x - 1, y, PU_COL[2], tw); blend(fb, x + 1, y, PU_COL[2], tw);
            blend(fb, x, y - 1, PU_COL[2], tw); blend(fb, x, y + 1, PU_COL[2], tw);
        }
    }
}

static void draw_shield(uint32_t *fb, int fx, int fy)
{
    if (G.sh_t <= 0.f) return;
    float al = 0.5f + 0.2f * sinf(G.t * 8.f);
    if (G.sh_t < 3.f && ((int)(G.t * 10.f) & 1)) al *= 0.3f;   /* pisca antes de acabar */
    const float cx = (float)fx + 18.f, cy = (float)fy + 12.f;
    draw_ring(fb, cx, cy, 26.f, 17.f, PU_COL[0], al);
    draw_ring(fb, cx, cy, 25.f, 16.f, PU_COL[0], al * 0.4f);
    /* brilhinho que gira na bolha */
    float a = G.t * 2.f;
    blend(fb, (int)(cx + cosf(a) * 26.f), (int)(cy + sinf(a) * 17.f), RGB(255, 255, 255), 0.9f);
}

static void draw_fox(uint32_t *fb)
{
    int fx = FOX_X, fy;
    float vy = 0.f, sp = 0.25f;
    if (G.gs) {
        fx = (int)G.gx;
        fy = (int)G.gy;
        vy = G.gvy;
        sp = clampf((G.vis - 1.f) / 1.4f, 0.f, 1.f);
    } else {
        fy = (int)(trail_y(FOX_X + 10) - 15.f);
    }
    draw_auras(fb, fx, fy);

    const int blinking = (G.inv > 0.f && ((int)(G.t * 18.f) & 1));   /* pisca ao levar dano */
    if (!blinking) {
        FoxPose p;
        p.t = G.t; p.speed = sp; p.vy = vy;
        p.mood = G.hurt > 0.f ? 2 : (G.scare > 0.f ? 3 : ((G.happy > 0.f || (!G.gs && fmodf(G.t, 11.f) < 1.4f)) ? 1 : 0));
        p.crown = mil_on();
        p.visor = (G.skin == 2);
        p.flat = G.scare > 0.f ? 1.f : (G.storm_t > 0.f ? 0.45f : 0.f);
        int cyc = (int)(G.t / 3.1f);
        float bt = G.t - (float)cyc * 3.1f;
        p.blink = (bt < 0.11f && (hash2(cyc, 3) % 4u) != 0) || (bt > 0.25f && bt < 0.36f && (hash2(cyc, 5) % 3u) == 0);
        static uint8_t cv[CH][CW];
        body_anim(ST, G.t);
        if (G.skin == 3) {        /* Game Boy: o corpo tambem vira 4 tons de verde */
            static const uint32_t GB[4] = { RGB(15, 56, 15), RGB(48, 98, 48), RGB(139, 172, 15), RGB(196, 222, 90) };
            for (int i = 0; i < 5; i++) {
                uint32_t c = foxpal[C_B1 + i];
                int lum = (int)(((c >> 16) & 255) * 30 + ((c >> 8) & 255) * 59 + (c & 255) * 11) / 100;
                foxpal[C_B1 + i] = GB[lum < 60 ? 0 : (lum < 120 ? 1 : (lum < 190 ? 2 : 3))];
            }
        }
        compose_fox(cv, &p);
        for (int y = 0; y < CH; y++)
            for (int x = 0; x < CW; x++) {
                uint8_t c = cv[y][x];
                if (c) put(fb, fx - CX0 + x, fy - CY0 + y, foxpal[c]);
            }
    }
    draw_shield(fb, fx, fy);

    if (G.bark_t > 0.f && !G.gs) {      /* balão do latido */
        const char *kk = tr(T_BARK);
        int w = text_w(kk, 1) + 6, bx = fx + 28, by = fy - 16;
        if (by < 2) by = 2;
        float a = clampf(G.bark_t * 3.f, 0.f, 1.f);
        for (int y = by; y < by + 11; y++)
            for (int x = bx; x < bx + w; x++) blend(fb, x, y, RGB(255, 255, 255), 0.92f * a);
        for (int x = bx + 3; x < bx + 8; x++) blend(fb, x, by + 11, RGB(255, 255, 255), 0.92f * a);
        if (a > 0.5f) draw_text(fb, bx + 3, by + 3, 1, RGB(210, 80, 30), kk);
    }
}

/* vagalumes amigos (fogo-fátuo) que seguem a raposa */
static void draw_wisps(uint32_t *fb)
{
    const uint32_t c = lerp_c(ST->trail[1], RGB(255, 255, 255), 0.5f);
    for (int i = 0; i < NWISP; i++) {
        const Wisp *w = &G.wi[i];
        float a = 0.6f + 0.4f * sinf(G.t * 9.f + i * 2.f);
        int x = (int)w->x, y = (int)w->y;
        blend(fb, x - 1, y, c, 0.5f * a); blend(fb, x + 1, y, c, 0.5f * a);
        blend(fb, x, y - 1, c, 0.5f * a); blend(fb, x, y + 1, c, 0.5f * a);
        blend(fb, x - 1, y - 1, c, 0.2f * a); blend(fb, x + 1, y + 1, c, 0.2f * a);
        blend(fb, x + 1, y - 1, c, 0.2f * a); blend(fb, x - 1, y + 1, c, 0.2f * a);
        put(fb, x, y, RGB(255, 255, 255));
    }
}

static void draw_fx(uint32_t *fb)
{
    for (int i = 0; i < NFX; i++) {
        const Fx *p = &G.fx[i];
        if (p->life <= 0.f) continue;
        float f = p->life / p->maxlife;
        int x = (int)p->x, y = (int)p->y;
        put(fb, x, y, lerp_c(p->c, RGB(255, 255, 255), f * 0.5f));
        if (f > 0.55f) { blend(fb, x + 1, y, p->c, 0.6f); blend(fb, x - 1, y, p->c, 0.6f); blend(fb, x, y + 1, p->c, 0.6f); blend(fb, x, y - 1, p->c, 0.6f); }
    }
}

/* fundo com vida: planeta passando e estrela cadente */
static void draw_life_back(uint32_t *fb)
{
    static const uint32_t PL[3][2] = {
        { RGB(190, 150, 255), RGB(60, 40, 110) }, { RGB(255, 180, 140), RGB(110, 50, 60) }, { RGB(140, 230, 230), RGB(30, 80, 100) } };
    const float r = G.planet.r;
    const int cx = (int)G.planet.x, cy = (int)G.planet.y, ri = (int)r;
    for (int dy = -ri; dy <= ri; dy++)
        for (int dx = -ri; dx <= ri; dx++) {
            if ((float)(dx * dx + dy * dy) > r * r) continue;
            float lit = clampf(0.55f - ((float)dx * 0.55f + (float)dy * 0.6f) / (r * 1.7f), 0.f, 1.f);
            blend(fb, cx + dx, cy + dy, lerp_c(PL[G.planet.pal][1], PL[G.planet.pal][0], lit), 0.85f);
        }
    if (G.planet.ring) {
        for (int i = 0; i < 90; i++) {
            float a = 6.2832f * (float)i / 90.f;
            float rx = cosf(a) * r * 1.9f, ry = sinf(a) * r * 0.45f - rx * 0.15f;
            if (sinf(a) < 0.f && rx * rx + ry * ry < r * r) continue;   /* a metade de trás some atrás do planeta */
            blend(fb, cx + (int)rx, cy + (int)ry, PL[G.planet.pal][0], 0.7f);
        }
    }
    if (G.shoot.on) {
        float vl = sqrtf(G.shoot.vx * G.shoot.vx + G.shoot.vy * G.shoot.vy);
        float ux = G.shoot.vx / vl, uy = G.shoot.vy / vl;
        float al = clampf(G.shoot.life * 1.5f, 0.f, 1.f);
        for (int i = 0; i < 18; i++) {
            float k = 1.f - (float)i / 18.f;
            blend(fb, (int)(G.shoot.x - ux * i), (int)(G.shoot.y - uy * i), lerp_c(ST->trail[1], RGB(255, 255, 255), k), k * al);
        }
        put(fb, (int)G.shoot.x, (int)G.shoot.y, RGB(255, 255, 255));
    }
}

static void draw_speed_lines(uint32_t *fb)
{
    if (G.gs != GS_PLAY || G.vis <= 1.12f) return;
    float a = clampf((G.vis - 1.1f) * 0.25f, 0.f, 0.35f);
    for (int i = 0; i < NSL; i++) {
        const SLine *l = &G.sl[i];
        for (int k = 0; k < (int)l->len; k++)
            blend(fb, (int)l->x + k, (int)l->y, RGB(220, 215, 255), a * (1.f - (float)k / l->len));
    }
}

static void draw_hud(uint32_t *fb)
{
    char buf[48];
    int total = (int)G.t;
    snprintf(buf, sizeof buf, "%02d:%02d:%02d", total / 3600, (total / 60) % 60, total % 60);
    draw_text_shadow(fb, 6, 5, 1, RGB(200, 190, 255), tr(T_FLIGHT));
    draw_text_shadow(fb, 6, 12, 2, RGB(255, 255, 255), buf);

    int cl = (int)(G.t * 1.37f);
    snprintf(buf, sizeof buf, tr(T_LY), cl / 100, cl % 100);
    draw_text_shadow(fb, KF_W - 6 - text_w(buf, 1), 5, 1, RGB(200, 190, 255), buf);
    draw_text_shadow(fb, KF_W - 6 - text_w(style_name(G.style), 1), 12, 1, ST->trail[2], style_name(G.style));

    char hbuf[96];
    const char *hint = tr(T_HINT_WALK_TOUCH);
    if (g_kind != KF_IN_TOUCH) {
        snprintf(hbuf, sizeof hbuf, tr(T_HINT_WALK), ctl(CT_CONFIRM), ctl(CT_PAUSE), ctl(CT_CREDITS), ctl(CT_BACK));
        hint = hbuf;
    }
    draw_text_shadow(fb, (KF_W - text_w(hint, 1)) / 2, KF_H - 9, 1, RGB(160, 150, 210), hint);

    if (G.banner > 0.f) {
        snprintf(buf, sizeof buf, tr(T_STYLE_B), style_name(G.style));
        draw_text_center(fb, 26, 2, ST->trail[1], buf);
        snprintf(buf, sizeof buf, tr(T_STYLE_N), G.style + 1, NSTYLES);
        draw_text_center(fb, 40, 1, RGB(220, 215, 255), buf);
    }
    if (G.paused) draw_text_center(fb, 56, 2, RGB(255, 255, 255), tr(T_PAUSE));
}

static void draw_hof(uint32_t *fb);
static void draw_menu(uint32_t *fb);

static void draw_credits(uint32_t *fb)
{
    if (G.hof == 1) { draw_hof(fb); return; }
    if (G.hof == 2) { draw_menu(fb); return; }
    const int x0 = 20, y0 = 20, x1 = 220, y1 = 115;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) blend(fb, x, y, RGB(10, 8, 30), 0.85f);
    for (int x = x0; x < x1; x++) { put(fb, x, y0, RGB(150, 110, 255)); put(fb, x, y1 - 1, RGB(150, 110, 255)); }
    for (int y = y0; y < y1; y++) { put(fb, x0, y, RGB(150, 110, 255)); put(fb, x1 - 1, y, RGB(150, 110, 255)); }

    char cb[64];
    draw_text_center(fb, 26, 2, RGB(255, 190, 90), "KON-KON KITSUNE");
    draw_text_center(fb, 44, 1, RGB(200, 190, 255), tr(T_CR_1));
    draw_text_center(fb, 53, 2, RGB(255, 255, 255), "MR.KITSUNE9");
    draw_text_center(fb, 72, 1, RGB(200, 190, 255), tr(T_CR_2));
    draw_text_center(fb, 81, 1, RGB(200, 190, 255), tr(T_CR_3));
    snprintf(cb, sizeof cb, tr(T_CR_LANG), ctl(CT_LANG));
    draw_text_center(fb, 90, 1, RGB(255, 226, 110), cb);
    snprintf(cb, sizeof cb, tr(T_CR_HOF), ctl(CT_LR));
    draw_text_center(fb, 98, 1, RGB(255, 205, 60), cb);
    snprintf(cb, sizeof cb, tr(T_CR_CLOSE), ctl(CT_CREDITS));
    draw_text_center(fb, 106, 1, RGB(140, 130, 190), cb);
}

/* ------------------------------------------------------------------ */
/* Minigame: desenho                                                  */
/* ------------------------------------------------------------------ */
static void draw_heart(uint32_t *fb, int x, int y, uint32_t c)
{
    static const char *H[5] = { ".XX.XX.", "XXXXXXX", ".XXXXX.", "..XXX..", "...X..." };
    for (int r = 0; r < 5; r++)
        for (int k = 0; k < 7; k++)
            if (H[r][k] == 'X') put(fb, x + k, y + r, c);
}

static void draw_asteroid(uint32_t *fb, int cx, int cy, int r, float ph)
{
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > r * r + 1) continue;
            if (d2 > (r - 1) * (r - 1) + 1) { put(fb, cx + dx, cy + dy, RGB(44, 36, 54)); continue; }
            float lit = clampf(0.5f - (float)(dx + dy) / (float)(2 * r + 1), 0.f, 1.f);
            put(fb, cx + dx, cy + dy, lerp_c(RGB(78, 66, 86), RGB(184, 166, 176), lit));
        }
    if (r >= 5) {   /* crateras */
        int ax = cx + (int)(cosf(ph) * (float)r * 0.4f), ay = cy + (int)(sinf(ph) * (float)r * 0.4f);
        put(fb, ax, ay, RGB(52, 44, 62)); put(fb, ax + 1, ay, RGB(52, 44, 62));
        put(fb, cx - (ax - cx), cy - (ay - cy) + 1, RGB(60, 50, 70));
    }
}

static void draw_star_orb(uint32_t *fb, int x, int y, float ph)
{
    float p = 0.5f + 0.5f * sinf(G.t * 8.f + ph);
    const uint32_t c = RGB(255, 226, 110);
    put(fb, x, y, RGB(255, 255, 240));
    put(fb, x - 1, y, c); put(fb, x + 1, y, c); put(fb, x, y - 1, c); put(fb, x, y + 1, c);
    blend(fb, x - 2, y, c, 0.4f + 0.6f * p); blend(fb, x + 2, y, c, 0.4f + 0.6f * p);
    blend(fb, x, y - 2, c, 0.4f + 0.6f * p); blend(fb, x, y + 2, c, 0.4f + 0.6f * p);
    blend(fb, x - 1, y - 1, c, 0.3f * p); blend(fb, x + 1, y - 1, c, 0.3f * p);
    blend(fb, x - 1, y + 1, c, 0.3f * p); blend(fb, x + 1, y + 1, c, 0.3f * p);
}

static void draw_comet(uint32_t *fb, int x, int y)
{
    const uint32_t c = lerp_c(ST->trail[1], RGB(255, 255, 255), 0.4f);
    for (int i = 1; i < 26; i++) {
        float a = 0.9f * (1.f - i / 26.f);
        blend(fb, x + i, y, c, a);
        if (i < 16) { blend(fb, x + i, y - 1, c, a * 0.45f); blend(fb, x + i, y + 1, c, a * 0.45f); }
    }
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
            put(fb, x + dx, y + dy, (dx != 0 && dy != 0) ? c : RGB(255, 255, 255));
}

static void draw_ufo(uint32_t *fb, int x, int y)
{
    static const char *U[7] = { "...XXXX...", "..XCCCCX..", ".XXXXXXXX.", "XXXXXXXXXX", "XDXDXDXDXD", ".XXXXXXXX.", "..L....L.." };
    const int ph = (int)(G.t * 8.f) & 3;
    for (int r = 0; r < 7; r++)
        for (int k = 0; k < 10; k++) {
            char ch = U[r][k];
            if (ch == '.') continue;
            uint32_t c = ch == 'X' ? RGB(150, 160, 190) : (ch == 'C' ? RGB(120, 230, 255) : (ch == 'L' ? RGB(255, 226, 110) : (((k >> 1) + ph) & 3) == 0 ? RGB(255, 90, 140) : RGB(70, 76, 110)));
            put(fb, x - 5 + k, y - 3 + r, c);
        }
}

static void draw_gold(uint32_t *fb, int x, int y, float ph)
{
    static const char *S[7] = { "...X...", "...X...", "XXXXXXX", ".XXXXX.", "..XXX..", ".XX.XX.", ".X...X." };
    const float p = 0.5f + 0.5f * sinf(G.t * 9.f + ph);
    for (int r = 0; r < 7; r++)
        for (int k = 0; k < 7; k++)
            if (S[r][k] == 'X') put(fb, x - 3 + k, y - 3 + r, lerp_c(RGB(255, 190, 40), RGB(255, 250, 190), p));
    blend(fb, x - 5, y, RGB(255, 226, 110), 0.5f * p); blend(fb, x + 5, y, RGB(255, 226, 110), 0.5f * p);
    blend(fb, x, y - 5, RGB(255, 226, 110), 0.5f * p); blend(fb, x, y + 5, RGB(255, 226, 110), 0.5f * p);
}

static void draw_objects(uint32_t *fb)
{
    for (int i = 0; i < NOBJ; i++) {
        const Obj *o = &G.ob[i];
        if (!o->on) continue;
        int x = (int)o->x, y = (int)o->y;
        switch (o->kind) {
        case 0: draw_asteroid(fb, x, y, (int)(o->r + 0.5f), o->ph); break;
        case 1: draw_star_orb(fb, x, y, o->ph); break;
        case 2: draw_heart(fb, x - 3, y - 2, RGB(255, 96, 140)); break;
        case 3: draw_comet(fb, x, y); break;
        case K_UFO: draw_ufo(fb, x, y); break;
        case K_GOLD: draw_gold(fb, x, y, o->ph); break;
        default: draw_item(fb, o); break;
        }
    }
}

static void draw_pops(uint32_t *fb)
{
    for (int i = 0; i < NPOP; i++) {
        const Pop *p = &G.pop[i];
        if (p->t <= 0.f) continue;
        float rad = (0.35f - p->t) * 60.f + 2.f;
        for (int k = 0; k < 8; k++) {
            float a = (float)k * 0.7854f;
            blend(fb, (int)(p->x + cosf(a) * rad), (int)(p->y + sinf(a) * rad), RGB(255, 236, 140), p->t / 0.35f + 0.2f);
        }
    }
}

static void apply_shake(uint32_t *fb)
{
    if (G.shake <= 0.f) return;
    static uint32_t tmp[KF_W * KF_H];
    memcpy(tmp, fb, sizeof tmp);
    int amp = 1 + (int)(G.shake * 6.f);
    int ox = (int)(hash2((int)(G.t * 60.f), 7) % (uint32_t)(2 * amp + 1)) - amp;
    int oy = (int)(hash2((int)(G.t * 60.f), 9) % (uint32_t)(2 * amp + 1)) - amp;
    for (int y = 0; y < KF_H; y++)
        for (int x = 0; x < KF_W; x++) {
            int sx = x - ox, sy = y - oy;
            fb[y * KF_W + x] = (sx >= 0 && sy >= 0 && sx < KF_W && sy < KF_H) ? tmp[sy * KF_W + sx] : RGB(0, 0, 0);
        }
}

static void panel(uint32_t *fb, int x0, int y0, int x1, int y1)
{
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) blend(fb, x, y, RGB(10, 8, 30), 0.85f);
    for (int x = x0; x < x1; x++) { put(fb, x, y0, RGB(150, 110, 255)); put(fb, x, y1 - 1, RGB(150, 110, 255)); }
    for (int y = y0; y < y1; y++) { put(fb, x0, y, RGB(150, 110, 255)); put(fb, x1 - 1, y, RGB(150, 110, 255)); }
}

static void draw_game_hud(uint32_t *fb)
{
    char buf[64];
    const uint32_t dim = RGB(200, 190, 255), faint = RGB(140, 130, 190);

    if (G.gs == GS_PLAY || G.gs == GS_OVER) {
        snprintf(buf, sizeof buf, "%05d", game_score());
        draw_text_shadow(fb, 6, 5, 1, dim, tr(T_PTS));
        draw_text_shadow(fb, 6, 12, 2, RGB(255, 255, 255), buf);
        snprintf(buf, sizeof buf, tr(T_LVL), G.level);
        draw_text_shadow(fb, (KF_W - text_w(buf, 1)) / 2, 5, 1, dim, buf);
        for (int i = 0; i < G.lives && i < 5; i++) draw_heart(fb, KF_W - 13 - i * 9, 5, RGB(255, 96, 140));
        snprintf(buf, sizeof buf, tr(T_STARS), G.orbs);
        draw_text_shadow(fb, KF_W - 6 - text_w(buf, 1), 14, 1, RGB(255, 226, 110), buf);
        if (G.gs == GS_PLAY) {
            /* medidor de velocidade */
            float f = game_factor();
            snprintf(buf, sizeof buf, tr(T_SPEED), (int)f, ((int)(f * 10.f)) % 10);
            draw_text_shadow(fb, 6, 23, 1, dim, buf);
            float fill = clampf((f - 1.f) / (DF.cap - 1.f), 0.f, 1.f);
            const uint32_t bc = lerp_c(RGB(110, 255, 170), RGB(255, 90, 90), fill);
            for (int x = 0; x < 60; x++) {
                put(fb, 6 + x, 30, RGB(40, 34, 80)); put(fb, 6 + x, 31, RGB(40, 34, 80));
                if ((float)x < 60.f * fill + 1.f) { put(fb, 6 + x, 30, bc); put(fb, 6 + x, 31, bc); }
            }
            /* itens ativos, com a barrinha do tempo que falta */
            const float tl[4] = { G.sh_t, G.mg_t, G.x2_t, G.sl_t };
            const float mx[4] = { 20.f, 9.f, 10.f, 5.f };
            const int kd[4] = { K_SHIELD, K_MAGNET, K_X2, K_SLOW };
            int slot = 0;
            for (int i = 0; i < 4; i++) {
                if (tl[i] <= 0.f) continue;
                int x = 6 + slot * 12, y = KF_H - 24;
                draw_pu_icon(fb, x, y, kd[i], 0.5f + 0.5f * sinf(G.t * 6.f));
                int w = (int)(9.f * clampf(tl[i] / mx[i], 0.f, 1.f));
                for (int k = 0; k < 9; k++) { put(fb, x + k, y + 10, RGB(40, 34, 80)); if (k < w) put(fb, x + k, y + 10, PU_COL[kd[i] - K_SHIELD]); }
                slot++;
            }
        }
    }
    if (G.gs == GS_PLAY) {
        char hbuf[96];
        const char *hint = tr(T_HINT_PLAY_TOUCH);
        if (g_kind != KF_IN_TOUCH) {
            snprintf(hbuf, sizeof hbuf, tr(T_HINT_PLAY), move_name(), ctl(CT_PAUSE), ctl(CT_BACK));
            hint = hbuf;
        }
        draw_text_shadow(fb, (KF_W - text_w(hint, 1)) / 2, KF_H - 9, 1, faint, hint);
        if (G.lvl_banner > 0.f) {
            snprintf(buf, sizeof buf, tr(T_LVL), G.level);
            draw_text_center(fb, 44, 2, ST->trail[1], buf);
        }
        if (G.shower_t > 5.4f && ((int)(G.t * 6.f) & 1))      /* aviso da chuva de meteoros */
            draw_text_center(fb, 60, 2, RGB(255, 120, 100), tr(T_SHOWER));
        if (G.combo >= 3) {
            snprintf(buf, sizeof buf, tr(T_COMBO), G.combo);
            draw_text_shadow(fb, (KF_W - text_w(buf, 1)) / 2, 14, 1, lerp_c(RGB(255, 226, 110), RGB(255, 120, 200), 0.5f + 0.5f * sinf(G.t * 10.f)), buf);
        }
    }
    if (G.banner > 0.f) {
        snprintf(buf, sizeof buf, tr(T_STYLE_B), style_name(G.style));
        draw_text_center(fb, 26, 1, ST->trail[1], buf);
    }

    if (G.gs == GS_TITLE) {
        char b2[96];
        panel(fb, 28, 16, 212, 124);
        draw_text_center(fb, 22, 2, RGB(255, 190, 90), tr(T_GAME_TITLE));
        draw_text_center(fb, 41, 1, dim, tr(T_G1));
        draw_text_center(fb, 51, 1, RGB(255, 255, 255), tr(T_G2));
        snprintf(buf, sizeof buf, tr(T_G3), DF.lives);
        draw_text_center(fb, 59, 1, RGB(255, 255, 255), buf);
        draw_text_center(fb, 69, 1, dim, tr(g_kind == KF_IN_TOUCH ? T_MOVE_TOUCH : (g_kind == KF_IN_KEYS ? T_MOVE_KEYS : T_MOVE_PAD)));
        draw_text_center(fb, 77, 1, dim, tr(T_HEART));
        draw_text_center(fb, 85, 1, dim, tr(T_ITEMS));
        snprintf(buf, sizeof buf, "< %s >", diff_name(G.dif));
        draw_text_center(fb, 94, 1, DF.col, buf);
        snprintf(b2, sizeof b2, tr(T_DIF_HINT), ctl(CT_LR));
        draw_text_center(fb, 101, 1, faint, b2);
        if (G.bests[G.dif] > 0) {
            snprintf(buf, sizeof buf, tr(T_BEST), G.bests[G.dif]);
            draw_text_center(fb, 108, 1, RGB(255, 226, 110), buf);
        }
        if (g_kind == KF_IN_TOUCH) snprintf(b2, sizeof b2, "%s", tr(T_START_TOUCH));
        else snprintf(b2, sizeof b2, tr(T_START), ctl(CT_CONFIRM), ctl(CT_BACK));
        draw_text_center(fb, 115, 1, (((int)(G.t * 2.f)) & 1) ? RGB(255, 255, 255) : RGB(255, 190, 90), b2);
    }
    if (G.gs == GS_OVER) {
        panel(fb, 40, 24, 200, 114);
        draw_text_center(fb, 31, 3, RGB(255, 110, 120), tr(T_OVER));
        snprintf(buf, sizeof buf, tr(T_SCORE), game_score());
        draw_text_center(fb, 54, 2, RGB(255, 255, 255), buf);
        if (G.newbest) {
            draw_text_center(fb, 72, 1, RGB(255, 226, 110), tr(T_NEWBEST));
        } else {
            snprintf(buf, sizeof buf, tr(T_BEST), G.bests[G.dif]);
            draw_text_center(fb, 72, 1, dim, buf);
        }
        snprintf(buf, sizeof buf, "< %s >  %s", diff_name(G.dif), ctl(CT_LR));
        draw_text_center(fb, 82, 1, DF.col, buf);
        if (g_kind == KF_IN_TOUCH) {
            draw_text_center(fb, 94, 1, RGB(255, 255, 255), tr(T_AGAIN_TOUCH));
        } else {
            snprintf(buf, sizeof buf, tr(T_AGAIN), ctl(CT_CONFIRM));
            draw_text_center(fb, 94, 1, RGB(255, 255, 255), buf);
            snprintf(buf, sizeof buf, tr(T_BACKTXT), ctl(CT_BACK));
            draw_text_center(fb, 104, 1, faint, buf);
        }
    }
    if (G.paused) draw_text_center(fb, 56, 2, RGB(255, 255, 255), tr(T_PAUSE));
}

/* tempestade: escurece, chuva diagonal e raios suaves */
static void draw_weather(uint32_t *fb)
{
    if (G.storm_t <= 0.f) return;
    float k = clampf(fminf((40.f - G.storm_t) / 1.5f, G.storm_t / 1.5f), 0.f, 1.f);
    for (int y = 0; y < KF_H; y++)
        for (int x = 0; x < KF_W; x++) blend(fb, x, y, RGB(8, 12, 44), 0.30f * k);
    for (int i = 0; i < 80; i++) {
        uint32_t h = hash2(i, 5);
        float spd = 230.f + (float)(h % 120u);
        float x = fmodf((float)(h % 400u) - G.t * spd * 0.28f + 400.f * 10.f, (float)KF_W + 40.f);
        float y = fmodf((float)((h >> 9) % 160u) + G.t * spd, (float)KF_H + 14.f) - 6.f;
        for (int j = 0; j < 5; j++) blend(fb, (int)(x + 0.28f * (float)j), (int)y + j, RGB(170, 200, 255), 0.55f * k * (1.f - 0.15f * (float)j));
    }
    if (G.bolt > 0.f) {
        float a = G.bolt * G.bolt;
        if (G.bolt > 0.55f) {          /* o raio em si, bem fininho */
            float x = G.bolt_x;
            for (int y = 0; y < 78; y += 3) {
                float nx = x + (float)((int)(hash2((int)G.bolt_x, y) % 9u) - 4);
                int xs = (int)fminf(x, nx), xe = (int)fmaxf(x, nx);
                for (int xx = xs; xx <= xe; xx++) for (int yy = y; yy < y + 3; yy++) blend(fb, xx, yy, RGB(255, 255, 230), 0.9f);
                x = nx;
            }
        }
        for (int y = 0; y < KF_H; y++)
            for (int x = 0; x < KF_W; x++) blend(fb, x, y, RGB(235, 240, 255), 0.42f * a);
    }
}

/* espelha a imagem na horizontal (modo espelho) */
static void mirror_fb(uint32_t *fb)
{
    for (int y = 0; y < KF_H; y++) {
        uint32_t *r = fb + y * KF_W;
        for (int x = 0; x < KF_W / 2; x++) { uint32_t t = r[x]; r[x] = r[KF_W - 1 - x]; r[KF_W - 1 - x] = t; }
    }
}

/* falso aviso de vírus, no estilo de tela azul */
static void draw_virus(uint32_t *fb)
{
    for (int y = 0; y < KF_H; y++)
        for (int x = 0; x < KF_W; x++) fb[y * KF_W + x] = RGB(14, 70, 190);
    for (int dy = 0; dy < 4; dy++) for (int dx = 0; dx < 4; dx++) { put(fb, 22 + dx, 14 + dy, RGB(255, 255, 255)); put(fb, 36 + dx, 14 + dy, RGB(255, 255, 255)); }
    for (int x = 0; x < 14; x++) {
        int up = (x < 3 || x > 10) ? 2 : (x < 5 || x > 8 ? 1 : 0);
        put(fb, 22 + x, 27 - up, RGB(255, 255, 255)); put(fb, 22 + x, 28 - up, RGB(255, 255, 255));
    }
    draw_text(fb, 20, 38, 1, RGB(200, 220, 255), tr(T_VIR_TITLE));
    draw_text(fb, 20, 48, 1, RGB(255, 255, 255), tr(T_VIR_1));
    float p = clampf(G.virus_t / 2.5f, 0.f, 1.f);
    char b[48];
    snprintf(b, sizeof b, "%s %d%%", tr(T_VIR_2), (int)(p * 100.f));
    draw_text(fb, 20, 62, 1, RGB(200, 220, 255), b);
    for (int y = 71; y < 77; y++)
        for (int x = 20; x < 220; x++) {
            int fill = x < 20 + (int)(p * 200.f);
            uint32_t c = (y == 71 || y == 76 || x == 20 || x == 219) ? RGB(255, 255, 255) : (fill ? RGB(120, 235, 140) : RGB(10, 50, 140));
            put(fb, x, y, c);
        }
    if (G.virus_t > 2.5f) {
        draw_text(fb, 20, 84, 1, RGB(255, 226, 110), tr(T_VIR_3));
        draw_text(fb, 20, 94, 2, RGB(255, 255, 255), tr(T_VIR_4));
        int n = (int)((G.virus_t - 2.5f) / 0.18f);
        if (n > 9) n = 9;
        for (int i = 0; i < n; i++) {            /* nove caudas em leque */
            const float ang = ((float)i - 4.f) * 0.22f + 0.12f * sinf(G.t * 3.f + (float)i);
            const float ca = cosf(ang), sa = sinf(ang);
            const int bx = 28 + i * 23, by = 128;
            for (int yy = -22; yy <= 2; yy++)
                for (int xx = -8; xx <= 8; xx++) {
                    float u = ((float)yy * -1.f) * ca + (float)xx * sa - 10.f;     /* ao longo da cauda (0 = centro) */
                    float v = (float)xx * ca - (float)yy * -1.f * sa;
                    float d = (u * u) / 100.f + (v * v) / 25.f;
                    if (d > 1.f) continue;
                    uint32_t c = u > 6.f ? RGB(255, 250, 240) : (d > 0.7f ? RGB(220, 96, 24) : RGB(255, 160, 60));
                    put(fb, bx + xx, by + yy, c);
                }
        }
    }
    if (G.virus_t > 1.2f && ((int)(G.virus_t * 2.f) & 1)) {
        snprintf(b, sizeof b, tr(T_VIR_BACK), ctl(CT_CONFIRM));
        draw_text(fb, KF_W - 20 - text_w(b, 1), KF_H - 8, 1, RGB(200, 220, 255), b);
    }
}

/* Hall da Fama (2a página dos créditos) */
static void draw_hof(uint32_t *fb)
{
    const int x0 = 20, y0 = 14, x1 = 220, y1 = 121;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) blend(fb, x, y, RGB(24, 14, 6), 0.88f);
    for (int x = x0; x < x1; x++) { put(fb, x, y0, RGB(255, 205, 60)); put(fb, x, y1 - 1, RGB(255, 205, 60)); }
    for (int y = y0; y < y1; y++) { put(fb, x0, y, RGB(255, 205, 60)); put(fb, x1 - 1, y, RGB(255, 205, 60)); }
    for (int i = 0; i < 10; i++) {       /* estrelinhas piscando */
        uint32_t h = hash2(i, 31);
        int sx = x0 + 4 + (int)(h % (uint32_t)(x1 - x0 - 8)), sy = y0 + 3 + (int)((h >> 10) % 9u);
        if (((int)(G.t * 3.f) + i) % 3 == 0) { put(fb, sx, sy, RGB(255, 240, 160)); put(fb, sx - 1, sy, RGB(255, 205, 60)); put(fb, sx + 1, sy, RGB(255, 205, 60)); put(fb, sx, sy - 1, RGB(255, 205, 60)); put(fb, sx, sy + 1, RGB(255, 205, 60)); }
    }
    char b[64];
    int rec = G.hi;
    for (int i = 0; i < 3; i++) if (G.bests[i] > rec) rec = G.bests[i];
    int sty = 0;
    for (int i = 0; i < NSTYLES; i++) if (G.seen & (1 << i)) sty++;
    draw_text_center(fb, y0 + 7, 2, RGB(255, 205, 60), tr(T_HOF_TITLE));
    draw_text_center(fb, y0 + 25, 1, RGB(255, 255, 255), tr(T_HOF_VIEWS));
    snprintf(b, sizeof b, tr(T_HOF_STYLES), sty);          draw_text_center(fb, y0 + 39, 1, RGB(255, 226, 150), b);
    snprintf(b, sizeof b, tr(T_HOF_REC), rec);             draw_text_center(fb, y0 + 48, 1, RGB(255, 226, 150), b);
    snprintf(b, sizeof b, tr(T_HOF_PLAYS), G.plays);       draw_text_center(fb, y0 + 57, 1, RGB(255, 226, 150), b);
    snprintf(b, sizeof b, tr(T_HOF_SECRETS), kf_secrets_found()); draw_text_center(fb, y0 + 66, 1, RGB(255, 226, 150), b);
    draw_text_center(fb, y0 + 80, 1, RGB(255, 140, 180), tr(T_HOF_THANKS));
    snprintf(b, sizeof b, tr(T_CR_CLOSE), ctl(CT_CREDITS));
    draw_text_center(fb, y0 + 93, 1, RGB(170, 150, 120), b);
}

/* pagina 3 dos creditos: escolher raposa, rastro e musica */
static void draw_menu(uint32_t *fb)
{
    const int x0 = 20, y0 = 14, x1 = 220, y1 = 121;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) blend(fb, x, y, RGB(10, 8, 30), 0.88f);
    const uint32_t line = RGB(150, 110, 255);
    for (int x = x0; x < x1; x++) { put(fb, x, y0, line); put(fb, x, y1 - 1, line); }
    for (int y = y0; y < y1; y++) { put(fb, x0, y, line); put(fb, x1 - 1, y, line); }
    draw_text_center(fb, y0 + 4, 1, RGB(255, 190, 90), tr(T_MENU));
    for (int r = 0; r < NROWS; r++) {
        const int y = 36 + r * 24, sel = (G.menu_row == r);
        const int cur = cos_get(r), n = ROW_N[r];
        const int idn = r == ROW_SKIN ? T_SK0 + cur : (r == ROW_TRAIL ? T_TR0 + cur : T_SG0 + cur);
        char b[48];
        snprintf(b, sizeof b, "%s: %s", tr(T_ROW0 + r), tr(idn));
        uint32_t col = sel ? RGB(255, 255, 255) : RGB(180, 170, 230);
        draw_text_center(fb, y, 1, col, b);
        if (sel) {
            int w = text_w(b, 1) / 2 + 8;
            draw_text(fb, KF_W / 2 - w - 4, y, 1, RGB(255, 226, 110), "<");
            draw_text(fb, KF_W / 2 + w, y, 1, RGB(255, 226, 110), ">");
        }
        const int dw = 7, total = n * dw;
        for (int i = 0; i < n; i++) {         /* bolinhas: cheia = liberado, vazia = bloqueado, borda = atual */
            int dx = (KF_W - total) / 2 + i * dw, dy = y + 9;
            uint32_t c = cos_has(r, i) ? RGB(255, 226, 110) : RGB(70, 62, 110);
            for (int yy = 0; yy < 4; yy++) for (int xx = 0; xx < 4; xx++) put(fb, dx + xx, dy + yy, c);
            if (i == cur) for (int k = -1; k < 5; k++) { put(fb, dx + k, dy - 1, RGB(255, 255, 255)); put(fb, dx + k, dy + 4, RGB(255, 255, 255)); put(fb, dx - 1, dy + k, RGB(255, 255, 255)); put(fb, dx + 4, dy + k, RGB(255, 255, 255)); }
        }
    }
    char b[64];
    draw_text_center(fb, y0 + 88, 1, RGB(140, 130, 190), tr(g_kind == KF_IN_TOUCH ? T_MENU_HINT_TOUCH : T_MENU_HINT));
    snprintf(b, sizeof b, tr(T_CR_CLOSE), ctl(CT_CREDITS));
    draw_text_center(fb, y0 + 98, 1, RGB(140, 130, 190), b);
}

static void draw_toast(uint32_t *fb)
{
    if (!G.toast_on) return;
    char l1[64], l2[64];
    snprintf(l1, sizeof l1, G.toast_arg >= 0 ? tr(G.toast_a) : "%s", G.toast_arg >= 0 ? (G.toast_arg ? tr(T_ON) : tr(T_OFF)) : tr(G.toast_a));
    l2[0] = 0;
    if (G.toast_b >= 0) snprintf(l2, sizeof l2, "%s", tr(G.toast_b));
    int w = text_w(l1, 1), h = l2[0] ? 24 : 15;
    if (l2[0] && text_w(l2, 1) > w) w = text_w(l2, 1);
    w += 14;
    float a = clampf(G.toast_t * 3.f, 0.f, 1.f);
    const int x0 = (KF_W - w) / 2, y0 = 70;
    const uint32_t gold = G.toast_b >= 0 ? RGB(255, 205, 60) : RGB(150, 110, 255);
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++) blend(fb, x, y, RGB(10, 8, 30), 0.88f * a);
    for (int x = x0; x < x0 + w; x++) { blend(fb, x, y0, gold, a); blend(fb, x, y0 + h - 1, gold, a); }
    for (int y = y0; y < y0 + h; y++) { blend(fb, x0, y, gold, a); blend(fb, x0 + w - 1, y, gold, a); }
    if (a > 0.4f) {
        draw_text_center(fb, y0 + 5, 1, RGB(255, 255, 255), l1);
        if (l2[0]) draw_text_center(fb, y0 + 14, 1, RGB(255, 226, 110), l2);
    }
}

void kf_render(uint32_t *fb)
{
    if (G.virus_on) { draw_virus(fb); return; }
    draw_background(fb);
    if (!G.xmb) { draw_life_back(fb); draw_particles(fb); }
    if (ST->bg == BG_GRID && !G.xmb) draw_grid(fb);
    if (G.gs) draw_speed_lines(fb);
    if (G.gs) draw_objects(fb);
    draw_trail(fb);
    draw_sparks(fb);
    draw_wisps(fb);
    draw_fox(fb);
    draw_weather(fb);
    if (G.gs) {
        draw_fx(fb);
        draw_pops(fb);
        if (G.boom > 0.f) {      /* onda do fogo-fátuo */
            float r = (0.6f - G.boom) * 420.f, al = G.boom / 0.6f;
            float cx = G.gx + 18.f, cy = G.gy + 12.f;
            draw_ring(fb, cx, cy, r, r * 0.75f, PU_COL[4], al);
            draw_ring(fb, cx, cy, r * 0.93f, r * 0.7f, RGB(255, 255, 255), al * 0.6f);
        }
        if (G.gs == GS_PLAY && G.sl_t > 0.f) {      /* câmera lenta: tom azulado */
            float a = 0.10f * clampf(G.sl_t, 0.f, 1.f);
            for (int y = 0; y < KF_H; y++)
                for (int x = 0; x < KF_W; x++) blend(fb, x, y, RGB(70, 90, 220), a);
        }
        if (G.mirror) mirror_fb(fb);
        apply_shake(fb);
        if (G.flash > 0.f) {
            float a = G.flash * 1.6f;
            for (int y = 0; y < KF_H; y++)
                for (int x = 0; x < KF_W; x++) blend(fb, x, y, RGB(255, 40, 60), a);
        }
        draw_game_hud(fb);
    } else {
        if (G.mirror) mirror_fb(fb);
        draw_hud(fb);
        if (G.credits) draw_credits(fb);
    }
    draw_toast(fb);
    if (G.lang_banner > 0.f) {
        char lb[48];
        const int w = 120, x0 = (KF_W - w) / 2, y0 = 52;
        for (int y = y0; y < y0 + 26; y++)
            for (int x = x0; x < x0 + w; x++) blend(fb, x, y, RGB(10, 8, 30), 0.88f);
        for (int x = x0; x < x0 + w; x++) { put(fb, x, y0, RGB(150, 110, 255)); put(fb, x, y0 + 25, RGB(150, 110, 255)); }
        for (int y = y0; y < y0 + 26; y++) { put(fb, x0, y, RGB(150, 110, 255)); put(fb, x0 + w - 1, y, RGB(150, 110, 255)); }
        snprintf(lb, sizeof lb, "%s", tr(T_LANGLABEL));
        draw_text_center(fb, y0 + 5, 1, RGB(200, 190, 255), lb);
        draw_text_center(fb, y0 + 13, 1, RGB(255, 226, 110), LANG_NAME[g_lang]);
    }
}

#ifdef KF_TEST
static int t_chk(const char *what, const char *txt, int scale, int limit, int l, int k)
{
    if (!txt || !txt[0]) { printf("texto vazio: %s (lang %d)\n", what, l); return 1; }
    int bad = 0;
    for (const char *q = txt; *q; q++)
        if (!strchr(GCH, *q) && !(*q >= 'a' && *q <= 'z')) { printf("lang %d: caractere %c nao existe na fonte: %s\n", l, *q, txt); bad++; break; }
    int px = ((int)strlen(txt) * 4 - 1) * scale;
    if (px > limit) { printf("lang %d dispositivo %d: largo demais (%d px, limite %d) [%s]: %s\n", l, k, px, limit, what, txt); bad++; }
    return bad;
}

/* só para testes: confere todos os textos de todos os idiomas e dispositivos (nada vazio, tudo cabe na tela). Devolve o nº de problemas. */
int kf_test_text(void)
{
    int bad = 0;
    char b[160];
    const int sl = g_lang, sk = g_kind;
    for (int l = 0; l < LANG_COUNT; l++)
        for (int k = 0; k < KF_IN_COUNT; k++) {
            g_lang = l; g_kind = k;
            for (int id = 0; id < T_COUNT; id++)
                if (!TXT[l][id] || !TXT[l][id][0]) { printf("texto vazio: lang %d id %d\n", l, id); bad++; }
            /* textos fixos (sem %s) */
            bad += t_chk("pausa", tr(T_PAUSE), 2, 236, l, k);
            bad += t_chk("flight", tr(T_FLIGHT), 1, 110, l, k);
            bad += t_chk("walk touch", tr(T_HINT_WALK_TOUCH), 1, 236, l, k);
            bad += t_chk("cr1", tr(T_CR_1), 1, 192, l, k);
            bad += t_chk("cr2", tr(T_CR_2), 1, 192, l, k);
            bad += t_chk("cr3", tr(T_CR_3), 1, 192, l, k);
            bad += t_chk("play touch", tr(T_HINT_PLAY_TOUCH), 1, 236, l, k);
            bad += t_chk("titulo", tr(T_GAME_TITLE), 2, 184, l, k);
            bad += t_chk("g1", tr(T_G1), 1, 184, l, k);
            bad += t_chk("g2", tr(T_G2), 1, 184, l, k);
            snprintf(b, sizeof b, tr(T_G3), 3); bad += t_chk("g3", b, 1, 184, l, k);
            bad += t_chk("mv pad", tr(T_MOVE_PAD), 1, 184, l, k);
            bad += t_chk("mv keys", tr(T_MOVE_KEYS), 1, 184, l, k);
            bad += t_chk("mv touch", tr(T_MOVE_TOUCH), 1, 184, l, k);
            bad += t_chk("heart", tr(T_HEART), 1, 184, l, k);
            bad += t_chk("items", tr(T_ITEMS), 1, 184, l, k);
            bad += t_chk("start touch", tr(T_START_TOUCH), 1, 184, l, k);
            bad += t_chk("over", tr(T_OVER), 3, 160, l, k);
            bad += t_chk("newbest", tr(T_NEWBEST), 1, 160, l, k);
            bad += t_chk("again touch", tr(T_AGAIN_TOUCH), 1, 160, l, k);
            bad += t_chk("idioma", tr(T_LANGLABEL), 1, 116, l, k);
            bad += t_chk("idioma nome", LANG_NAME[l], 1, 116, l, k);
            /* textos montados com os nomes dos botões do dispositivo */
            snprintf(b, sizeof b, tr(T_HINT_WALK), ctl(CT_CONFIRM), ctl(CT_PAUSE), ctl(CT_CREDITS), ctl(CT_BACK));
            bad += t_chk("walk", b, 1, 232, l, k);
            snprintf(b, sizeof b, tr(T_HINT_PLAY), move_name(), ctl(CT_PAUSE), ctl(CT_BACK));
            bad += t_chk("play", b, 1, 232, l, k);
            snprintf(b, sizeof b, tr(T_CR_CLOSE), ctl(CT_CREDITS)); bad += t_chk("cr close", b, 1, 192, l, k);
            snprintf(b, sizeof b, tr(T_CR_LANG), ctl(CT_LANG)); bad += t_chk("cr lang", b, 1, 192, l, k);
            snprintf(b, sizeof b, tr(T_DIF_HINT), ctl(CT_LR)); bad += t_chk("dif hint", b, 1, 184, l, k);
            snprintf(b, sizeof b, tr(T_START), ctl(CT_CONFIRM), ctl(CT_BACK)); bad += t_chk("start", b, 1, 184, l, k);
            snprintf(b, sizeof b, tr(T_AGAIN), ctl(CT_CONFIRM)); bad += t_chk("again", b, 1, 160, l, k);
            snprintf(b, sizeof b, tr(T_BACKTXT), ctl(CT_BACK)); bad += t_chk("back", b, 1, 160, l, k);
            snprintf(b, sizeof b, "< %s >  %s", diff_name(2), ctl(CT_LR)); bad += t_chk("over dif", b, 1, 160, l, k);
            for (int i = 0; i < 7; i++) {
                snprintf(b, sizeof b, tr(T_STYLE_B), style_name(i)); bad += t_chk("style banner", b, 2, 236, l, k);
            }
            snprintf(b, sizeof b, tr(T_STYLE_N), 7, 7); bad += t_chk("style n", b, 1, 236, l, k);
            snprintf(b, sizeof b, tr(T_LY), 9999, 99); bad += t_chk("ly", b, 1, 110, l, k);
            snprintf(b, sizeof b, tr(T_SPEED), 4, 0); bad += t_chk("speed", b, 1, 110, l, k);
            snprintf(b, sizeof b, tr(T_STARS), 999); bad += t_chk("stars", b, 1, 110, l, k);
            snprintf(b, sizeof b, tr(T_LVL), 99); bad += t_chk("lvl", b, 1, 110, l, k);
            /* cosmeticos */
            bad += t_chk("menu", tr(T_MENU), 1, 192, l, k);
            bad += t_chk("menu hint", tr(T_MENU_HINT), 1, 192, l, k);
            bad += t_chk("menu hint touch", tr(T_MENU_HINT_TOUCH), 1, 192, l, k);
            bad += t_chk("unlocked", tr(T_UNLOCKED), 1, 220, l, k);
            for (int r = 0; r < 3; r++)
                for (int i = 0; i < ROW_N[r]; i++) {
                    int idn = r == 0 ? T_SK0 + i : (r == 1 ? T_TR0 + i : T_SG0 + i);
                    snprintf(b, sizeof b, "%s: %s", tr(T_ROW0 + r), tr(idn));
                    bad += t_chk("menu linha", b, 1, 150, l, k);
                    bad += t_chk("menu nome", tr(idn), 1, 220, l, k);
                }
            /* segredos da comemoração */
            bad += t_chk("hof titulo", tr(T_HOF_TITLE), 2, 192, l, k);
            bad += t_chk("hof views", tr(T_HOF_VIEWS), 1, 192, l, k);
            bad += t_chk("hof thanks", tr(T_HOF_THANKS), 1, 192, l, k);
            bad += t_chk("thx1", tr(T_THX1), 1, 220, l, k);
            bad += t_chk("thx2", tr(T_THX2), 1, 220, l, k);
            bad += t_chk("storm", tr(T_TOAST_STORM), 1, 220, l, k);
            bad += t_chk("vir titulo", tr(T_VIR_TITLE), 1, 200, l, k);
            bad += t_chk("vir 1", tr(T_VIR_1), 1, 200, l, k);
            bad += t_chk("vir 3", tr(T_VIR_3), 1, 200, l, k);
            bad += t_chk("vir 4", tr(T_VIR_4), 2, 200, l, k);
            bad += t_chk("bark", tr(T_BARK), 1, 40, l, k);
            snprintf(b, sizeof b, "%s 100%%", tr(T_VIR_2)); bad += t_chk("vir 2", b, 1, 200, l, k);
            snprintf(b, sizeof b, tr(T_VIR_BACK), ctl(CT_CONFIRM)); bad += t_chk("vir back", b, 1, 200, l, k);
            snprintf(b, sizeof b, tr(T_CR_HOF), ctl(CT_LR)); bad += t_chk("cr hof", b, 1, 192, l, k);
            snprintf(b, sizeof b, tr(T_HOF_STYLES), 7); bad += t_chk("hof styles", b, 1, 192, l, k);
            snprintf(b, sizeof b, tr(T_HOF_REC), 99999); bad += t_chk("hof rec", b, 1, 192, l, k);
            snprintf(b, sizeof b, tr(T_HOF_PLAYS), 99999); bad += t_chk("hof plays", b, 1, 192, l, k);
            bad += t_chk("shower", tr(T_SHOWER), 2, 224, l, k);
            snprintf(b, sizeof b, tr(T_COMBO), 99); bad += t_chk("combo", b, 1, 110, l, k);
            snprintf(b, sizeof b, tr(T_HOF_SECRETS), 6); bad += t_chk("hof secrets", b, 1, 192, l, k);
            for (int w = 0; w < 3; w++) {
                const int tid = w == 0 ? T_TOAST_MIRROR : (w == 1 ? T_TOAST_XMB : T_TOAST_MIL);
                snprintf(b, sizeof b, tr(tid), tr(T_OFF)); bad += t_chk("toast", b, 1, 220, l, k);
                snprintf(b, sizeof b, tr(tid), tr(T_ON)); bad += t_chk("toast", b, 1, 220, l, k);
            }
        }
    g_lang = sl; g_kind = sk;
    return bad;
}
#endif
