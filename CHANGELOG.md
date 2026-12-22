# Changelog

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
