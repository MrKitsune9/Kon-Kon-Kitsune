# Kon-Kon Kitsune 🦊

Uma raposa kitsune voando pelo espaço, com rastro, fundo animado e música chiptune, em
**7 estilos**, e um **minigame escondido** (*Kitsune à Deriva*) com itens, dificuldade e
velocidade que aumenta aos poucos. Feito por **Mr.Kitsune9**.

Roda no **Windows (de XP ao 11), Linux, macOS, Android (inclusive x86 e 32 bits), iPhone/iPad (iOS 12+), PortMaster, Nintendo Wii** e **PS4 (homebrew)**. Tudo é original e gerado por código:
as raposas são formas desenhadas pixel a pixel, as músicas são sintetizadas em tempo real,
e o repositório **não tem nenhum arquivo de arte ou áudio de terceiros**.

![estilos](preview/estilos.png)

## Baixar

Na aba **[Releases](../../releases)** (cada arquivo vem com `SHA256SUMS.txt` para conferir):

| Plataforma | Arquivo | Como usar |
|---|---|---|
| Windows | `Kon-Kon-Kitsune-windows.zip` | extraia tudo e abra `KonKonKitsune.exe` |
| Windows XP / Vista / 7 | `Kon-Kon-Kitsune-windows-old.zip` | extraia e abra `KonKonKitsune-xp.exe` (32 bits, sem DLLs) |
| macOS | `Kon-Kon-Kitsune-macos.zip` | extraia; no 1º uso clique com o botão direito > Abrir |
| iPhone / iPad (iOS 12+) | `Kon-Kon-Kitsune-ios.ipa` | sem assinatura: instale com [AltStore](https://altstore.io) ou Sideloadly |
| PortMaster | `Kon-Kon-Kitsune-portmaster.zip` | extraia em `/roms/ports` do portátil (aarch64); Select+Start sai |
| Nintendo Wii | `Kon-Kon-Kitsune-wii.zip` | copie a pasta `apps` para o cartão SD e abra no Homebrew Channel |
| Android 5.0+ | `Kon-Kon-Kitsune-android.apk` | celulares, tablets, 32 bits, x86 e emuladores; permita "fontes desconhecidas" |
| Linux | `Kon-Kon-Kitsune-linux.tar.gz` | precisa do pacote `libsdl2` instalado |
| PS4 | compile você mesmo (veja abaixo) | precisa de PS4 com homebrew |

Os arquivos são compilados **automaticamente pelo GitHub** (veja `.github/workflows/build.yml`)
direto deste código-fonte, sem passar por nenhum site de terceiros. Se preferir, compile você mesmo.
O APK é assinado com a chave de debug (serve para instalar direto, sem Play Store).

## Estilos

| # | Estilo | Corpo (no lugar do Pop-Tart) | Rastro | Fundo | Música |
|---|---|---|---|---|---|
| 1 | CLASSICA | onigiri | arco-íris | estrelas, lua crescente | lá menor, 144 BPM |
| 2 | FOGO | taiyaki | chama laranja que cintila | brasas subindo, sol se pondo | ré menor, 164 BPM, pulsante |
| 3 | SAKURA | dango (rosa, branco, verde) | chuva de pétalas | pétalas caindo, lua rosa | suave, 104 BPM |
| 4 | YOKAI | lanterna chōchin (a chama pisca) | kitsunebi azul e roxo | espíritos flutuando, lua azul | misteriosa, 92 BPM |
| 5 | CINCO CAUDAS | cristal estrela (brilha) | aurora com poeira de estrelas | estrelas, lua dourada | 128 BPM |
| 6 | NEON | núcleo de energia (pulsa) | listras synthwave tracejadas | grade e sol synthwave | arpejo com onda serra, 118 BPM |
| 7 | SANTUARIO | omamori (amuleto) | fita shide vermelha e branca em ziguezague | estrelas, pôr do sol | 100 BPM |

**Desenhar os seus próprios corpos:** os desenhos estão em `body_sprites.h`, em letras
(um caractere = um pixel, 22x14, `.` é vazio, `1`-`5` são as cores do corpo de cada estilo,
`o`/`w`/`d`... são as cores da raposa). É só editar as letras, salvar e rodar `make`.
O contorno escuro é feito sozinho.

## Controles

| Ação | Teclado | Controle (PS4 / Xbox) | Toque (celular) |
|---|---|---|---|
| Próximo / anterior estilo | Z ou setas ←→ · E / Q | X ou R1 / L1 | tocar na tela · botões `<` `>` |
| Pausa | C | Quadrado | botão de pausa |
| Créditos | V | Triângulo | botão `?` |
| Abrir/fechar o minigame | G ou Enter | Options | botão do jogo |
| Mover (no jogo) | setas ou WASD | direcional ou analógico | arrastar na metade esquerda |
| Começar / jogar de novo | Z ou Espaço | X | tocar na tela |
| Dificuldade (título / fim) | Q / E | L1 / R1 | botões `<` `>` |
| Idioma | L | L2 (PS4) · Back/Share (controle no PC) | botão do globo |
| Voltar / sair | ESC | Círculo | botão voltar do Android |
| Tela cheia (PC) | F11 ou Alt+Enter | | |

Os textos na tela mostram os botões do aparelho que você está usando: no teclado aparecem as teclas
(Z, C, V, ESC), no controle do PlayStation aparecem X, Quadrado, Triângulo e Círculo, no de Xbox
aparecem A, B, X e Y, e no celular os botões de toque. Ao trocar de aparelho, a tela muda na hora.

**Idiomas:** português, inglês, espanhol e francês (o do sistema ou do console é escolhido sozinho; o
botão de idioma troca). Os textos ficam em `kitsune_text.inc`, uma linha por texto: é só copiar uma
coluna e traduzir para adicionar outro idioma.

**Wii:** Wiimote na horizontal (D-pad move, 2 = ação), Classic Controller ou controle de GameCube; HOME sai.
**PortMaster:** Select + Start sai do jogo. **iPhone/iPad e Android:** controles na tela, em modo paisagem.

Os recordes (um por dificuldade) e o idioma são salvos em todas as plataformas: pasta de dados do usuário no PC e no celular,
`/data` no PS4, `%APPDATA%\KonKonKitsune` no Windows antigo e o cartão SD no Wii (`apps/KonKonKitsune/save.txt`).

## Minigame escondido: Kitsune à Deriva

Colete estrelas, desvie de asteroides e cometas, pegue corações (vida extra) e itens:
escudo, ímã, pontos x2, câmera lenta e explosão. A velocidade sobe com o tempo.
Três dificuldades (FACIL, NORMAL, DIFICIL) mudam a velocidade, as vidas, a quantidade de
obstáculos e a frequência dos itens (tabela `DIFS` em `kitsune_core.c`).

## Segredos da comemoração de 1 milhão de views

O app tem segredos escondidos (coroa dourada, telas falsas, clima, modos secretos...). A dica é só: **fuce tudo**. 🦊
No minigame, a partir de certas fases aparecem discos voadores, estrelas douradas, combos e chuvas de meteoros.
Tem um **Hall da Fama** nos créditos (aperte o botão de estilo/L1/R1 dentro dos créditos) que conta quantos você já achou.
Nos créditos também tem uma página de **personalizar** (raposas, rastros e **6 músicas** que você vai desbloqueando jogando e explorando).
O progresso (recordes, segredos, cosméticos, partidas) é salvo automaticamente em todas as plataformas.

## Compilar

**Testes do núcleo (sem SDL, só gera imagens e confere o áudio):**
```
make -f Makefile.host test
```

**PC (Linux / WSL2):**
```
sudo apt install build-essential libsdl2-dev
make -f Makefile.host run
```

**Windows:** instale o [MSYS2](https://www.msys2.org/) e abra o terminal "MSYS2 MINGW64" (`pacman -S mingw-w64-x86_64-gcc`).
Baixe o pacote **SDL2-devel-2.30.9-mingw.tar.gz** nas [releases do SDL](https://github.com/libsdl-org/SDL/releases/tag/release-2.30.9)
(use o SDL2 oficial: o `mingw-w64-x86_64-SDL2` do MSYS2 agora é uma camada sobre o SDL3 e pede `SDL3.dll`).
Depois de extrair, na pasta do projeto:
```
S=/caminho/para/SDL2-2.30.9/x86_64-w64-mingw32
gcc -O2 -I$S/include -I$S/include/SDL2 -o KonKonKitsune.exe main_sdl.c kitsune_core.c -L$S/lib -lmingw32 -lSDL2main -lSDL2 -mwindows -lm
cp $S/bin/SDL2.dll .
```

**Windows XP / Vista / 7 (32 bits):** em Linux/WSL2, `sudo apt install gcc-mingw-w64-i686` e use o comando do job
`windows-old` em `.github/workflows/build.yml` (usa `main_win32.c`, Win32 puro, sem SDL).

**Android:** `./android/build_apk.sh` (precisa de JDK 17 e do Android SDK/NDK; no GitHub Actions
já vem tudo pronto). Ele baixa o SDL2, monta o projeto e gera `dist/Kon-Kon-Kitsune-android.apk`
(ARM 32/64 bits e x86/x86_64).

**macOS e iPhone/iPad:** só em um Mac com Xcode: `./macos/build_macos.sh` e `./ios/build_ios.sh`
(geram `dist/Kon-Kon-Kitsune-macos.zip` e `dist/Kon-Kon-Kitsune-ios.ipa`, este sem assinatura).

**Wii:** com o [devkitPro](https://devkitpro.org) (devkitPPC + libogc): `make -f Makefile.wii package`
gera `dist/wii/apps/KonKonKitsune/`.

**PortMaster:** `gcc -O2 -o kon-kon-kitsune main_sdl.c kitsune_core.c $(sdl2-config --cflags --libs) -lm`
em um Linux aarch64 e copie junto com os arquivos de `portmaster/` (veja o job `portmaster` do workflow).

**PS4 (OpenOrbis + pacbrew):**
```
sudo apt install clang lld        # só se ainda não tiver
make prx     # uma vez: copia libc.prx, libSceFios2.prx e right.sprx do sample do toolchain
make sfo     # uma vez (e de novo se mudar o título)
make         # gera o .pkg
```
Se o seu toolchain estiver em outra pasta: `make OO_PS4_TOOLCHAIN=/outro/caminho`.
No PS4 o app não usa SDL: `main_ps4.c` lê o controle (`scePad`) e toca o som (`sceAudioOut`);
`ps4_video.c` escreve os pixels direto no VideoOut. Ele grava um log de diagnóstico em
`/data/kitsune-fly.log` (apague antes de cada teste).

## O que foi testado

- Núcleo: compila sem avisos, gera os 7 estilos e confere o áudio (sem clipar); o minigame joga
  sozinho com AddressSanitizer e UBSan sem erros. Testes rodam a cada commit no GitHub Actions.
- PS4: roda num PS4 real (testado pelo autor), com vídeo, som e o minigame.
- Windows: o jogo abriu num Windows 7 (bem modificado) do autor.
- Android, Linux, macOS, Windows antigo (XP/Vista/7), iPhone/iPad, PortMaster e Wii: **compilam no
  GitHub, mas ainda precisam de teste em aparelho real** (o Windows antigo só foi conferido por análise
  das DLLs que usa). Se algo falhar, abra uma [issue](../../issues) dizendo o aparelho e a versão do sistema.

## Arquivos

- `kitsune_core.c/.h` + `kitsune_core_2.inc`: raposa, estilos, música, cenário, minigame e desenho (não depende de plataforma; o `.inc` é a segunda metade do mesmo arquivo)
- `kitsune_text.inc`: todos os textos da tela (idiomas) e os nomes dos botões de cada aparelho
- `body_sprites.h`: os desenhos dos corpos, em letras (um caractere = um pixel); dá para redesenhar
- `main_sdl.c`: Windows, Linux, macOS, Android, iPhone/iPad e PortMaster (SDL2, teclado, controle e toque)
- `main_ps4.c`, `ps4_video.c/.h`, `Makefile`: PS4
- `main_win32.c`: Windows XP/Vista/7 (Win32 puro) · `main_wii.c`, `Makefile.wii`, `wii/`: Wii · `ios/`, `macos/`, `portmaster/`: pacotes dessas plataformas
- `android/`: script e arquivos do APK · `windows/`: recurso do ícone do `.exe`
- `test_host.c`, `Makefile.host`: testes · `tools/`: utilitários · `preview/`: imagens

## Créditos e aviso

Raposas, músicas e código: **Mr.Kitsune9**, com ideias e ajuda de **Gemini**, **ChatGPT** e **Claude**
(a melodia "KON POP" foi escrita com o Gemini). Inspirado no clima dos memes de bichinhos voadores
pelo espaço; este projeto **não usa nenhum personagem, arte ou música deles** e não tem
ligação com seus criadores. O PS4 aparece aqui apenas como plataforma de homebrew; este
projeto não é afiliado nem endossado pela Sony. O app usa [SDL2](https://libsdl.org) (licença zlib) nas
versões de PC, Mac, celular e PortMaster.

Código sob a licença [MIT](LICENSE).

Publicado aqui por causa da popularidade no X.
Cuidado: pode dar ataque de fofura e ter um vírus de nove caudas por aí (zoeira >w< )
