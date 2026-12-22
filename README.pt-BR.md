# Mugen-NX2

[English](README.md) | **Português**

Motor compatível com MUGEN, escrito em C++, para Nintendo Switch 2 (homebrew). Autor: MEGASLAVMAN.

**Este repositório tem só o código.** Personagens, cenários, sons, músicas e artes não estão incluídos.

## Modos

| Modo | Como funciona |
|---|---|
| Arcade | 7 adversários em sequência |
| Survival | Um round por adversário; a vida que sobra passa adiante, com 30% de recuperação |
| Versus | Jogador x jogador ou jogador x CPU |
| Watch | CPU x CPU |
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
| Y | a |
| X | b |
| R | c |
| B | x |
| A | y |
| L | z |
| - | start (dentro da luta) |
| + | Pausa |

Os golpes e especiais de cada personagem seguem o `.cmd` dele. Para defender, segure para trás.

## Estrutura no cartão SD

```
/switch/Mugen-NX2/
  Mugen-NX2.nro
  chars/      uma pasta por personagem
  stages/     arquivos .def e .sff dos cenários
  sound/      músicas dos cenários (.mp3)
  data/       fight.snd, fightfx.sff, fightfx.air, menu.mp3, menu.sff (opcional)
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

Somente MP3. As faixas repetem sozinhas.

## Limitações

- Sprites somente em **SFF v2** (MUGEN 1.0/1.1). Personagens e cenários antigos em SFF v1 não carregam.
- Música somente em MP3.
- É um motor próprio e ainda incompleto: alguns controllers do MUGEN são ignorados, e não há luta em equipe.

## Compilar

Precisa do devkitPro e da libounce. Depois: `./build.sh`.

`mkmenu.py` gera o `data/menu.sff` a partir das telas de um screenpack que você já tenha.

## Terceiros

- `source/minimp3.h`: [minimp3](https://github.com/lieff/minimp3), CC0.
- `source/font_data.hpp`: atlas gerado a partir da fonte DejaVu Sans Bold.

## Problemas comuns

- **Personagem não aparece:** confira se há um `.def` dentro da pasta dele e se o sprite é SFF v2. O `log.txt`, na pasta do jogo, registra os personagens que foram pulados.
- **Cenário não carrega:** o `.sff` precisa ser v2 e estar no caminho indicado pelo `.def`.
- **Sem música:** o arquivo precisa ser `.mp3`.
