# Mugen-NX2

[English](README.md) | **Português**

Motor compatível com MUGEN, escrito em C++, para Nintendo Switch 2 (homebrew). Autor: MEGASLAVMAN.

**Este repositório tem só o código.** Personagens, cenários, sons, músicas e artes não estão incluídos.

## Novidades (1.25 a 1.28)

- **Contador de combo (1.28):** soma o `numhits` de cada HitDef.
- **Estados especiais (1.28):** o estado -3 não roda mais enquanto o personagem usa os estados de outro jogador (como no MUGEN), e um golpe comum devolve o alvo aos próprios estados.
- **Tela VS mais rápida (1.27):** só o que é preciso no começo é pré-carregado; o anúncio de cada round seguinte carrega quando o round começa.
- **Correções de personagem (1.26):** efeitos não são mais desenhados longe do personagem; HitDef com `numhits = 0` passa a acertar; quando um estado está repetido vale o primeiro; os estados negativos de quem ataca não rodam mais no adversário.
- **Tela larga (1.25):** os fundos que rolam nos especiais agora cobrem a tela inteira.

Histórico completo: [CHANGELOG.md](CHANGELOG.md).

## Modos

| Modo | Como funciona |
|---|---|
| Arcade | 7 adversários em sequência |
| Survival | Um round por adversário; a vida que sobra passa adiante, com 30% de recuperação |
| Versus | Jogador x jogador ou jogador x CPU |
| Watch | CPU x CPU |
| Equipe (Turns) | No Arcade, Versus e Watch: cada lado escolhe de 2 a 4 lutadores, que lutam um por vez; quem vence continua com a vida que sobrou |
| Treino | Boneco parado, com vida e barra recarregando |
| Opções | Dificuldade, tempo, vida, rounds e volumes (salvas em `options.cfg`) |

## O que você precisa

- Um Switch 2 que já rode homebrew (hbmenu).
- Seus próprios personagens, cenários e arquivos de `data/` (de um pacote MUGEN/Ikemen que você tenha).

## Instalação

1. Baixe o `Mugen-NX2.nro` em [Releases](https://github.com/MEGASLAVMAN/Mugen-NX2/releases/latest) (ou compile, veja **Compilar**).
2. Copie para `/switch/Mugen-NX2/` no cartão SD.
3. Coloque ao lado as pastas `chars/`, `stages/`, `sound/` e `data/`.
4. Abra o **Mugen-NX2** pelo hbmenu.

Ao copiar por FTP, feche o servidor FTP antes de abrir o jogo.

## Controles

### Menus

| Botão | Ação |
|---|---|
| Direcional ou analógico esquerdo | Escolher |
| A | Confirmar |
| B | Voltar |
| L / R | Trocar a cor do personagem |
| + | No Versus, com 2 controles: alternar o adversário entre CPU e jogador 2 |

### Luta

| Switch 2 | Botão no MUGEN |
|---|---|
| Direcional ou analógico esquerdo | Andar, pular, agachar |
| B | a |
| A | b |
| L | c |
| Y | x |
| X | y |
| R | z |
| ZR | x + y juntos (especial) |
| ZL | a + b juntos (especial) |
| - | start (dentro da luta) |
| + | Pausa |
| Qualquer botão de ataque ou − na introdução | Pular a introdução dos personagens |

Nos personagens cujos golpes normais usam só a, b, c (a maioria do pacote testado), Y = a e X = b, com os especiais no ZR/ZL. Nos demais, os ataques ficam em Y, X (x, y) e B, A (a, b), com z no R e c no L; ZR e ZL soltam os especiais de dois botões. No Eugeo, ◀ ▶ na introdução trocam a cor e − confirma. A Megumin não tem golpes normais: segure − para carregar energia e use ↓ + B, A ou L; com a barra cheia, Y solta a Explosão.

Os golpes e especiais de cada personagem seguem o `.cmd` dele. Para defender, segure para trás. O analógico esquerdo tem oito direções iguais, o que facilita a meia-lua.

O menu de pausa tem Continuar, Lista de golpes (montada a partir do `.cmd` do personagem, com os botões do Switch), Trocar personagem, Menu principal e Sair.

Músicas: cada cenário toca a sua; o menu usa `data/menu.mp3`, a seleção `data/select.mp3` e a tela de vitória `data/win.mp3`.

## Como funciona

**1. Ao abrir.** O jogo lê as pastas `chars/` e `stages/`, pega o nome de cada personagem no `.def` e o retrato no arquivo de sprites, e carrega as opções salvas. Por isso o conteúdo novo aparece sem editar lista nenhuma.

**2. Ao carregar uma luta.** Ele lê os arquivos que o `.def` de cada personagem indica:

| Arquivo | O que tem |
|---|---|
| `.def` | Nome e lista dos outros arquivos |
| `.sff` | Sprites e paletas |
| `.air` | Animações e áreas de colisão |
| `.cmd` | Comandos de botões dos golpes |
| `.cns` / `.st` | Estados: como cada golpe se comporta |
| `.snd` | Sons e vozes |

O `.def` do cenário define as camadas do fundo e a música.

**3. A luta.** O jogo avança um passo a cada atualização da tela. Há uma intro curta (no máximo uns 5 segundos) e depois você assume o controle. A CPU segue a dificuldade escolhida em Opções.

**4. Imagem e som.** O desenho usa OpenGL ES 3. Os efeitos sonoros e a música MP3/OGG são misturados em uma thread separada.

**O código** (`source/`): `data.hpp` lê os arquivos, `expr.hpp` calcula os triggers do MUGEN, `fight.hpp` executa os estados, `game.hpp` cuida dos rounds e da câmera, `ui.hpp` dos menus, `gfx_*.hpp` do desenho, `sff.hpp` dos sprites, `snd.hpp` do áudio e `main.cpp` da parte do Switch.

## Estrutura no cartão SD

```
/switch/Mugen-NX2/
  Mugen-NX2.nro
  chars/      uma pasta por personagem
  stages/     arquivos .def e .sff dos cenários
  sound/      músicas dos cenários (.mp3 ou .ogg)
  data/       Lifebar/ (barra usada pelo system.def), fight.def, fight.snd, common.snd, fightfx.sff, fightfx.air, menu.mp3, menu.sff (opcional)
```

## Adicionar personagens

1. Copie a pasta do personagem para `chars/`, por exemplo `chars/Fulano/`.
2. O ideal é o arquivo principal ter o mesmo nome da pasta (`Fulano/Fulano.def`). Sem ele, o jogo usa o primeiro `.def` que encontrar.
3. Abra o jogo. Não é preciso editar o `select.def`.

## Adicionar cenários

Copie o `.def` e o `.sff` do cenário para `stages/`, mantendo os caminhos que o `.def` usa. Ele aparece na lista de cenários.

## Adicionar músicas

**Música do cenário**

1. Copie o `.mp3` para `sound/`, por exemplo `sound/minha-musica.mp3`.
2. Abra o `.def` do cenário num editor de texto e coloque:

```
[Music]
bgmusic = sound/minha-musica.mp3
```

O caminho é contado a partir de `/switch/Mugen-NX2/`.

**Música do menu:** substitua `data/menu.mp3`, mantendo o nome.

MP3 ou OGG Vorbis. As faixas repetem sozinhas. As músicas de menu também podem ser `.ogg`.

**Barra de luta, narrador e sons:** a barra é lida do próprio pacote (`data/Lifebar/fight.def` ou `data/fight.def`): vida e faixa de dano, barra de poder, retratos, nomes, tempo, contador de combo, marcas de vitória, animações de round e K.O., tempos da introdução e voz do narrador. Os sons de golpe vêm do `common.snd` dela e as vozes do `.snd` de cada personagem, como no MUGEN.

## Como editar, igual no MUGEN

- `data/select.def`: ordem dos personagens e cenários, o cenário de cada personagem (usado no Arcade) e `music=`. Pastas que não estiverem na lista entram no fim.
- `data/system.def`: a tela VS mostrada enquanto a luta carrega (`[VS Screen]`, `[VersusBG]`, `vs.bgm`). Um botão pula. Precisa de `system.def` e `system.sff` em `data/`.
- Depois da luta o jogo segue direto, como no MUGEN. A `[Victory Screen]` só aparece com `enabled = 1`.
- A tela de seleção de personagem e cenário segue `[Select Info]` e `[SelectBG]`: grade, cursores, retratos grandes, nomes e linha do cenário.

## Limitações

É um motor próprio e ainda incompleto. O que falta:

**Arquivos**
- Sprites em **SFF v1** (WinMUGEN) ou **SFF v2** (MUGEN 1.0/1.1), a partir da versão 1.9. Personagens antigos também podem precisar do `common1.cns` do MUGEN na própria pasta ou em `data/` (não incluído).
- Música somente em MP3 ou OGG Vorbis.
- Scripts próprios do Ikemen GO (ZSS e Lua) não são lidos.

**Efeitos e golpes**
- A vibração (`ForceFeedback`) é nova e ainda precisa ser testada no console.
- `ReversalDef`, `Zoom`, `Offset`, `GameMakeAnim` e `MakeDust` são novos e ainda não foram comparados com o MUGEN de verdade.
- Alguns efeitos podem aparecer diferentes do MUGEN original.
- As barras de guarda e de atordoamento não são desenhadas.
- Tela larga: os lutadores andam na área central 4:3, e os fundos grandes de especial feitos para 4:3 são esticados até as bordas.

**Modos e conteúdo**
- Luta em equipe só no modo Turns: ainda sem Simul nem cooperativo.
- Sem jogo online.
- Os storyboards tocam no Arcade (abertura/final do personagem, game over), mas nenhum personagem do pacote Isekai Battle tem os próprios. Só música em MP3 ou OGG.

## Compilar

Precisa do devkitPro e da libounce. Depois: `./build.sh`.

`mkmenu.py` gera o `data/menu.sff` a partir das telas de um screenpack que você já tenha.

## Terceiros

- `source/minimp3.h`: [minimp3](https://github.com/lieff/minimp3), CC0.
- `source/stb_vorbis.inc`: [stb_vorbis](https://github.com/nothings/stb), domínio público / MIT.
- `source/font_data.hpp`: atlas gerado a partir da fonte DejaVu Sans Bold.

## Problemas comuns

- **Personagem não aparece:** confira se há um `.def` e um `.sff` válido dentro da pasta dele. O `log.txt`, na pasta do jogo, registra os personagens que foram pulados.
- **Personagem antigo não reage a golpes ou fica parado:** coloque o `common1.cns` do MUGEN na pasta `data/`.
- **Cenário não carrega:** o `.sff` precisa ser v2 e estar no caminho indicado pelo `.def`.
- **Sem música:** o arquivo precisa ser `.mp3` ou `.ogg`.
