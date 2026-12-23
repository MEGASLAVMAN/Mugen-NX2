# Changelog

## 1.28
- **EN:** The combo counter now adds each HitDef's `numhits`; state -3 no longer runs while a character uses another player's states (as in MUGEN), and a normal hit returns the target to its own states.
- **PT-BR:** O contador de combo agora soma o `numhits` de cada HitDef; o estado -3 não roda mais enquanto o personagem usa os estados de outro jogador (como no MUGEN), e um golpe comum devolve o alvo aos próprios estados.

## 1.27
- **EN:** Shorter wait on the VS screen: only the sprites needed at the start are preloaded; each later round's announcement loads when that round starts.
- **PT-BR:** Menos espera na tela VS: só o que é preciso no começo é pré-carregado; o anúncio de cada round seguinte carrega quando o round começa.

## 1.26
- **EN:** Character fixes found on both Shadows: effects no longer drawn far from the character (frame offsets now scale with the sprite); a HitDef with `numhits = 0` now hits; when a state is defined twice the first one is used (full ultimate cinematic); the attacker's negative states no longer run on the opponent during custom states.
- **PT-BR:** Correções de personagem vistas nos dois Shadow: efeitos não são mais desenhados longe do personagem (o deslocamento do quadro agora acompanha a escala); HitDef com `numhits = 0` passa a acertar; quando um estado está repetido vale o primeiro (cena completa do ultimate); os estados negativos de quem ataca não rodam mais no adversário durante estados especiais.

## 1.25
- **EN:** Scrolling screen-fixed backgrounds of specials now cover the whole widescreen (seen on Shadow).
- **PT-BR:** Os fundos que rolam nos especiais agora cobrem a tela larga inteira (visto no Shadow).

## 1.24
- **EN:** Team fights in Turns mode (2 to 4 per side). Fixes: victory portrait drifting after the first match; screen-fixed effects no longer enlarged by `Zoom` (planet scene and cut-ins); old loading text no longer flashes before the VS screen; curly apostrophes and quotes in character texts.
- **PT-BR:** Luta em equipe no modo Turns (2 a 4 por lado). Correções: retrato da vitória saindo do lugar depois da primeira luta; efeitos presos na tela não são mais ampliados pelo `Zoom` (cena do planeta e cortes com o rosto); o "carregando" antigo não pisca mais antes da tela VS; apóstrofos e aspas curvas nos textos dos personagens.

## 1.23
- **EN:** MUGEN select screen (characters and stage) from `system.def`/`select.def`. Victory Screen fixes: font alignment, frame transparency and scale, stage music kept when the screen is off.
- **PT-BR:** Tela de seleção do MUGEN (personagens e cenário) pelo `system.def`/`select.def`. Correções na tela de vitória: alinhamento das fontes, transparência e escala dos quadros, música da fase mantida quando a tela está desligada.

## 1.22
- **EN:** The custom result screen was removed; the match now ends like in MUGEN. Optional `[Victory Screen]` from `system.def`.
- **PT-BR:** A tela de resultado própria foi removida; a luta agora termina como no MUGEN. `[Victory Screen]` opcional pelo `system.def`.

## 1.21
- **EN:** MUGEN versus screen while the match loads, read from `system.def`. `select.def` now sets the order, stage and music of characters.
- **PT-BR:** Tela VS do MUGEN enquanto a luta carrega, lida do `system.def`. O `select.def` agora define a ordem, o cenário e a música dos personagens.

## 1.20
- **EN:** OGG Vorbis music is now supported (stages, menus and storyboards).
- **PT-BR:** Agora o motor toca música OGG Vorbis (cenários, menus e storyboards).

## 1.19
- **EN:** `ForceFeedback` now vibrates the controller (needs testing on the console).
- **PT-BR:** O `ForceFeedback` agora vibra o controle (precisa ser testado no console).

## 1.18
- **EN:** Round, KO and time over announcements are loaded with the match, to avoid a pause in the middle of the game.
- **PT-BR:** Os anúncios de round, KO e tempo esgotado são carregados junto com a luta, para evitar uma parada no meio do jogo.

## 1.17
- **EN:** A Helper's `size.xscale`/`size.yscale` no longer shrinks its attack boxes (same rule as MUGEN). Fixes falling attacks that did no damage.
- **PT-BR:** O `size.xscale`/`size.yscale` de um Helper não encolhe mais a área de dano (mesma regra do MUGEN). Corrige golpes que caem do céu e não davam dano.

## 1.16
- **EN:** Upcoming frames of effects and attacks are decoded one per frame before they appear, to reduce stutter in special moves. The log now records frame work time and sprite decoding time.
- **PT-BR:** Os próximos quadros de efeitos e golpes são decodificados um por vez antes de aparecerem, para reduzir engasgos nos especiais. O log agora registra o tempo de cada quadro e o tempo de decodificação dos sprites.

## 1.15

### English
- Both analog sticks now work in menus and fights (menus only read the D-pad before)
- Y and X now attack on characters whose normal moves use only a, b, c: Y = a, X = b, B = a, A = b, L = c; their x/y specials are on ZR/ZL. Characters with x/y normal attacks keep the standard layout
- `PosSet` x and the `Pos`/`ScreenPos` x triggers are now relative to the screen, as in MUGEN (fixes a full-screen cutscene drawn off to one side)
- Special-move backgrounds made for 4:3 are stretched to the edges of the wide screen
- During cutscenes, both Y and X skip ("Press x to skip")

### Português
- Os dois analógicos funcionam nos menus e na luta (antes os menus só liam os botões de direção)
- Y e X agora atacam nos personagens cujos golpes normais usam só a, b, c: Y = a, X = b, B = a, A = b, L = c; os especiais de x/y ficam no ZR/ZL. Quem tem golpe normal em x/y continua no layout padrão
- O x do `PosSet` e dos gatilhos `Pos`/`ScreenPos` agora conta a partir da tela, como no MUGEN (corrige cena em tela cheia deslocada para um lado)
- Fundos de especial feitos para 4:3 são esticados até as bordas da tela larga
- Nas cenas, Y ou X pulam ("Press x to skip")

## 1.14

### English
- Storyboards: logo, character intro/ending in Arcade, game over and end screen (converted `.mp3` next to the `.ogg`; create `data/nologo` to skip the logo)
- New layout: attacks on Y/X/B/A, c on L, z on R, two-button specials on ZR (x+y) and ZL (a+b)
- Fixed the − button doing nothing in fights
- Fixed noise when many sounds play together (limiter) and audio buffers left behind after loading
- Fixed a second copy of the character appearing on knockdown (`anim = F(...)` expressions)
- Helpers now receive `size.*` values (fixes body-shaped copies in place of effects) and keep invisibility/transparency during hit pause
- Move list shows attack / special / super with names
- Basic animations are prepared before the fight, to reduce stutters; `-O3` build

### Português
- Storyboards: logo, abertura/final do personagem no Arcade, game over e tela final (`.mp3` convertido ao lado do `.ogg`; crie `data/nologo` para pular o logo)
- Novos botões: ataques em Y/X/B/A, c no L, z no R, especiais de dois botões no ZR (x+y) e ZL (a+b)
- Corrigido o botão − que não fazia nada na luta
- Corrigido o ruído quando vários sons tocam juntos (limitador) e os buffers de áudio que ficavam para trás após carregamentos
- Corrigida a segunda cópia do personagem que aparecia ao ser derrubado (expressões `anim = F(...)`)
- Ajudantes agora recebem os valores `size.*` (corrige cópias do corpo no lugar de efeitos) e mantêm invisível/transparência na pausa do impacto
- A lista de golpes mostra ataque / especial / super com o nome
- Animações básicas preparadas antes da luta, para reduzir travadinhas; compilação `-O3`

## 1.13

### English
- Each character now shows its own victory quote (`[Quotes]`); the generic one is used when it has none
- `ReversalDef` (counter moves), `Zoom`, `Offset`, `GameMakeAnim` and `MakeDust`
- Fixed a runaway helper spawn that could exhaust memory (Emilia_Justina intro)
- Helpers no longer run states -3/-2 (state -1 only with `keyctrl`), as in MUGEN
- Fixed `TimeMod` / `AnimElem` triggers followed by `&&`
- `AuthorName` trigger; name comparisons ignore case
- Helper names restored (broken in 1.12)

### Português
- Cada personagem mostra a própria frase de vitória (`[Quotes]`); a genérica só aparece quando ele não tem
- `ReversalDef` (contra-ataques), `Zoom`, `Offset`, `GameMakeAnim` e `MakeDust`
- Corrigida a criação sem parar de ajudantes que podia esgotar a memória (intro da Emilia_Justina)
- Ajudantes não rodam mais os estados -3/-2 (o -1 só com `keyctrl`), como no MUGEN
- Corrigidos os gatilhos `TimeMod` / `AnimElem` seguidos de `&&`
- Gatilho `AuthorName`; comparação de nomes sem diferenciar maiúsculas
- Nomes dos ajudantes de volta (quebrados na 1.12)

## 1.12

### English
- Ikemen-style pause menu with move list, character change and main menu
- Any attack button (or −) skips the character intros
- L = x+y, ZL = a+b, analog stick read in 8 equal directions
- Smaller win message
- `noBG`, `noFG` and `nobardisplay` (AssertSpecial) are now honoured
- Explods with `postype` left/right/front/back are placed on the screen, as in MUGEN
- MUGEN-like PlayerID (P1 = 56): the P1/P2 marker no longer turns into a copy of the character
- Newly created helpers run on the same frame
- Fixed transparency blending on the console

Needs the `data/Lifebar` folder from your pack on the SD card.

### Português
- Menu de pausa no estilo Ikemen, com lista de golpes, troca de personagem e menu principal
- Qualquer botão de ataque (ou −) pula a introdução dos personagens
- L = x+y, ZL = a+b, direcional analógico em 8 direções iguais
- Mensagem de vitória menor
- `noBG`, `noFG` e `nobardisplay` (AssertSpecial) agora funcionam
- Explods com `postype` left/right/front/back aparecem na posição de tela, como no MUGEN
- PlayerID como no MUGEN (P1 = 56): o marcador P1/P2 não vira mais uma cópia do personagem
- Helper recém-criado roda no mesmo quadro
- Mistura de transparência corrigida no console

Requer a pasta `data/Lifebar` do seu pacote no cartão SD.
