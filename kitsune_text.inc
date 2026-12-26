/*
 * Kon-Kon Kitsune - textos em vários idiomas e nomes dos botões de cada plataforma.
 * É incluído por kitsune_core.c (mesma unidade de compilação).
 *
 * Para traduzir ou corrigir um texto, edite a linha dele na coluna do idioma.
 * A fonte da tela só tem LETRAS MAIUSCULAS SEM ACENTO, números e  : . - ! , < > / ? + % '
 * Mantenha os %s e %d de cada texto (a ordem e a quantidade tem que bater com o português).
 * Textos longos não cabem na tela: o limite é ~48 letras por linha nos painéis.
 */

enum { LANG_PT, LANG_EN, LANG_ES, LANG_FR, LANG_KON, LANG_COUNT };
#define LANG_VISIBLE 4          /* idiomas do ciclo normal; o KON-KON é segredo */

enum {
    T_FLIGHT, T_LY, T_STYLE_B, T_STYLE_N, T_PAUSE,
    T_HINT_WALK, T_HINT_WALK_TOUCH,
    T_CR_1, T_CR_2, T_CR_3, T_CR_CLOSE, T_CR_LANG,
    T_PTS, T_LVL, T_STARS, T_SPEED,
    T_HINT_PLAY, T_HINT_PLAY_TOUCH,
    T_GAME_TITLE, T_G1, T_G2, T_G3, T_MOVE_PAD, T_MOVE_KEYS, T_MOVE_TOUCH, T_HEART, T_ITEMS,
    T_DIF_HINT, T_BEST, T_START, T_START_TOUCH,
    T_OVER, T_SCORE, T_NEWBEST, T_AGAIN, T_AGAIN_TOUCH, T_BACKTXT,
    T_D0, T_D1, T_D2,
    T_BTN_TRI, T_BTN_CIR, T_BTN_SQR, T_MV_PAD, T_MV_KEYS, T_LANGLABEL,
    T_SN0, T_SN1, T_SN2, T_SN3, T_SN4, T_SN5, T_SN6,
    T_CR_HOF, T_HOF_TITLE, T_HOF_VIEWS, T_HOF_STYLES, T_HOF_REC, T_HOF_PLAYS, T_HOF_SECRETS, T_HOF_THANKS,
    T_THX1, T_THX2, T_ON, T_OFF, T_TOAST_MIRROR, T_TOAST_XMB, T_TOAST_MIL,
    T_TOAST_STORM, T_VIR_TITLE, T_VIR_1, T_VIR_2, T_VIR_3, T_VIR_4, T_VIR_BACK, T_BARK,
    T_COUNT
};

static const char *const TXT[LANG_COUNT][T_COUNT] = {
    [LANG_PT] = {
        [T_FLIGHT] = "TEMPO DE VOO", [T_LY] = "%d.%02d ANOS-LUZ",
        [T_STYLE_B] = "ESTILO: %s", [T_STYLE_N] = "%d DE %d", [T_PAUSE] = "PAUSA",
        [T_HINT_WALK] = "%s ESTILO  %s PAUSA  %s CREDITOS  %s SAIR",
        [T_HINT_WALK_TOUCH] = "TOQUE: PROXIMO ESTILO",
        [T_CR_1] = "UM APP FEITO COM CARINHO POR",
        [T_CR_2] = "RAPOSAS, MUSICAS E CODIGO ORIGINAIS",
        [T_CR_3] = "INSPIRADO NO CLIMA DOS MEMES VOADORES",
        [T_CR_CLOSE] = "%s FECHA", [T_CR_LANG] = "%s IDIOMA",
        [T_PTS] = "PONTOS", [T_LVL] = "FASE %d", [T_STARS] = "ESTRELAS %d", [T_SPEED] = "VELOCIDADE %d.%dX",
        [T_HINT_PLAY] = "%s MOVE   %s PAUSA   %s SAIR",
        [T_HINT_PLAY_TOUCH] = "ARRASTE PARA MOVER",
        [T_GAME_TITLE] = "KITSUNE A DERIVA", [T_G1] = "VOCE SE PERDEU NO ESPACO!",
        [T_G2] = "COLETE AS ESTRELAS E DESVIE", [T_G3] = "DOS ASTEROIDES. VOCE TEM %d VIDAS.",
        [T_MOVE_PAD] = "ANALOGICO OU DIRECIONAL MOVE", [T_MOVE_KEYS] = "SETAS OU WASD MOVEM",
        [T_MOVE_TOUCH] = "ARRASTE NA METADE ESQUERDA",
        [T_HEART] = "CORACAO: VIDA EXTRA", [T_ITEMS] = "ITENS: ESCUDO IMA X2 TEMPO FOGO",
        [T_DIF_HINT] = "%s DIFICULDADE", [T_BEST] = "RECORDE: %d",
        [T_START] = "%s COMECAR  %s VOLTAR", [T_START_TOUCH] = "TOQUE PARA COMECAR",
        [T_OVER] = "FIM DE JOGO", [T_SCORE] = "PONTOS: %d", [T_NEWBEST] = "NOVO RECORDE!",
        [T_AGAIN] = "%s JOGAR DE NOVO", [T_AGAIN_TOUCH] = "TOQUE PARA JOGAR DE NOVO", [T_BACKTXT] = "%s VOLTAR",
        [T_D0] = "FACIL", [T_D1] = "NORMAL", [T_D2] = "DIFICIL",
        [T_BTN_TRI] = "TRIANGULO", [T_BTN_CIR] = "CIRCULO", [T_BTN_SQR] = "QUADRADO",
        [T_MV_PAD] = "DIRECIONAL", [T_MV_KEYS] = "SETAS", [T_LANGLABEL] = "IDIOMA",
        [T_SN0] = "CLASSICA", [T_SN1] = "FOGO", [T_SN2] = "SAKURA", [T_SN3] = "YOKAI",
        [T_SN4] = "CINCO CAUDAS", [T_SN5] = "NEON", [T_SN6] = "SANTUARIO",
        [T_CR_HOF] = "%s HALL DA FAMA",
        [T_HOF_TITLE] = "HALL DA FAMA",
        [T_HOF_VIEWS] = "1.000.000 DE VIEWS NO X!",
        [T_HOF_STYLES] = "ESTILOS DESCOBERTOS: %d/7",
        [T_HOF_REC] = "RECORDE NO MINIGAME: %d",
        [T_HOF_PLAYS] = "PARTIDAS JOGADAS: %d",
        [T_HOF_SECRETS] = "SEGREDOS ACHADOS: %d/6",
        [T_HOF_THANKS] = "OBRIGADO POR VOAR COM A GENTE!",
        [T_THX1] = "OBRIGADO POR VOAR COM A GENTE.",
        [T_THX2] = "1.000.000 DE CAUDAS ALCANCADAS!",
        [T_ON] = "LIGADO",
        [T_OFF] = "DESLIGADO",
        [T_TOAST_MIRROR] = "MODO ESPELHO: %s",
        [T_TOAST_XMB] = "FUNDO ORBIS: %s",
        [T_TOAST_MIL] = "SKIN 1 MILHAO: %s",
        [T_TOAST_STORM] = "TEMPESTADE!",
        [T_VIR_TITLE] = "ALERTA DO SISTEMA",
        [T_VIR_1] = "AVISO: 100% INFECTADO COM FOFURA",
        [T_VIR_2] = "ESCANEANDO...",
        [T_VIR_3] = "REMOCAO IMPOSSIVEL.",
        [T_VIR_4] = "NOVE CAUDAS DETECTADAS.",
        [T_VIR_BACK] = "%s CONTINUAR",
        [T_BARK] = "KON!",
    },
    [LANG_EN] = {
        [T_FLIGHT] = "FLIGHT TIME", [T_LY] = "%d.%02d LIGHT-YEARS",
        [T_STYLE_B] = "STYLE: %s", [T_STYLE_N] = "%d OF %d", [T_PAUSE] = "PAUSED",
        [T_HINT_WALK] = "%s STYLE  %s PAUSE  %s CREDITS  %s EXIT",
        [T_HINT_WALK_TOUCH] = "TAP: NEXT STYLE",
        [T_CR_1] = "AN APP MADE WITH LOVE BY",
        [T_CR_2] = "ORIGINAL FOXES, MUSIC AND CODE",
        [T_CR_3] = "INSPIRED BY THE FLYING MEMES VIBE",
        [T_CR_CLOSE] = "%s CLOSES", [T_CR_LANG] = "%s LANGUAGE",
        [T_PTS] = "SCORE", [T_LVL] = "LEVEL %d", [T_STARS] = "STARS %d", [T_SPEED] = "SPEED %d.%dX",
        [T_HINT_PLAY] = "%s MOVE   %s PAUSE   %s EXIT",
        [T_HINT_PLAY_TOUCH] = "DRAG TO MOVE",
        [T_GAME_TITLE] = "KITSUNE ADRIFT", [T_G1] = "YOU ARE LOST IN SPACE!",
        [T_G2] = "COLLECT STARS AND DODGE THE", [T_G3] = "ASTEROIDS. YOU HAVE %d LIVES.",
        [T_MOVE_PAD] = "STICK OR D-PAD TO MOVE", [T_MOVE_KEYS] = "ARROWS OR WASD TO MOVE",
        [T_MOVE_TOUCH] = "DRAG ON THE LEFT HALF",
        [T_HEART] = "HEART: EXTRA LIFE", [T_ITEMS] = "ITEMS: SHIELD MAGNET X2 TIME FIRE",
        [T_DIF_HINT] = "%s DIFFICULTY", [T_BEST] = "BEST: %d",
        [T_START] = "%s START  %s BACK", [T_START_TOUCH] = "TAP TO START",
        [T_OVER] = "GAME OVER", [T_SCORE] = "SCORE: %d", [T_NEWBEST] = "NEW BEST!",
        [T_AGAIN] = "%s PLAY AGAIN", [T_AGAIN_TOUCH] = "TAP TO PLAY AGAIN", [T_BACKTXT] = "%s BACK",
        [T_D0] = "EASY", [T_D1] = "NORMAL", [T_D2] = "HARD",
        [T_BTN_TRI] = "TRIANGLE", [T_BTN_CIR] = "CIRCLE", [T_BTN_SQR] = "SQUARE",
        [T_MV_PAD] = "D-PAD", [T_MV_KEYS] = "ARROWS", [T_LANGLABEL] = "LANGUAGE",
        [T_SN0] = "CLASSIC", [T_SN1] = "FIRE", [T_SN2] = "SAKURA", [T_SN3] = "YOKAI",
        [T_SN4] = "FIVE TAILS", [T_SN5] = "NEON", [T_SN6] = "SHRINE",
        [T_CR_HOF] = "%s HALL OF FAME",
        [T_HOF_TITLE] = "HALL OF FAME",
        [T_HOF_VIEWS] = "1,000,000 VIEWS ON X!",
        [T_HOF_STYLES] = "STYLES DISCOVERED: %d/7",
        [T_HOF_REC] = "MINIGAME RECORD: %d",
        [T_HOF_PLAYS] = "GAMES PLAYED: %d",
        [T_HOF_SECRETS] = "SECRETS FOUND: %d/6",
        [T_HOF_THANKS] = "THANK YOU FOR FLYING WITH US!",
        [T_THX1] = "THANK YOU FOR FLYING WITH US.",
        [T_THX2] = "1,000,000 TAILS REACHED!",
        [T_ON] = "ON",
        [T_OFF] = "OFF",
        [T_TOAST_MIRROR] = "MIRROR MODE: %s",
        [T_TOAST_XMB] = "ORBIS BACKGROUND: %s",
        [T_TOAST_MIL] = "1 MILLION SKIN: %s",
        [T_TOAST_STORM] = "STORM INCOMING!",
        [T_VIR_TITLE] = "SYSTEM ALERT",
        [T_VIR_1] = "WARNING: 100% INFECTED WITH CUTENESS",
        [T_VIR_2] = "SCANNING...",
        [T_VIR_3] = "REMOVAL IMPOSSIBLE.",
        [T_VIR_4] = "NINE TAILS DETECTED.",
        [T_VIR_BACK] = "%s CONTINUE",
        [T_BARK] = "KON!",
    },
    [LANG_ES] = {
        [T_FLIGHT] = "TIEMPO DE VUELO", [T_LY] = "%d.%02d ANOS LUZ",
        [T_STYLE_B] = "ESTILO: %s", [T_STYLE_N] = "%d DE %d", [T_PAUSE] = "PAUSA",
        [T_HINT_WALK] = "%s ESTILO %s PAUSA %s CREDITOS %s SALIR",
        [T_HINT_WALK_TOUCH] = "TOCA: SIGUIENTE ESTILO",
        [T_CR_1] = "UNA APP HECHA CON CARINO POR",
        [T_CR_2] = "ZORROS, MUSICA Y CODIGO ORIGINALES",
        [T_CR_3] = "INSPIRADO EN LOS MEMES VOLADORES",
        [T_CR_CLOSE] = "%s CIERRA", [T_CR_LANG] = "%s IDIOMA",
        [T_PTS] = "PUNTOS", [T_LVL] = "NIVEL %d", [T_STARS] = "ESTRELLAS %d", [T_SPEED] = "VELOCIDAD %d.%dX",
        [T_HINT_PLAY] = "%s MOVER   %s PAUSA   %s SALIR",
        [T_HINT_PLAY_TOUCH] = "ARRASTRA PARA MOVER",
        [T_GAME_TITLE] = "KITSUNE A LA DERIVA", [T_G1] = "TE PERDISTE EN EL ESPACIO!",
        [T_G2] = "RECOGE ESTRELLAS Y ESQUIVA", [T_G3] = "LOS ASTEROIDES. TIENES %d VIDAS.",
        [T_MOVE_PAD] = "ANALOGICO O CRUCETA PARA MOVER", [T_MOVE_KEYS] = "FLECHAS O WASD PARA MOVER",
        [T_MOVE_TOUCH] = "ARRASTRA EN LA MITAD IZQUIERDA",
        [T_HEART] = "CORAZON: VIDA EXTRA", [T_ITEMS] = "OBJETOS: ESCUDO IMAN X2 TIEMPO FUEGO",
        [T_DIF_HINT] = "%s DIFICULTAD", [T_BEST] = "RECORD: %d",
        [T_START] = "%s EMPEZAR  %s VOLVER", [T_START_TOUCH] = "TOCA PARA EMPEZAR",
        [T_OVER] = "FIN DEL JUEGO", [T_SCORE] = "PUNTOS: %d", [T_NEWBEST] = "NUEVO RECORD!",
        [T_AGAIN] = "%s JUGAR OTRA VEZ", [T_AGAIN_TOUCH] = "TOCA PARA JUGAR OTRA VEZ", [T_BACKTXT] = "%s VOLVER",
        [T_D0] = "FACIL", [T_D1] = "NORMAL", [T_D2] = "DIFICIL",
        [T_BTN_TRI] = "TRIANGULO", [T_BTN_CIR] = "CIRCULO", [T_BTN_SQR] = "CUADRADO",
        [T_MV_PAD] = "CRUCETA", [T_MV_KEYS] = "FLECHAS", [T_LANGLABEL] = "IDIOMA",
        [T_SN0] = "CLASICO", [T_SN1] = "FUEGO", [T_SN2] = "SAKURA", [T_SN3] = "YOKAI",
        [T_SN4] = "CINCO COLAS", [T_SN5] = "NEON", [T_SN6] = "SANTUARIO",
        [T_CR_HOF] = "%s SALON DE LA FAMA",
        [T_HOF_TITLE] = "SALON DE LA FAMA",
        [T_HOF_VIEWS] = "1.000.000 DE VISTAS EN X!",
        [T_HOF_STYLES] = "ESTILOS DESCUBIERTOS: %d/7",
        [T_HOF_REC] = "RECORD DEL MINIJUEGO: %d",
        [T_HOF_PLAYS] = "PARTIDAS JUGADAS: %d",
        [T_HOF_SECRETS] = "SECRETOS HALLADOS: %d/6",
        [T_HOF_THANKS] = "GRACIAS POR VOLAR CON NOSOTROS!",
        [T_THX1] = "GRACIAS POR VOLAR CON NOSOTROS.",
        [T_THX2] = "1.000.000 DE COLAS ALCANZADAS!",
        [T_ON] = "SI",
        [T_OFF] = "NO",
        [T_TOAST_MIRROR] = "MODO ESPEJO: %s",
        [T_TOAST_XMB] = "FONDO ORBIS: %s",
        [T_TOAST_MIL] = "SKIN 1 MILLON: %s",
        [T_TOAST_STORM] = "VIENE TORMENTA!",
        [T_VIR_TITLE] = "ALERTA DEL SISTEMA",
        [T_VIR_1] = "AVISO: 100% INFECTADO DE TERNURA",
        [T_VIR_2] = "ANALIZANDO...",
        [T_VIR_3] = "ELIMINACION IMPOSIBLE.",
        [T_VIR_4] = "NUEVE COLAS DETECTADAS.",
        [T_VIR_BACK] = "%s CONTINUAR",
        [T_BARK] = "KON!",
    },
    [LANG_FR] = {
        [T_FLIGHT] = "TEMPS DE VOL", [T_LY] = "%d.%02d ANNEES-LUMIERE",
        [T_STYLE_B] = "STYLE: %s", [T_STYLE_N] = "%d SUR %d", [T_PAUSE] = "PAUSE",
        [T_HINT_WALK] = "%s STYLE %s PAUSE %s CREDITS %s QUITTER",
        [T_HINT_WALK_TOUCH] = "TOUCHE: STYLE SUIVANT",
        [T_CR_1] = "UNE APPLI FAITE AVEC AMOUR PAR",
        [T_CR_2] = "RENARDS, MUSIQUE ET CODE ORIGINAUX",
        [T_CR_3] = "INSPIRE PAR L'AMBIANCE DES MEMES VOLANTS",
        [T_CR_CLOSE] = "%s FERME", [T_CR_LANG] = "%s LANGUE",
        [T_PTS] = "SCORE", [T_LVL] = "NIVEAU %d", [T_STARS] = "ETOILES %d", [T_SPEED] = "VITESSE %d.%dX",
        [T_HINT_PLAY] = "%s BOUGER   %s PAUSE   %s QUITTER",
        [T_HINT_PLAY_TOUCH] = "GLISSE POUR BOUGER",
        [T_GAME_TITLE] = "KITSUNE A LA DERIVE", [T_G1] = "TU ES PERDU DANS L'ESPACE!",
        [T_G2] = "COLLECTE LES ETOILES ET ESQUIVE", [T_G3] = "LES ASTEROIDES. TU AS %d VIES.",
        [T_MOVE_PAD] = "STICK OU CROIX POUR BOUGER", [T_MOVE_KEYS] = "FLECHES OU WASD POUR BOUGER",
        [T_MOVE_TOUCH] = "GLISSE SUR LA MOITIE GAUCHE",
        [T_HEART] = "COEUR: VIE EN PLUS", [T_ITEMS] = "OBJETS: BOUCLIER AIMANT X2 TEMPS FEU",
        [T_DIF_HINT] = "%s DIFFICULTE", [T_BEST] = "RECORD: %d",
        [T_START] = "%s JOUER  %s RETOUR", [T_START_TOUCH] = "TOUCHE POUR JOUER",
        [T_OVER] = "FIN DU JEU", [T_SCORE] = "SCORE: %d", [T_NEWBEST] = "NOUVEAU RECORD!",
        [T_AGAIN] = "%s REJOUER", [T_AGAIN_TOUCH] = "TOUCHE POUR REJOUER", [T_BACKTXT] = "%s RETOUR",
        [T_D0] = "FACILE", [T_D1] = "NORMAL", [T_D2] = "DIFFICILE",
        [T_BTN_TRI] = "TRIANGLE", [T_BTN_CIR] = "ROND", [T_BTN_SQR] = "CARRE",
        [T_MV_PAD] = "CROIX", [T_MV_KEYS] = "FLECHES", [T_LANGLABEL] = "LANGUE",
        [T_SN0] = "CLASSIQUE", [T_SN1] = "FEU", [T_SN2] = "SAKURA", [T_SN3] = "YOKAI",
        [T_SN4] = "CINQ QUEUES", [T_SN5] = "NEON", [T_SN6] = "SANCTUAIRE",
        [T_CR_HOF] = "%s PANTHEON",
        [T_HOF_TITLE] = "PANTHEON",
        [T_HOF_VIEWS] = "1.000.000 DE VUES SUR X!",
        [T_HOF_STYLES] = "STYLES DECOUVERTS: %d/7",
        [T_HOF_REC] = "RECORD DU MINI-JEU: %d",
        [T_HOF_PLAYS] = "PARTIES JOUEES: %d",
        [T_HOF_SECRETS] = "SECRETS TROUVES: %d/6",
        [T_HOF_THANKS] = "MERCI D'AVOIR VOLE AVEC NOUS!",
        [T_THX1] = "MERCI D'AVOIR VOLE AVEC NOUS.",
        [T_THX2] = "1.000.000 DE QUEUES ATTEINTES!",
        [T_ON] = "OUI",
        [T_OFF] = "NON",
        [T_TOAST_MIRROR] = "MODE MIROIR: %s",
        [T_TOAST_XMB] = "FOND ORBIS: %s",
        [T_TOAST_MIL] = "SKIN 1 MILLION: %s",
        [T_TOAST_STORM] = "ORAGE EN VUE!",
        [T_VIR_TITLE] = "ALERTE SYSTEME",
        [T_VIR_1] = "ATTENTION: 100% INFECTE DE MIGNONNERIE",
        [T_VIR_2] = "ANALYSE...",
        [T_VIR_3] = "SUPPRESSION IMPOSSIBLE.",
        [T_VIR_4] = "NEUF QUEUES DETECTEES.",
        [T_VIR_BACK] = "%s CONTINUER",
        [T_BARK] = "KON!",
    },
    /* idioma secreto: a raposa só sabe dizer "kon" */
    [LANG_KON] = {
        [T_FLIGHT] = "KON-KON KON", [T_LY] = "%d.%02d KON-KON",
        [T_STYLE_B] = "KON: %s", [T_STYLE_N] = "%d KON %d", [T_PAUSE] = "KON KON",
        [T_HINT_WALK] = "%s KON  %s KON  %s KON  %s KON",
        [T_HINT_WALK_TOUCH] = "KON KON KON",
        [T_CR_1] = "KON KON KON KON KON KON",
        [T_CR_2] = "KON KON KON, KON KON KON KON",
        [T_CR_3] = "KON KON KON KON KON KON KON",
        [T_CR_CLOSE] = "%s KON", [T_CR_LANG] = "%s KON KON",
        [T_PTS] = "KON", [T_LVL] = "KON %d", [T_STARS] = "KON-KON %d", [T_SPEED] = "KON %d.%dX",
        [T_HINT_PLAY] = "%s KON   %s KON   %s KON",
        [T_HINT_PLAY_TOUCH] = "KON KON KON",
        [T_GAME_TITLE] = "KON-KON KON", [T_G1] = "KON KON KON KON!",
        [T_G2] = "KON KON KON KON KON", [T_G3] = "KON KON KON. KON %d KON.",
        [T_MOVE_PAD] = "KON KON KON KON", [T_MOVE_KEYS] = "KON KON KON KON", [T_MOVE_TOUCH] = "KON KON KON KON",
        [T_HEART] = "KON: KON KON", [T_ITEMS] = "KON: KON KON X2 KON KON",
        [T_DIF_HINT] = "%s KON", [T_BEST] = "KON: %d",
        [T_START] = "%s KON  %s KON", [T_START_TOUCH] = "KON KON KON",
        [T_OVER] = "KON KON", [T_SCORE] = "KON: %d", [T_NEWBEST] = "KON KON KON!",
        [T_AGAIN] = "%s KON KON", [T_AGAIN_TOUCH] = "KON KON KON", [T_BACKTXT] = "%s KON",
        [T_D0] = "KON", [T_D1] = "KON KON", [T_D2] = "KON KON KON",
        [T_BTN_TRI] = "KON", [T_BTN_CIR] = "KON", [T_BTN_SQR] = "KON",
        [T_MV_PAD] = "KON", [T_MV_KEYS] = "KON", [T_LANGLABEL] = "KON-KON",
        [T_SN0] = "KON", [T_SN1] = "KON-KON", [T_SN2] = "KON KON", [T_SN3] = "KON-KON-KON",
        [T_SN4] = "KON X5", [T_SN5] = "KON KON KON", [T_SN6] = "KON KON",
        [T_CR_HOF] = "%s KON KON",
        [T_HOF_TITLE] = "KON-KON KON",
        [T_HOF_VIEWS] = "KON KON KON KON KON!",
        [T_HOF_STYLES] = "KON KON: %d/7",
        [T_HOF_REC] = "KON KON: %d",
        [T_HOF_PLAYS] = "KON KON: %d",
        [T_HOF_SECRETS] = "KON KON: %d/6",
        [T_HOF_THANKS] = "KON KON KON KON KON!",
        [T_THX1] = "KON KON KON KON.",
        [T_THX2] = "KON KON KON KON KON!",
        [T_ON] = "KON",
        [T_OFF] = "KON KON",
        [T_TOAST_MIRROR] = "KON KON: %s",
        [T_TOAST_XMB] = "KON KON: %s",
        [T_TOAST_MIL] = "KON KON: %s",
        [T_TOAST_STORM] = "KON KON!",
        [T_VIR_TITLE] = "KON KON",
        [T_VIR_1] = "KON: 100% KON-KON",
        [T_VIR_2] = "KON...",
        [T_VIR_3] = "KON KON KON.",
        [T_VIR_4] = "KON KON KON KON.",
        [T_VIR_BACK] = "%s KON",
        [T_BARK] = "KON KON!",
    },
};

static const char *const LANG_NAME[LANG_COUNT] = { "PORTUGUES", "ENGLISH", "ESPANOL", "FRANCAIS", "KON-KON" };

enum { KF_IN_KEYS, KF_IN_PS, KF_IN_XBOX, KF_IN_NINTENDO, KF_IN_TOUCH, KF_IN_COUNT };
enum { CT_CONFIRM, CT_BACK, CT_PAUSE, CT_CREDITS, CT_LR, CT_LANG, CT_COUNT };

static int g_lang = LANG_EN;
static int g_kind = KF_IN_KEYS;

static const char *tr(int id)
{
    const char *s = TXT[g_lang][id];
    if (!s) s = TXT[LANG_PT][id];
    return s ? s : "";
}

/* nomes dos botões do dispositivo que está sendo usado agora */
static const char *ctl(int c)
{
    static const char *const FIXED[KF_IN_COUNT][CT_COUNT] = {
        [KF_IN_KEYS]     = { "Z", "ESC", "C", "V", "Q E", "L" },
        [KF_IN_XBOX]     = { "A", "B", "X", "Y", "LB RB", "BACK" },
        [KF_IN_NINTENDO] = { "B", "A", "Y", "X", "L R", "-" },
        [KF_IN_TOUCH]    = { "OK", "<", "II", "?", "< >", "?" },
    };
    if (g_kind == KF_IN_PS) {
        switch (c) {
        case CT_CONFIRM: return "X";
        case CT_BACK: return tr(T_BTN_CIR);
        case CT_PAUSE: return tr(T_BTN_SQR);
        case CT_CREDITS: return tr(T_BTN_TRI);
        case CT_LR: return "L1 R1";
        default: return "L2";
        }
    }
    return FIXED[g_kind][c];
}

static const char *move_name(void) { return tr(g_kind == KF_IN_KEYS ? T_MV_KEYS : T_MV_PAD); }
static const char *style_name(int i) { return tr(T_SN0 + (i < 0 ? 0 : (i > 6 ? 6 : i))); }
static const char *diff_name(int d) { return tr(T_D0 + (d < 0 ? 0 : (d > 2 ? 2 : d))); }

/* "pt", "pt-BR", "en_US", "es-419", "fr" ... -> idioma; fora da lista cai no inglês */
static int lang_from_code(const char *c)
{
    if (!c || !c[0] || !c[1]) return LANG_EN;
    char a = (char)(c[0] | 32), b = (char)(c[1] | 32);
    if (a == 'p' && b == 't') return LANG_PT;
    if (a == 'e' && b == 's') return LANG_ES;
    if (a == 'f' && b == 'r') return LANG_FR;
    return LANG_EN;
}
