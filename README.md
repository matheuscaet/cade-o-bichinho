# 🦁 Cadê o Bichinho?

Jogo de toque para **crianças pequenas (a partir de 1 ano e meio)** na placa **ESP32 com tela touch de 2.8"** (ESP32-2432S028, a "Cheap Yellow Display").
Ela toca no bichinho certo, acha os bichos escondidos, conhece as letras e brinca à vontade. O jogo **fala** cada pergunta em português.

![Demonstração do jogo](docs/demo.gif)

> As imagens vêm do simulador do projeto, que roda no PC o **mesmo código** do ESP32. A legenda embaixo mostra o que o jogo fala, e o círculo mostra onde o dedinho tocou.

<details>
<summary><b>Todas as telas</b></summary>

![Telas do jogo](docs/telas.png)

</details>

## Pensado para 1 a 3 anos

- **Fala tudo:** a criança ainda não lê, então cada pergunta é falada ("Cadê o leão?"). Dá para **gravar a voz do papai ou da mamãe** no cartão microSD.
- **Alvos enormes:** só 2 opções por tela no começo, cada uma ocupando metade da tela. No modo automático, o jogo passa para 3 opções depois de 4 acertos seguidos, e volta para 2 se ficar difícil.
- **Errar não tem castigo:** quando ela toca no errado, o bichinho balança, o jogo diz o nome dele ("Esse é o sapo") e o certo pula para dar a dica. Errar também ensina.
- **Muita festa no acerto:** estrelinhas, musiquinha, elogio, o nome e o som do bicho ("Isso! É o cavalo, pocotó!").
- **Dica automática:** se ela ficar 8 segundos sem acertar, o jogo pergunta de novo e o certo pula.
- **Toque leve:** o touch da placa é resistivo e dedinho aperta fraco, então a sensibilidade é ajustável.
- **Tempo de tela:** um limite opcional (15 min por padrão). Quando acaba, aparece "Hora de descansar" e a tela apaga.
- **Difícil de sair sem querer:** voltar ao menu pede **segurar** a casinha. O menu dos pais fica no botão BOOT.

## Os 6 jogos

> **Sem alto-falante?** O jogo já vem assim: o menu mostra 5 jogos, e cada pergunta aparece escrita na tela. O "Quem faz esse som?" fica escondido até você ligar um alto-falante. Depois, mude `JOGO_DE_SOM` para `1` no começo de `jogo.cpp` (logo acima de `montarMenu`) e grave de novo.

| Ícone | Jogo | Como funciona |
|---|---|---|
| 🎈 | **Toca e brinca** | 4 bichinhos: tocou, ele pula e faz o som dele. Ensina que tocar faz algo acontecer, ótimo para começar. |
| 🦁 | **Cadê o bichinho?** | "Cadê o leão?": ela toca no certo entre 2 ou 3. |
| 🐮🎵 | **Quem faz esse som?** | Toca "muuu" e ela acha quem faz. |
| 🌳 | **Esconde-esconde** | 3 arbustos com bichos escondidos (um pedacinho aparece de dica). Tocou, "Achou!". |
| 🅰️ | **Cadê a letra?** | "Cadê a letra A?". No acerto aparece "A de abelha" com o desenho. |
| 🐘 | **Grande e pequeno** | O mesmo bicho grandão e pequenininho: "Cadê o grandão?". |

São 20 bichinhos (leão, gato, cachorro, vaca, porquinho, pato, galinha, cavalo, ovelha, macaco, elefante, girafa, peixinho, passarinho, sapo, coelho, urso, tartaruga, borboleta e abelha) e 13 letras ligadas a eles (A de abelha, B de borboleta, C de cachorro...).

## O que você precisa

- Placa **ESP32-2432S028** (CYD 2.8", com ESP32 clássico)
- **Alto-falante** pequeno de 8 Ω (1 a 3 W) com conector **JST 1.25 mm de 2 pinos**, ligado no conector **SPEAK** da placa
- *(Opcional)* **cartão microSD**, para gravar a sua própria voz
- *(Recomendado)* uma **caixinha**: a placa tem componentes expostos e criança leva tudo à boca. Há vários modelos de case para a "CYD" para imprimir em 3D.

## Instalação (Arduino IDE)

1. Em *Ferramentas → Placa → Gerenciador de Placas*, instale **esp32** da **Espressif**. Funciona com a versão 2.x e com a 3.x.
2. Em *Ferramentas → Gerenciar Bibliotecas*, instale **LovyanGFX** (de lovyan03).
3. Abra `firmware/CadeOBichinho/CadeOBichinho.ino`.
4. Em *Ferramentas*, escolha:
   - **Placa:** ESP32 Dev Module
   - **Partition Scheme:** **Huge APP (3MB No OTA/1MB SPIFFS)**. Os desenhos e as falas ficam dentro do firmware. Ele até cabe no esquema padrão (97%), mas fica sem folga.
5. Selecione a porta e clique em **Carregar**. Se não conectar, segure o botão **BOOT** enquanto aparece "Connecting...".

### Primeira vez: calibração do touch

A tela está configurada para o chip **ST7789**, o que veio na placa testada. Se a sua placa mostrar a imagem embaralhada ou preta, ela pode ter outro chip: em `display_config.h`, mude `DISPLAY_VARIANTE` para `-1`. Na próxima vez que ligar, aparece um **teste de tela**: toque na tela quando ela estiver certa, ou aperte **BOOT** para tentar a próxima de 12 configurações. Depois fixe em `DISPLAY_VARIANTE` o número que o Monitor Serial mostrar.

Na primeira vez que ligar, aparece a calibração. **Com a caneta**, segure no centro de cada um dos 3 alvos. Se o toque sair no lugar errado depois, refaça pelo menu dos pais.

## Para os pais

| O que | Como |
|---|---|
| **Menu dos pais** | Botão **BOOT** da placa, ou segurar o **canto superior direito** por 5 s |
| Voltar ao menu de jogos | Segurar a **casinha** (canto superior esquerdo) por 1,5 s |
| Acordar depois do "Hora de descansar" | Botão **BOOT** |
| Restaurar configurações de fábrica | Segurar **BOOT** enquanto liga a placa |

No menu dos pais:
- **Volume:** de 0 a 10.
- **Brilho:** de 1 a 5.
- **Toque leve:** de 1 (precisa apertar forte) a 5 (toque bem leve). Se o toque não estiver registrando, aumente. Se aparecerem toques fantasmas, diminua.
- **Escolhas:** `auto` (começa com 2 e passa para 3), `2` ou `3`.
- **Tempo:** limite de uso de 5 a 60 minutos, ou `livre` (sem limite).
- **Calibrar toque**.

Depois de 3 minutos sem toque, a tela escurece sozinha, e um toque acende de novo.

## Grave a sua voz 🎙️

As falas que vêm no jogo são de uma voz sintética. Ela funciona, mas **a voz de quem a criança ama prende muito mais a atenção**. Para trocar:

1. Formate um cartão microSD em **FAT32** e crie a pasta **`/sons`**.
2. Grave cada fala no celular e converta para **WAV PCM mono** (8 ou 16 bits, qualquer taxa). Com o [Audacity](https://www.audacityteam.org/) é só *Exportar → WAV*. Com o ffmpeg:
   ```bash
   ffmpeg -i gravacao.m4a -ac 1 -ar 22050 -sample_fmt s16 leao.wav
   ```
3. Salve com o nome exato da tabela abaixo. Só troca o que você gravar: o resto continua com a voz que vem no jogo.

As frases são **montadas em pedaços**: "Cadê o" + "leão", "Isso!" + "É o" + "leão" + som do leão. Por isso cada pedaço é um arquivo. Grave os nomes curtinhos, sem o artigo.

<details>
<summary><b>Nomes dos arquivos</b></summary>

**Bichinhos**

| Bichinho | nome | som do bicho |
|---|---|---|
| leão | `leao.wav` | `som_leao.wav` |
| gato | `gato.wav` | `som_gato.wav` |
| cachorro | `cachorro.wav` | `som_cachorro.wav` |
| vaca | `vaca.wav` | `som_vaca.wav` |
| porquinho | `porco.wav` | `som_porco.wav` |
| pato | `pato.wav` | `som_pato.wav` |
| galinha | `galinha.wav` | `som_galinha.wav` |
| cavalo | `cavalo.wav` | `som_cavalo.wav` |
| ovelha | `ovelha.wav` | `som_ovelha.wav` |
| macaco | `macaco.wav` | `som_macaco.wav` |
| elefante | `elefante.wav` | `som_elefante.wav` |
| girafa | `girafa.wav` | — |
| peixinho | `peixe.wav` | `som_peixe.wav` |
| passarinho | `passarinho.wav` | `som_passarinho.wav` |
| sapo | `sapo.wav` | `som_sapo.wav` |
| coelho | `coelho.wav` | — |
| urso | `urso.wav` | `som_urso.wav` |
| tartaruga | `tartaruga.wav` | — |
| borboleta | `borboleta.wav` | — |
| abelha | `abelha.wav` | `som_abelha.wav` |

**Frases**

| Arquivo | Fala |
|---|---|
| `cade_o.wav` | Cadê o |
| `cade_a.wav` | Cadê a |
| `esse_e_o.wav` | Esse é o |
| `essa_e_a.wav` | Essa é a |
| `e_o.wav` | É o |
| `e_a.wav` | É a |
| `cade_letra.wav` | Cadê a letra |
| `de.wav` | de |
| `quem_faz.wav` | Quem faz assim? |
| `cade_grande.wav` | Cadê o grandão? |
| `cade_pequeno.wav` | Cadê o pequenininho? |
| `e_o_grande.wav` | Esse é o grandão! |
| `e_o_pequeno.wav` | Esse é o pequenininho! |
| `isso.wav` | Isso! |
| `muito_bem.wav` | Muito bem! |
| `parabens.wav` | Parabéns! |
| `oba.wav` | Ôba! |
| `achou.wav` | Achou! |
| `achou_todos.wav` | Achou todos! Muito bem! |
| `tchau.wav` | Tchau! Hora de descansar. |
| `jogo_livre.wav` | Toca e brinca! |
| `jogo_cade.wav` | Cadê o bichinho? |
| `jogo_som.wav` | Quem faz esse som? |
| `jogo_esconde.wav` | Esconde-esconde! |
| `jogo_letra.wav` | Cadê a letra? |
| `jogo_tamanho.wav` | Grande e pequeno! |
| `ola.wav` | Olá! Vamos brincar? |

**Letras:** `letra_a.wav` (á), `letra_b.wav` (bê), `letra_c.wav` (cê), `letra_e.wav` (é), `letra_g.wav` (gê), `letra_l.wav` (éle), `letra_m.wav` (ême), `letra_o.wav` (ó), `letra_p.wav` (pê), `letra_s.wav` (ésse), `letra_t.wav` (tê), `letra_u.wav` (u), `letra_v.wav` (vê)

**Efeitos:** `fx_pop.wav`, `fx_boing.wav`, `fx_festa.wav`, `fx_brilho.wav`, `fx_whoosh.wav`, `fx_menu.wav`

</details>

## Problemas comuns

| Sintoma | Solução |
|---|---|
| Sem som | Confira o alto-falante no conector **SPEAK** e o volume no menu dos pais |
| Toque no lugar errado | Menu dos pais → **Calibrar toque** |
| Toque não registra com o dedinho | Menu dos pais → aumente **Toque leve** |
| Tela embaralhada, listrada ou preta | A placa pode ter outro chip de tela: em `display_config.h`, use `DISPLAY_VARIANTE -1` para abrir o teste de tela |
| Cores erradas ou vermelho e azul trocados | Também pelo teste de tela (`DISPLAY_VARIANTE -1`): aperte **BOOT** até as faixas mostrarem as cores certas |
| Imagem de cabeça para baixo | Em `display_config.h`, mude `DISPLAY_GIRAR_180` para `1` (e calibre o toque de novo) |
| "Sketch too big" | Escolha **Partition Scheme → Huge APP** |
| Minha voz não toca | Confira se o arquivo está em `/sons/`, com o nome certo, em **WAV PCM** (não MP3), e se o cartão é FAT32 |

## Estrutura do projeto

```
firmware/CadeOBichinho/
  CadeOBichinho.ino   # liga o hardware: tela, touch, som, cartão SD, configurações
  jogo.cpp / jogo.h   # os 6 jogos, menus, animações (não depende do hardware)
  plataforma.h        # interface entre o jogo e o hardware
  toque_xpt2046.h     # driver do touch por software (deixa o SPI livre para o SD)
  audio_esp32.h       # toca WAV pelo DAC (GPIO 26), do SD ou embutido
  display_config.h    # tela da CYD (12 configurações: ILI9341 / ILI9341_2 / ST7789)
  assets.cpp / .h     # GERADOS: desenhos (PNG) e falas (WAV) embutidos
ferramentas/
  gerar_assets.py     # gera assets.cpp: desenhos, letras, falas e efeitos sonoros
  fazer_gif.py        # monta o GIF a partir do simulador
  twemoji/            # desenhos originais (SVG)
simulador/            # roda o jogo no PC (LovyanGFX + SDL2), com toques roteirizados
docs/                 # GIF e imagens do README
```

### Mudar bichinhos, falas ou letras

Edite as listas no começo de `ferramentas/gerar_assets.py` e rode:

```bash
sudo apt install espeak-ng mbrola mbrola-br4
```

```bash
pip install cairosvg pillow
```

```bash
python3 ferramentas/gerar_assets.py
```

Para um bichinho novo, coloque o SVG dele em `ferramentas/twemoji/` (o código do emoji, por exemplo `1f981.svg` para o leão).

### Simulador no PC

```bash
sudo apt install libsdl2-dev
```

```bash
git clone --depth 1 https://github.com/lovyan03/LovyanGFX ../LovyanGFX
```

```bash
cd simulador && make LGFX=../../LovyanGFX && ./sim demo saida
```

```bash
python3 ../ferramentas/fazer_gif.py saida ../docs/demo.gif 0 690
```

## Créditos e licenças

- **Desenhos dos bichinhos:** [Twemoji](https://github.com/jdecked/twemoji), © Twitter/X e colaboradores, licença [CC-BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Voz:** sintetizada com [eSpeak NG](https://github.com/espeak-ng/espeak-ng) + voz [MBROLA](https://github.com/numediart/MBROLA) `br4`. As vozes MBROLA são livres para **uso não comercial**.
- **Gráficos:** [LovyanGFX](https://github.com/lovyan03/LovyanGFX).
- **Letras:** fonte DejaVu Sans Bold.
