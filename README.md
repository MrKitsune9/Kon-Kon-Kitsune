# Kitsune Fly

Uma raposa kitsune voando pelo espaço com rastro, fundo animado, contador de tempo
de voo e música chiptune, em **6 estilos**. Tudo original, feito por
**Mr.Kitsune9**: as raposas são geradas por código, as músicas são sintetizadas por
código e não há nenhum arquivo de arte ou áudio de terceiros.

## Estilos

Cada estilo muda a raposa, o rastro, o fundo, o astro do céu e a música.

| # | Estilo | Raposa | Rastro | Fundo | Música |
|---|---|---|---|---|---|
| 1 | CLASSICA | laranja | fita de aurora | estrelas, lua crescente | lá menor, 144 BPM |
| 2 | FOGO | laranja-brasa | chama que cintila | brasas subindo, sol se pondo | ré menor, 164 BPM, pulsante |
| 3 | SAKURA | rosada | fita pastel | pétalas caindo, lua rosa | suave, 104 BPM |
| 4 | YOKAI | branca, 3 caudas azuis | orbes de fogo-fantasma | espíritos flutuando, lua azul | misteriosa, 92 BPM |
| 5 | CINCO CAUDAS | dourada, 5 caudas | duas fitas entrelaçadas | estrelas, lua dourada | 128 BPM |
| 6 | NEON | magenta e ciano | duas fitas neon | grade e sol estilo synthwave | arpejo com onda serra, 118 BPM |

Para colocar a sua fursona: cada estilo é uma entrada na lista `STYLES` no topo de
`kitsune_core.c` (cores, número de caudas, céu, rastro e música). Me mande a
descrição dela e eu crio um estilo novo.

## Minigame escondido

Aperte **Options** (no PC, a tecla **G**) para abrir. Nada na tela do passeio avisa que ele existe.

Você é a raposa, e o estilo que estava ativo vira o visual do jogo (raposa, rastro, fundo, música).
Colete estrelas, desvie dos asteroides e dos cometas e tente fazer o maior número de pontos.

- **3 vidas.** Ao levar uma batida você fica piscando e invulnerável por um instante. Corações dão uma vida extra (máximo 5).
- **Fases:** a cada 150 pontos a velocidade e a quantidade de obstáculos aumentam. Cometas rápidos aparecem a partir da fase 2 e asteroides que se mexem, a partir da fase 3.
- **Pontos:** 10 por estrela, mais alguns por segundo de sobrevivência. O recorde vale enquanto o app estiver aberto (ainda não é salvo no console).

| Controle PS4 | Teclado (PC) | No jogo |
|---|---|---|
| Direcional ou analógico esquerdo | Setas ou WASD | Mover |
| X | Z | Começar / jogar de novo |
| Quadrado | C | Pausa |
| L1 / R1 | (nenhuma) | Trocar de estilo |
| Círculo ou Options | ESC ou G | Voltar ao passeio |

## Controles

| Controle PS4 | Teclado (PC) | Ação |
|---|---|---|
| X, direcional direita ou R1 | Z ou seta direita | Próximo estilo |
| Direcional esquerda ou L1 | Seta esquerda | Estilo anterior |
| Quadrado | C | Pausa (para visual e som) |
| Triângulo | V | Mostrar/fechar créditos |
| Círculo | ESC | Sair |

## O que foi testado e o que não foi

- **Testado:** o núcleo (`kitsune_core.c`) compila sem avisos e gera os frames e o
  áudio dos 6 estilos (sem clipar). As imagens em `preview/` saíram desse teste.
- **Testado:** o minigame joga sozinho por 2 minutos sem erro de memória (AddressSanitizer e
  UBSan), com coleta de estrelas, colisões, fim de jogo, reinício e áudio sem estourar.
- **Não testado aqui:** o `main_sdl.c` rodando de verdade (o ambiente de montagem não tem SDL2;
  a parte nova, de Options, analógico e jogo, só teve a sintaxe conferida). O build do PS4 foi
  feito por você no WSL2.

## Testar no PC (WSL2)

```
sudo apt install build-essential libsdl2-dev
make -f Makefile.host test   # gera imagens de todos os estilos e confere o áudio
make -f Makefile.host run    # abre a janela e toca
```

Se abrir a janela no WSL2 sem som, é normal em alguns setups; o visual já
confirma que o front-end funciona.

## Compilar para PS4 (OpenOrbis + pacbrew)

Já foi compilado e gerou o `.pkg` no WSL2 com o toolchain em `/opt/pacbrew/ps4/openorbis`:

```
sudo apt install clang lld        # só se ainda não tiver
make sfo     # cria sce_sys/param.sfo (uma vez)
make         # gera IV0000-KFLY00001_00-KITSUNEFLY000000.pkg
```

Se o seu toolchain estiver em outra pasta: `make OO_PS4_TOOLCHAIN=/outro/caminho`.

O Makefile já traz os ajustes que o pacbrew pediu: SDL2 em `usr/`, `-DSDL_BYTEORDER=1234`
(o cabeçalho do SDL pede um `sys/endian.h` que o toolchain não tem), a lista de bibliotecas do
`sdl2.pc` e o modo `DOTNET_SYSTEM_GLOBALIZATION_INVARIANT` para o PkgTool não exigir a ICU.

Ainda não confirmado no console: como o app se comporta rodando no PS4 (tela, som e controle).
Se algo falhar, o primeiro suspeito é o SDL2 do PS4 (criação do renderer, áudio ou leitura do controle).

## Arquivos

- `kitsune_core.c/.h`: raposa, rastro, estrelas, HUD, créditos, música e o minigame
- `main_sdl.c`: janela, controle e som (SDL2)
- `test_host.c`: gera imagens e confere o áudio dos estilos no PC, sem SDL; também joga o minigame sozinho (entradas aleatórias) e confere coleta, colisão, fim de jogo e reinício
- `Makefile`: PKG do PS4 · `Makefile.host`: PC
- `sce_sys/icon0.png`: ícone 512x512
- `tools/ppm2png.py`: converte as imagens de teste em PNG

## Créditos

Raposas, músicas e código: Mr.Kitsune9. Inspirado no clima dos memes de bichinhos
voadores, sem usar nenhum personagem, arte ou música deles.
Publicado aqui por causa da popularidade no X
Cuidado: Pode dar ataque de fofura e ter um virus de nove caudas por ai (zoeira >w< )
