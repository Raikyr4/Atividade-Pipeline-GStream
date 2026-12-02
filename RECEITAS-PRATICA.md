# Receitas prontas para a prova prática (GStreamer em C)

Este arquivo é para quem **não sabe por onde começar a escrever o código**. A ideia é simples:

1. Quase tudo que o professor pode pedir é **uma pipeline** (uma "linha de montagem" de elementos).
2. Você **testa a pipeline no terminal** com `gst-launch-1.0`. Se tocar o som ou abrir a janela, ela está certa.
3. Você **cola a pipeline** no programa pronto [`modelos/modelo_base.c`](modelos/modelo_base.c), que já faz todo o resto: argumentos, erros, tempo, estatísticas, EOS e liberação de memória.

> Na prova, a consulta ao repositório é permitida. Abra este arquivo e o `modelo_base.c` no GitHub.

---

## Sumário

- [0. Passo a passo na prova](#0-passo-a-passo-na-prova)
- [1. Se pedirem X, use a receita Y](#1-se-pedirem-x-use-a-receita-y)
- [2. Como transformar o comando do terminal em texto C](#2-como-transformar-o-comando-do-terminal-em-texto-c)
- [3. Peças de Lego: os elementos mais usados](#3-peças-de-lego-os-elementos-mais-usados)
- [4. Receitas de áudio](#4-receitas-de-áudio)
- [5. Receitas de rede com áudio (RTP)](#5-receitas-de-rede-com-áudio-rtp)
- [6. Receitas de vídeo](#6-receitas-de-vídeo)
- [7. Receitas de rede com vídeo (MPEG-TS)](#7-receitas-de-rede-com-vídeo-mpeg-ts)
- [8. Trechos de C avulsos (para quando pedirem algo "na mão")](#8-trechos-de-c-avulsos)
- [9. Erros comuns e como resolver](#9-erros-comuns-e-como-resolver)
- [10. Checklist antes de entregar](#10-checklist-antes-de-entregar)

---

## 0. Passo a passo na prova

```text
1. LEIA o enunciado e anote: o que entra (fonte), o que sai (janela, som, arquivo, rede),
   qual formato (PCMU? PCMA? H.264? WAV?), quais argumentos (IP, porta, segundos).
2. ACHE a receita na tabela da seção 1.
3. TESTE no terminal com gst-launch-1.0 (Ctrl+C para parar).
4. COPIE o modelo:      mkdir prova ; copy modelos\modelo_base.c prova\prova.c
5. COLE a pipeline no #define certo do prova.c (seção 2 explica como).
6. COMPILE:             powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 prova/prova.c
7. RODE:                .\prova\build\prova.exe receptor 5004 200 20
                        .\prova\build\prova.exe transmissor 127.0.0.1 5004 15
8. Se der erro, veja a seção 9.
```

O modelo tem **três modos** já prontos:

| Modo | Comando | Usa o `#define` | O que entra no texto |
|---|---|---|---|
| Transmissor | `prova transmissor IP PORTA SEGUNDOS` | `PIPELINE_TRANSMISSOR` | `%s` = IP, `%d` = porta |
| Receptor | `prova receptor PORTA LATENCIA_MS SEGUNDOS` | `PIPELINE_RECEPTOR` | `%d` = porta, `%d` = latência |
| Local (sem rede) | `prova local SEGUNDOS ARQUIVO` | `PIPELINE_LOCAL` | `%s` = arquivo (`SEGUNDOS = 0` roda até o fim) |

**Windows, antes de rodar o .exe:** o script de compilação imprime uma linha para colocar o SDK no PATH. Normalmente é:

```powershell
$env:PATH = "C:\Program Files\gstreamer\1.0\mingw_x86_64\bin;$env:PATH"
```

**Linux:**

```bash
mkdir -p prova/build && gcc prova/prova.c -o prova/build/prova $(pkg-config --cflags --libs gstreamer-1.0)
./prova/build/prova local 5 saida.wav
```

---

## 1. Se pedirem X, use a receita Y

| O professor pede... | Receita |
|---|---|
| "Gere um tom / mostre um vídeo de teste" | [4.1](#41-tocar-um-tom-teste-básico) / [6.1](#61-vídeo-de-teste-com-resolução-e-fps) |
| "Grave áudio em WAV com X bits / Y Hz / N canais" | [4.2](#42-gravar-áudio-em-wav-escolhendo-bits-taxa-e-canais) |
| "Grave o microfone" | [4.3](#43-gravar-o-microfone) |
| "Toque um arquivo de áudio/vídeo" | [4.4](#44-tocar-um-arquivo-áudio-ou-vídeo) |
| "Converta um vídeo para MOV/MP4" (exercício 2) | [6.4](#64-converter-um-vídeo-para-mov-com-h264--pcm-exercício-2) |
| "Mostre o vídeo em cinza / menor / com outro FPS" (exercício 1) | [6.2](#62-mudar-resolução-fps-ou-deixar-em-tons-de-cinza) |
| "Mostre duas versões do vídeo ao mesmo tempo" (exercício 1) | [6.3](#63-duas-janelas-ao-mesmo-tempo-tee-exercício-1) |
| "Transmita áudio por RTP/UDP" (exercícios 3 e 4) | [5.1](#51-transmissor-rtp-pcmu-padrão-dos-exercícios-3-e-4) |
| "Use G.711 A-law / PCMA" | [5.2](#52-trocar-para-pcma-g711-a-law) |
| "Receba o áudio e mostre perdas/jitter" | [5.3](#53-receptor-rtp-com-estatísticas) |
| "Transmita e grave ao mesmo tempo" | [5.4](#54-transmitir-e-gravar-ao-mesmo-tempo-tee) |
| "Simule uma rede ruim / compare buffers" (exercício 4) | [5.5](#55-simular-rede-ruim-com-netsim-exercício-4) |
| "Receba e grave em arquivo em vez de tocar" | [5.6](#56-receptor-que-grava-em-wav) |
| "Transmita vídeo por UDP / MPEG-TS" (exercício 5) | [7.1](#71-transmissor-de-vídeo-h264--mpeg-ts--udp-exercício-5) |
| "Receba o vídeo" | [7.2](#72-receptor-de-vídeo-mpeg-ts) |
| "Mostre localmente e transmita" | [7.3](#73-mostrar-localmente-e-transmitir-tee) |
| "Meça o tempo até o 1o pacote / 1o quadro" | [8.6](#86-pad-probe-tempo-até-o-1o-buffer-e-quadros-por-segundo) |
| "Transmita um arquivo de vídeo" | [7.4](#74-transmitir-um-arquivo-de-vídeo-pela-rede) |
| "Use a webcam" | [6.5](#65-webcam) |
| "Monte elemento por elemento, sem gst_parse_launch" | [8.3](#83-montar-elemento-por-elemento-sem-gst_parse_launch) |

---

## 2. Como transformar o comando do terminal em texto C

Você testou isto no terminal:

```powershell
gst-launch-1.0 audiotestsrc is-live=true ! audioconvert ! audioresample ! audio/x-raw,rate=8000,channels=1 ! mulawenc ! rtppcmupay ! udpsink host=127.0.0.1 port=5004
```

No C, é **o mesmo texto**, sem o `gst-launch-1.0`, com três trocas:

| No terminal | No C |
|---|---|
| `host=127.0.0.1` | `host=%s` (o programa coloca o IP do argumento) |
| `port=5004` | `port=%d` (o programa coloca a porta) |
| `caps="application/x-rtp,..."` | `caps=\"application/x-rtp,...\"` (aspas com barra) |

E o texto pode ser quebrado em vários pedaços entre aspas (o C junta sozinho). No `#define`, cada linha termina com `\`:

```c
#define PIPELINE_TRANSMISSOR                                                       \
    "audiotestsrc is-live=true ! audioconvert ! audioresample "                    \
    "! audio/x-raw,rate=8000,channels=1 ! mulawenc ! rtppcmupay "                  \
    "! udpsink host=%s port=%d"
```

Atenção: **termine cada pedaço com um espaço** (`"... audioresample "`), senão as palavras grudam.

Regras de ouro da pipeline:

- Entre dois elementos vai `!`.
- Propriedade: `elemento propriedade=valor` (sem espaço em volta do `=`).
- Dê nome com `name=` quando precisar mexer depois no C (`rtpjitterbuffer name=jitter`, `udpsink name=rede`).
- Antes de mudar formato de áudio, coloque `audioconvert ! audioresample`. Antes de mudar formato de vídeo, `videoconvert` (e `videoscale` para tamanho, `videorate` para FPS).
- Fonte ao vivo (gerada, microfone, webcam) leva `is-live=true` quando a pipeline vai para a rede.
- Com `tee`, **cada ramo começa com `queue`**.

---

## 3. Peças de Lego: os elementos mais usados

| Função | Elemento | Exemplo |
|---|---|---|
| Tom de teste | `audiotestsrc` | `audiotestsrc is-live=true wave=sine freq=440` (`wave=ticks` = bipe) |
| Microfone | `autoaudiosrc` | `autoaudiosrc` |
| Vídeo de teste | `videotestsrc` | `videotestsrc is-live=true pattern=ball` (smpte, snow, ball...) |
| Webcam | `autovideosrc` | `autovideosrc` (Windows: `mfvideosrc`) |
| Ler arquivo | `filesrc` + `decodebin` | `filesrc location="video.mp4" ! decodebin` |
| Converter áudio | `audioconvert`, `audioresample` | sempre juntos antes de caps de áudio |
| Converter vídeo | `videoconvert`, `videoscale`, `videorate` | formato, tamanho, FPS |
| Restringir formato (caps) | texto `tipo,campo=valor` | `audio/x-raw,format=S16LE,rate=8000,channels=1` |
| G.711 mu-law | `mulawenc` / `mulawdec` | PCMU, payload 0 |
| G.711 A-law | `alawenc` / `alawdec` | PCMA, payload 8 |
| H.264 | `x264enc` / `avdec_h264` | `x264enc tune=zerolatency speed-preset=ultrafast bitrate=500 key-int-max=25` |
| Organizar H.264 | `h264parse` | `h264parse config-interval=-1` |
| RTP de áudio | `rtppcmupay`/`rtppcmudepay`, `rtppcmapay`/`rtppcmadepay` | `rtppcmupay max-ptime=20000000` (20 ms) |
| Jitter buffer | `rtpjitterbuffer` | `rtpjitterbuffer name=jitter latency=200 do-lost=true` |
| MPEG-TS | `mpegtsmux` / `tsdemux` | `mpegtsmux alignment=7`, `tsdemux latency=200` |
| Enviar UDP | `udpsink` | `udpsink host=IP port=5004` (vídeo ao vivo: `sync=false`) |
| Receber UDP | `udpsrc` | `udpsrc port=5004 caps="..."` (caps obrigatórias) |
| WAV | `wavenc` | `wavenc ! filesink location="saida.wav"` |
| MOV / MP4 | `qtmux` / `mp4mux` | precisam de EOS no final |
| Duplicar | `tee` | `tee name=t  t. ! queue ! ...  t. ! queue ! ...` |
| Fila / thread | `queue` | início de cada ramo do tee |
| Saída de som | `autoaudiosink` | |
| Janela de vídeo | `autovideosink` | |
| Descartar (teste) | `fakesink` | |
| Simular rede ruim | `netsim` | `netsim delay-probability=0.3 min-delay=0 max-delay=120 drop-probability=0.01` |

Para ver todas as propriedades de um elemento: `gst-inspect-1.0 nome_do_elemento`.

---

## 4. Receitas de áudio

### 4.1 Tocar um tom (teste básico)

Terminal:

```powershell
gst-launch-1.0 audiotestsrc freq=440 ! audioconvert ! audioresample ! autoaudiosink
```

No `prova.c`, modo `local` (o `%s` foi apagado porque não há arquivo; o aviso do compilador pode ser ignorado):

```c
#define PIPELINE_LOCAL \
    "audiotestsrc freq=440 ! audioconvert ! audioresample ! autoaudiosink"
```

Rodar: `prova local 5 nada`.

### 4.2 Gravar áudio em WAV, escolhendo bits, taxa e canais

| Pedido | Caps |
|---|---|
| 8 bits | `format=U8` |
| 16 bits | `format=S16LE` |
| 24 bits | `format=S24LE` |
| 32 bits | `format=S32LE` |
| Telefone | `rate=8000,channels=1` |
| CD | `rate=44100,channels=2` |

Terminal (`num-buffers=250` faz a fonte parar sozinha depois de 250 blocos, cerca de 6 s a 44,1 kHz):

```powershell
gst-launch-1.0 -e audiotestsrc num-buffers=250 freq=440 ! audioconvert ! audio/x-raw,format=S16LE,rate=44100,channels=2 ! wavenc ! filesink location=tom.wav
```

(`-e` faz o gst-launch mandar EOS no Ctrl+C, e o WAV fica válido.)

No `prova.c`, já é o exemplo do modelo:

```c
#define PIPELINE_LOCAL                                                         \
    "audiotestsrc is-live=true wave=sine freq=440 ! audioconvert "             \
    "! audio/x-raw,format=S16LE,rate=44100,channels=1 ! wavenc "               \
    "! filesink location=\"%s\""
```

Rodar: `prova local 5 tom.wav`. O modelo manda EOS no fim, então o cabeçalho do WAV é escrito.

Conferir o tamanho: `taxa x bytes por amostra x canais x segundos + 44`. Ex.: 44.100 x 2 x 1 x 5 + 44 = 441.044 bytes.

### 4.3 Gravar o microfone

```c
#define PIPELINE_LOCAL                                                         \
    "autoaudiosrc ! audioconvert ! audioresample "                             \
    "! audio/x-raw,format=S16LE,rate=44100,channels=1 ! wavenc "               \
    "! filesink location=\"%s\""
```

Rodar: `prova local 10 voz.wav`.

### 4.4 Tocar um arquivo (áudio ou vídeo)

Só áudio (WAV, MP3):

```c
#define PIPELINE_LOCAL \
    "filesrc location=\"%s\" ! decodebin ! audioconvert ! audioresample ! autoaudiosink"
```

Vídeo com som:

```c
#define PIPELINE_LOCAL                                                          \
    "filesrc location=\"%s\" ! decodebin name=dec "                             \
    "dec. ! videoconvert ! autovideosink "                                      \
    "dec. ! audioconvert ! audioresample ! autoaudiosink"
```

Rodar: `prova local 0 "C:\caminho\video.mp4"` (0 = até o fim). Repare que logo depois de `dec.` vem `videoconvert`/`audioconvert`, nunca `queue`: assim cada pad do decodebin vai para o ramo certo.

---

## 5. Receitas de rede com áudio (RTP)

Sempre: **abra o receptor primeiro**, depois o transmissor. Na mesma máquina use `127.0.0.1`; em duas máquinas use o IP do receptor (`ipconfig`) e libere a porta UDP no firewall dele.

### 5.1 Transmissor RTP PCMU (padrão dos exercícios 3 e 4)

Terminal:

```powershell
gst-launch-1.0 audiotestsrc is-live=true freq=440 ! audioconvert ! audioresample ! audio/x-raw,rate=8000,channels=1 ! mulawenc ! rtppcmupay max-ptime=20000000 ! udpsink host=127.0.0.1 port=5004
```

No `prova.c`: é o `PIPELINE_TRANSMISSOR` que já vem no modelo.

Variações (troque só a fonte):

| Fonte | Começo da pipeline |
|---|---|
| Tom 440 Hz | `audiotestsrc is-live=true wave=sine freq=440` |
| Bipe (1 clique por segundo) | `audiotestsrc is-live=true wave=ticks` |
| Microfone | `autoaudiosrc` |
| Arquivo | `filesrc location=\"musica.wav\" ! decodebin` |

Por que cada peça: `audioresample` + caps `rate=8000,channels=1` porque o G.711 só aceita 8 kHz mono; `mulawenc` comprime para 8 bits (64 kbit/s); `rtppcmupay` põe o cabeçalho RTP (sequência, timestamp, payload 0); `max-ptime=20000000` = 20 ms por pacote (em nanossegundos); `udpsink` envia.

### 5.2 Trocar para PCMA (G.711 A-law)

Transmissor: troque `mulawenc ! rtppcmupay` por `alawenc ! rtppcmapay`.
Receptor: troque nas caps `encoding-name=PCMU,payload=0` por `encoding-name=PCMA,payload=8` e `rtppcmudepay ! mulawdec` por `rtppcmadepay ! alawdec`.

```c
#define PIPELINE_TRANSMISSOR                                                       \
    "audiotestsrc is-live=true wave=sine freq=440 ! audioconvert ! audioresample " \
    "! audio/x-raw,rate=8000,channels=1 ! alawenc "                                \
    "! rtppcmapay max-ptime=20000000 ! udpsink host=%s port=%d"

#define PIPELINE_RECEPTOR                                                                     \
    "udpsrc port=%d caps=\"application/x-rtp,media=(string)audio,clock-rate=(int)8000,"       \
    "encoding-name=(string)PCMA,payload=(int)8\" "                                            \
    "! rtpjitterbuffer name=jitter latency=%d do-lost=true ! rtppcmadepay ! alawdec "         \
    "! audioconvert ! audioresample ! autoaudiosink"
```

### 5.3 Receptor RTP com estatísticas

Terminal:

```powershell
gst-launch-1.0 udpsrc port=5004 caps="application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0" ! rtpjitterbuffer latency=200 ! rtppcmudepay ! mulawdec ! audioconvert ! audioresample ! autoaudiosink
```

No `prova.c`: é o `PIPELINE_RECEPTOR` do modelo. Como o jitter buffer se chama `jitter`, o programa imprime sozinho, a cada segundo:

```text
[  5 s] recebidos=250 perdidos=0 (0.0%) atrasados=0 jitter=0.41 ms
RESUMO: recebidos=750 perdidos=3 (0.4%) atrasados=0 jitter=0.52 ms
```

Se o enunciado pedir **a cada 2 segundos**, no `rodar()` troque:

```c
        if (jitter)
            mostrar_estatisticas(jitter, s);
```

por:

```c
        if (jitter && s % 2 == 0)
            mostrar_estatisticas(jitter, s);
```

O que significa cada número: `recebidos` (num-pushed) = pacotes entregues; `perdidos` (num-lost) = faltaram números de sequência; `atrasados` (num-late) = chegaram depois da hora de tocar; `jitter` = variação média do atraso. Perda % = perdidos / (recebidos + perdidos) x 100.

### 5.4 Transmitir e gravar ao mesmo tempo (tee)

```c
#define PIPELINE_TRANSMISSOR                                                         \
    "audiotestsrc is-live=true wave=sine freq=440 ! audioconvert ! audioresample "   \
    "! audio/x-raw,format=S16LE,rate=8000,channels=1 ! tee name=t "                  \
    "t. ! queue ! mulawenc ! rtppcmupay max-ptime=20000000 ! udpsink host=%s port=%d " \
    "t. ! queue ! wavenc ! filesink location=gravacao.wav"
```

- As caps vêm **antes** do `tee`: os dois ramos recebem 8 kHz mono.
- Cada ramo começa com `queue`.
- O modelo manda EOS no fim, então `gravacao.wav` fica válido. Tamanho esperado: 16.000 bytes por segundo (8000 x 2 bytes) + 44.

### 5.5 Simular rede ruim com netsim (exercício 4)

Coloque o `netsim` logo antes do `udpsink`:

```c
#define PIPELINE_TRANSMISSOR                                                        \
    "audiotestsrc is-live=true wave=ticks ! audioconvert ! audioresample "          \
    "! audio/x-raw,rate=8000,channels=1 ! mulawenc ! rtppcmupay max-ptime=20000000 " \
    "! netsim delay-probability=0.3 min-delay=0 max-delay=120 drop-probability=0.01 " \
    "! udpsink host=%s port=%d"
```

Experimento: rode o receptor com `prova receptor 5004 50 30` e depois com `prova receptor 5004 500 30`. Resultado do exercício 4: 50 ms deu 26,8% de perda (263 atrasados); 500 ms deu 1,4% (0 atrasados). A perda restante é o 1% que o netsim descarta de verdade.

### 5.6 Receptor que grava em WAV

```c
#define PIPELINE_RECEPTOR                                                                     \
    "udpsrc port=%d caps=\"application/x-rtp,media=(string)audio,clock-rate=(int)8000,"       \
    "encoding-name=(string)PCMU,payload=(int)0\" "                                            \
    "! rtpjitterbuffer name=jitter latency=%d ! rtppcmudepay ! mulawdec "                     \
    "! audioconvert ! wavenc ! filesink location=recebido.wav"
```

Para tocar **e** gravar: depois do `mulawdec`, use `! tee name=t  t. ! queue ! audioconvert ! audioresample ! autoaudiosink  t. ! queue ! audioconvert ! wavenc ! filesink location=recebido.wav`.

---

## 6. Receitas de vídeo

### 6.1 Vídeo de teste com resolução e FPS

```powershell
gst-launch-1.0 videotestsrc pattern=ball ! video/x-raw,width=640,height=360,framerate=25/1 ! videoconvert ! autovideosink
```

```c
#define PIPELINE_LOCAL                                                               \
    "videotestsrc pattern=ball ! video/x-raw,width=640,height=360,framerate=25/1 "   \
    "! videoconvert ! autovideosink"
```

Rodar: `prova local 10 nada`. Padrões: `smpte`, `snow`, `black`, `white`, `red`, `ball`, `checkers-8`...

### 6.2 Mudar resolução, FPS ou deixar em tons de cinza

A fonte gera um formato; para **converter** use os conversores antes das caps:

| Quero | Coloque |
|---|---|
| Outro tamanho | `videoscale ! video/x-raw,width=320,height=180` |
| Outro FPS | `videorate ! video/x-raw,framerate=10/1` |
| Cinza | `videoconvert ! video/x-raw,format=GRAY8 ! videoconvert` |

Exemplo com arquivo, as três coisas juntas:

```c
#define PIPELINE_LOCAL                                                                  \
    "filesrc location=\"%s\" ! decodebin ! videoconvert ! videoscale ! videorate "      \
    "! video/x-raw,format=GRAY8,width=320,height=180,framerate=10/1 "                   \
    "! videoconvert ! autovideosink"
```

### 6.3 Duas janelas ao mesmo tempo (tee, exercício 1)

```c
#define PIPELINE_LOCAL                                                               \
    "videotestsrc pattern=smpte ! video/x-raw,width=640,height=360 ! tee name=t "    \
    "t. ! queue ! videoconvert ! autovideosink "                                     \
    "t. ! queue ! videoconvert ! videoscale ! videorate "                            \
    "! video/x-raw,format=GRAY8,width=320,height=180,framerate=10/1 "                \
    "! videoconvert ! autovideosink"
```

Com arquivo: troque o começo por `filesrc location=\"%s\" ! decodebin ! videoconvert ! tee name=t`.

### 6.4 Converter um vídeo para MOV com H.264 + PCM (exercício 2)

```c
#define PIPELINE_LOCAL                                                                      \
    "filesrc location=\"%s\" ! decodebin name=dec "                                         \
    "dec. ! videoconvert ! video/x-raw,format=I420 "                                        \
    "! x264enc speed-preset=ultrafast bitrate=2000 ! h264parse ! queue ! qtmux name=mux "   \
    "! filesink location=saida.mov "                                                        \
    "dec. ! audioconvert ! audioresample ! audio/x-raw,format=S16LE,rate=44100,channels=2 " \
    "! queue ! mux."
```

Rodar: `prova local 0 entrada.mp4` (0 = até acabar o arquivo). O `qtmux` só fecha o arquivo com EOS, que chega sozinho no fim do arquivo.
**Cuidado:** se o vídeo de entrada **não tem áudio**, o `qtmux` fica esperando o ramo de áudio para sempre. Nesse caso apague as duas últimas linhas. Para MP4 troque `qtmux` por `mp4mux` e o nome do arquivo. Para áudio 8 kHz mono (opção B do exercício 2): `rate=8000,channels=1`.

### 6.5 Webcam

Descobrir câmeras: `gst-device-monitor-1.0 Video`.

```c
#define PIPELINE_LOCAL "autovideosrc ! videoconvert ! autovideosink"
```

No Windows, se `autovideosrc` não achar, use `mfvideosrc` (ou `ksvideosrc`).

---

## 7. Receitas de rede com vídeo (MPEG-TS)

### 7.1 Transmissor de vídeo H.264 / MPEG-TS / UDP (exercício 5)

```powershell
gst-launch-1.0 videotestsrc is-live=true pattern=ball ! video/x-raw,width=640,height=360,framerate=25/1 ! videoconvert ! x264enc tune=zerolatency speed-preset=ultrafast bitrate=500 key-int-max=25 ! h264parse config-interval=-1 ! mpegtsmux alignment=7 ! udpsink host=127.0.0.1 port=5000 sync=false
```

```c
#define PIPELINE_TRANSMISSOR                                                             \
    "videotestsrc is-live=true pattern=ball ! video/x-raw,width=640,height=360,framerate=25/1 " \
    "! videoconvert ! x264enc tune=zerolatency speed-preset=ultrafast bitrate=500 key-int-max=25 " \
    "! h264parse config-interval=-1 ! mpegtsmux alignment=7 "                            \
    "! udpsink name=rede host=%s port=%d sync=false"
```

Rodar: `prova transmissor 127.0.0.1 5000 30`.

Por que cada ajuste (o professor adora perguntar):

| Ajuste | Para quê |
|---|---|
| `tune=zerolatency` | o codificador não segura quadros (sem ele: 439 ms de atraso; com ele: ~2 ms) |
| `key-int-max=25` | um quadro-chave por segundo: quem entra depois vê imagem em ~1 s (sem ele: ~7 s) |
| `config-interval=-1` | repete SPS/PPS antes de cada quadro-chave |
| `alignment=7` | 7 pacotes TS de 188 bytes por datagrama = 1316 bytes, cabe no MTU |
| `sync=false` | envia assim que fica pronto, sem esperar o relógio |

### 7.2 Receptor de vídeo MPEG-TS

O mais fácil: **VLC**, Mídia > Abrir fluxo de rede > `udp://@:5000`.

Com GStreamer:

```powershell
gst-launch-1.0 udpsrc port=5000 caps="video/mpegts,systemstream=true,packetsize=188" ! tsdemux latency=200 ! queue ! h264parse ! avdec_h264 ! videoconvert ! autovideosink
```

No modelo, o receptor recebe dois `%d` (porta e latência); aqui a "latência" vira a do `tsdemux`:

```c
#define PIPELINE_RECEPTOR                                                                   \
    "udpsrc port=%d caps=\"video/mpegts,systemstream=(boolean)true,packetsize=(int)188\" "  \
    "! tsdemux latency=%d ! queue ! h264parse ! avdec_h264 ! videoconvert name=conv "       \
    "! autovideosink"
```

Rodar: `prova receptor 5000 200 30`. (`avdec_h264` vem do pacote gst-libav.)

### 7.3 Mostrar localmente e transmitir (tee)

```c
#define PIPELINE_TRANSMISSOR                                                                \
    "videotestsrc is-live=true pattern=ball ! video/x-raw,width=640,height=360,framerate=25/1 " \
    "! tee name=t "                                                                         \
    "t. ! queue ! videoconvert ! autovideosink "                                            \
    "t. ! queue ! videoscale ! video/x-raw,width=320,height=180 ! videoconvert "           \
    "! x264enc tune=zerolatency speed-preset=ultrafast bitrate=300 key-int-max=25 "         \
    "! h264parse config-interval=-1 ! mpegtsmux alignment=7 "                               \
    "! udpsink name=rede host=%s port=%d sync=false"
```

Para medir o tempo até o 1o pacote enviado, no `ajustar()` do modelo descomente:

```c
    if (strcmp(modo, "transmissor") == 0)
        instalar_probe(pipeline, "rede", "sink", FALSE, "1o pacote enviado");
```

### 7.4 Transmitir um arquivo de vídeo pela rede

```c
#define PIPELINE_TRANSMISSOR                                                               \
    "filesrc location=video.mp4 ! decodebin ! videoconvert "                               \
    "! x264enc tune=zerolatency speed-preset=ultrafast bitrate=1000 key-int-max=25 "       \
    "! h264parse config-interval=-1 ! mpegtsmux alignment=7 ! udpsink host=%s port=%d"
```

Aqui **não** use `sync=false`: o arquivo não é ao vivo, e é o `udpsink` sincronizado que segura o ritmo de 25 quadros/s (senão o arquivo inteiro é despejado na rede em segundos).

---

## 8. Trechos de C avulsos

Use quando o enunciado pedir algo que o modelo não faz sozinho.

### 8.1 Pegar um elemento pelo nome e mudar propriedades

```c
GstElement *fonte = gst_bin_get_by_name(GST_BIN(pipeline), "fonte");  /* name=fonte na pipeline */
if (fonte)
{
    g_object_set(fonte, "freq", 880.0, "volume", 0.5, NULL);  /* NULL no fim, sempre */
    gst_object_unref(fonte);                                   /* get_by_name devolve referencia */
}
```

**O tipo do valor tem que bater com o tipo da propriedade** (veja com `gst-inspect-1.0 elemento`):

| Propriedade | Tipo | Como escrever |
|---|---|---|
| `audiotestsrc freq` | double | `880.0` |
| `udpsink port`, `udpsrc port` | int | `5004` |
| `udpsink host`, `filesink location` | string | `"127.0.0.1"`, `"saida.wav"` |
| `rtpjitterbuffer latency` | guint | `(guint)200` |
| `rtpjitterbuffer do-lost`, `is-live` | boolean | `TRUE` |
| `udpsrc timeout` | guint64 (ns) | `(guint64)(3 * GST_SECOND)` |
| `rtppcmupay max-ptime` | gint64 (ns) | `(gint64)(20 * GST_MSECOND)` |
| `x264enc bitrate` (kbit/s), `key-int-max` | guint | `(guint)500`, `(guint)25` |
| `videotestsrc num-buffers` | int | `250` |
| `caps` (capsfilter, udpsrc) | GstCaps | ver 8.2 |

Propriedades que são **lista de opções** (enum/flags), como `x264enc tune`, `x264enc speed-preset`, `videotestsrc pattern`, `audiotestsrc wave`: use o texto:

```c
gst_util_set_object_arg(G_OBJECT(enc), "tune", "zerolatency");
gst_util_set_object_arg(G_OBJECT(enc), "speed-preset", "ultrafast");
gst_util_set_object_arg(G_OBJECT(fonte), "pattern", "ball");
```

### 8.2 Caps em C

```c
GstCaps *caps = gst_caps_from_string("audio/x-raw,format=S16LE,rate=8000,channels=1");
g_object_set(filtro, "caps", caps, NULL);   /* filtro = elemento "capsfilter" */
gst_caps_unref(caps);
```

### 8.3 Montar elemento por elemento (sem gst_parse_launch)

Se o enunciado proibir `gst_parse_launch`. Exemplo: tom -> 8 kHz mono -> PCMU -> RTP -> UDP.

```c
GstElement *pipeline = gst_pipeline_new("transmissor");
GstElement *fonte  = gst_element_factory_make("audiotestsrc", "fonte");
GstElement *conv   = gst_element_factory_make("audioconvert", NULL);
GstElement *resamp = gst_element_factory_make("audioresample", NULL);
GstElement *filtro = gst_element_factory_make("capsfilter", NULL);
GstElement *enc    = gst_element_factory_make("mulawenc", NULL);
GstElement *pay    = gst_element_factory_make("rtppcmupay", NULL);
GstElement *rede   = gst_element_factory_make("udpsink", "rede");

/* Se algum for NULL, o plugin nao esta instalado ou o nome esta errado. */
if (!pipeline || !fonte || !conv || !resamp || !filtro || !enc || !pay || !rede)
{
    g_printerr("Algum elemento nao existe.\n");
    return 1;
}

g_object_set(fonte, "is-live", TRUE, "freq", 440.0, NULL);
GstCaps *caps = gst_caps_from_string("audio/x-raw,rate=8000,channels=1");
g_object_set(filtro, "caps", caps, NULL);
gst_caps_unref(caps);
g_object_set(pay, "max-ptime", (gint64)(20 * GST_MSECOND), NULL);
g_object_set(rede, "host", ip, "port", porta, NULL);

/* Colocar dentro da pipeline (a pipeline vira dona) e ligar na ordem. */
gst_bin_add_many(GST_BIN(pipeline), fonte, conv, resamp, filtro, enc, pay, rede, NULL);
if (!gst_element_link_many(fonte, conv, resamp, filtro, enc, pay, rede, NULL))
{
    g_printerr("Nao consegui ligar os elementos.\n");
    gst_object_unref(pipeline);
    return 1;
}
/* Daqui para frente, igual ao modelo: rodar(pipeline, segundos); gst_object_unref(pipeline); */
```

O `rodar()` do modelo funciona com essa pipeline também.

### 8.4 Pad dinâmico (decodebin, tsdemux): sinal pad-added

`gst_element_link` não funciona com `decodebin`, porque o pad de saída só aparece quando ele descobre o formato. Liga-se no callback:

```c
/* "dados" = o primeiro elemento do ramo (ex.: videoconvert). */
static void ao_criar_pad(GstElement *dec, GstPad *pad, gpointer dados)
{
    GstElement *proximo = (GstElement *)dados;
    GstPad *destino = gst_element_get_static_pad(proximo, "sink");
    GstCaps *caps = gst_pad_get_current_caps(pad);
    if (!caps)
        caps = gst_pad_query_caps(pad, NULL);
    const gchar *tipo = gst_structure_get_name(gst_caps_get_structure(caps, 0));
    (void)dec;

    if (g_str_has_prefix(tipo, "video/") && !gst_pad_is_linked(destino))
        gst_pad_link(pad, destino);           /* so liga o video; ignora o resto */

    gst_caps_unref(caps);
    gst_object_unref(destino);
}

/* no main, depois de criar dec e conv: */
gst_element_link(fonte, dec);   /* filesrc -> decodebin e estatico, pode ligar */
g_signal_connect(dec, "pad-added", G_CALLBACK(ao_criar_pad), conv);
```

Exemplo completo: [`exercicio-2/simples/03_converter_mov_manual.c`](exercicio-2/simples/03_converter_mov_manual.c).

### 8.5 tee em C (pads request)

```c
/* tee -> queue1 -> ramo 1 ;  tee -> queue2 -> ramo 2 */
GstPad *saida1 = gst_element_request_pad_simple(tee, "src_%u");  /* GStreamer >= 1.20 */
GstPad *entrada1 = gst_element_get_static_pad(fila1, "sink");
gst_pad_link(saida1, entrada1);
gst_object_unref(entrada1);
gst_object_unref(saida1);
/* repita para fila2. Em versao antiga: gst_element_get_request_pad(tee, "src_%u"). */
```

Mais fácil: use `gst_parse_launch` com `tee name=t  t. ! queue ! ...` (modelo).

### 8.6 Pad probe: tempo até o 1o buffer e quadros por segundo

Já estão prontos no modelo (`instalar_probe`). Exemplos no `ajustar()`:

```c
/* tempo ate o 1o pacote ENVIADO (transmissor com "udpsink name=rede"): */
instalar_probe(pipeline, "rede", "sink", FALSE, "1o pacote enviado");

/* tempo ate o 1o pacote RECEBIDO (receptor com "udpsrc name=rede"): */
instalar_probe(pipeline, "rede", "src", FALSE, "1o pacote recebido");

/* quadros por segundo exibidos (receptor com "videoconvert name=conv"): */
instalar_probe(pipeline, "conv", "src", TRUE, NULL);
```

Como funciona: a probe é uma função chamada **cada vez que um buffer passa** por um pad. Retornar `GST_PAD_PROBE_OK` deixa passar e continua; `GST_PAD_PROBE_REMOVE` deixa passar e remove a probe (dispara uma vez só); `GST_PAD_PROBE_DROP` descarta o buffer.

### 8.7 Estilo orientado a eventos (GMainLoop), igual ao exercício 4 e ao GTK

Use se pedirem "não bloqueie" ou se for fazer interface gráfica. Esqueleto:

```c
static GMainLoop *loop;

static gboolean ao_receber_mensagem(GstBus *bus, GstMessage *msg, gpointer dados)
{
    (void)bus; (void)dados;
    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR || GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS)
        g_main_loop_quit(loop);                     /* sai do g_main_loop_run */
    return TRUE;                                    /* continuar vigiando */
}

static gboolean a_cada_segundo(gpointer dados)
{
    (void)dados;
    g_print("tic\n");                               /* ex.: ler estatisticas aqui */
    return G_SOURCE_CONTINUE;                       /* chamar de novo daqui a 1 s */
}

static gboolean fim(gpointer dados)
{
    (void)dados;
    g_main_loop_quit(loop);
    return G_SOURCE_REMOVE;                         /* nao repetir */
}

/* no main, depois de montar a pipeline: */
loop = g_main_loop_new(NULL, FALSE);
GstBus *bus = gst_element_get_bus(pipeline);
guint vigia = gst_bus_add_watch(bus, ao_receber_mensagem, NULL);
gst_object_unref(bus);
g_timeout_add_seconds(1, a_cada_segundo, NULL);
g_timeout_add_seconds(30, fim, NULL);
gst_element_set_state(pipeline, GST_STATE_PLAYING);
g_main_loop_run(loop);                              /* fica aqui ate alguem chamar quit */
gst_element_set_state(pipeline, GST_STATE_NULL);
g_source_remove(vigia);
gst_object_unref(pipeline);
g_main_loop_unref(loop);
```

Versão completa com estatísticas e timeout: [`exercicio-4/simples/receptor.c`](exercicio-4/simples/receptor.c).

### 8.8 Avisar quando nada chega pela rede (udpsrc timeout)

```c
GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");   /* udpsrc name=rede */
g_object_set(rede, "timeout", (guint64)(3 * GST_SECOND), NULL);      /* nanossegundos, guint64 */
gst_object_unref(rede);
```

E no tratamento do bus (no estilo GMainLoop, dentro de `ao_receber_mensagem`):

```c
if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ELEMENT)
{
    const GstStructure *s = gst_message_get_structure(msg);
    if (s && gst_structure_has_name(s, "GstUDPSrcTimeout"))
        g_print("AVISO: 3 s sem pacotes. Confira IP, porta e firewall.\n");
}
```

No modelo (que usa `gst_bus_timed_pop_filtered`), acrescente `GST_MESSAGE_ELEMENT` ao filtro e trate essa mensagem antes de considerar como fim.

### 8.9 Encerrar gravando direito (EOS)

```c
gst_element_send_event(pipeline, gst_event_new_eos());   /* pede o fim */
GstBus *bus = gst_element_get_bus(pipeline);
GstMessage *msg = gst_bus_timed_pop_filtered(bus, 5 * GST_SECOND,
                      (GstMessageType)(GST_MESSAGE_EOS | GST_MESSAGE_ERROR));
if (msg) gst_message_unref(msg);
gst_object_unref(bus);
gst_element_set_state(pipeline, GST_STATE_NULL);         /* so depois do EOS */
```

Sem isso, WAV/MP4/MOV ficam inválidos (o cabeçalho final nunca é escrito).

### 8.10 Interface gráfica (GTK)

Não tente do zero. Copie [`exercicio-5/simples/gtk_servidor.c`](exercicio-5/simples/gtk_servidor.c) ou [`gtk_cliente.c`](exercicio-5/simples/gtk_cliente.c) e troque a pipeline. Regras: nada de `while`/`sleep` nos botões; mensagens pelo `gst_bus_add_watch`; atualização da tela a partir de probes só com `g_idle_add`; ao fechar a janela, pipeline em NULL e `gst_object_unref`. Compilar: `scripts/compilar-simples.ps1 prova/prova.c -Gtk gtk4`.

---

## 9. Erros comuns e como resolver

| Mensagem ou sintoma | Causa | Solução |
|---|---|---|
| `no element "x264enc"` (ou outro) | plugin não instalado ou nome errado | `gst-inspect-1.0 x264enc`; confira a ortografia |
| `could not link X to Y` | formatos incompatíveis | coloque `audioconvert ! audioresample` ou `videoconvert` entre eles |
| `not-negotiated` / `streaming stopped, reason not-negotiated` | caps impossíveis | confira as caps; faltou conversor (`videoscale`, `videorate`, `audioconvert`) |
| Receptor sem som e sem erro | caps erradas (PCMU x PCMA, payload 0 x 8), porta diferente, firewall, transmissor parado | confira os dois lados; teste em `127.0.0.1`; abra o receptor primeiro |
| `Could not bind` / porta em uso | outro receptor ou VLC aberto na porta | feche o outro ou troque a porta |
| WAV com 44 bytes ou que não abre | encerrou sem EOS | use o modelo (manda EOS) ou `gst-launch-1.0 -e` |
| Vídeo só aparece depois de vários segundos | quadro-chave raro | `key-int-max=25` e `config-interval=-1` |
| Vídeo atrasado ~0,5 s | encoder segurando quadros | `tune=zerolatency` |
| Pipeline fica parada com `tee` | ramo sem `queue` | `queue` no começo de cada ramo |
| Conversão MOV nunca termina | arquivo sem áudio e ramo de áudio no qtmux | tire o ramo de áudio |
| Compila mas o .exe diz que falta DLL | SDK fora do PATH | `$env:PATH = "C:\Program Files\gstreamer\1.0\mingw_x86_64\bin;$env:PATH"` |
| `undefined reference to gst_...` | faltou `pkg-config --libs` | use o script `compilar-simples.ps1` ou o comando gcc completo |
| Aviso `too many arguments for format` | `%s` apagado do texto mas argumento ainda passado | é só aviso, pode ignorar |
| Programa trava sem fazer nada | esperando mensagem que nunca vem | use tempo nos `gst_bus_timed_pop_filtered` (o modelo já usa) |
| `g_object_set` com valor estranho | tipo errado (ex.: `timeout` sem `(guint64)`) | tabela da seção 8.1 |

---

## 10. Checklist antes de entregar

- [ ] `gst_init` é a primeira linha do `main`.
- [ ] Argumentos validados (IP com `g_hostname_is_ip_address`, porta 1-65535, segundos > 0).
- [ ] Erro do `gst_parse_launch` tratado (o modelo já trata).
- [ ] Receptor com `caps` no `udpsrc`, iguais ao transmissor (codec, clock-rate, payload).
- [ ] `queue` em cada ramo de `tee`.
- [ ] Arquivo gravado fechado com EOS.
- [ ] Mensagens de ERROR do bus mostradas.
- [ ] No fim: `GST_STATE_NULL` e `gst_object_unref` de tudo que veio de `get_by_name`, `get_bus`, `get_static_pad`.
- [ ] Comentários no código explicando cada elemento (o professor corrige o entendimento também).
- [ ] Testado: receptor primeiro, depois transmissor.

Veja também: [teoria/06-cola-api-gstreamer.md](teoria/06-cola-api-gstreamer.md) (cola da API), [teoria/05-pipelines-gstreamer.md](teoria/05-pipelines-gstreamer.md) (pipelines explicadas) e os códigos curtos de cada exercício em `exercicio-N/simples/`.
