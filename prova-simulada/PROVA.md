# Prova simulada - Sistemas Multimídia

Baseada nos slides do professor (som e acústica, compressão, MPEG-2, MPEG-4 e som digital, aplicações de redes multimídia, tutorial GStreamer) e nos exercícios 1 a 5 deste repositório.

**Regras para treinar como na prova:** sem IA, consulta só ao repositório do GitHub. Calculadora permitida. Tempo sugerido: **2h** (teoria 1h, prática 1h).
**Gabarito:** [`GABARITO.md`](GABARITO.md). Só abra depois de terminar.

| Parte | Conteúdo | Pontos |
|---|---|---:|
| A | 10 questões objetivas | 2,0 |
| B | 5 cálculos | 2,0 |
| C | 4 questões discursivas | 2,0 |
| D | 2 questões "encontre o erro" | 1,0 |
| E | Prática em C com GStreamer | 3,0 |
| | **Total** | **10,0** |

---

## Parte A - Objetivas (0,2 cada)

**A1.** Sobre a natureza do som, assinale a correta:

- (a) O som é uma onda eletromagnética e por isso se propaga no vácuo.
- (b) O som é uma onda mecânica longitudinal: as moléculas vibram na direção de propagação e não viajam junto com a onda.
- (c) A altura (tom) de um som depende da sua amplitude.
- (d) O timbre depende só da frequência fundamental.

**A2.** Um sinal tem componentes até 9 kHz. Para amostrá-lo sem aliasing, a taxa de amostragem deve ser:

- (a) igual a 9 kHz
- (b) maior que 9 kHz e menor que 18 kHz
- (c) maior que 18 kHz
- (d) qualquer uma, desde que se use 16 bits por amostra

**A3.** Qual alternativa **NÃO** é característica do UDP?

- (a) Não estabelece conexão antes de enviar.
- (b) Retransmite automaticamente os datagramas perdidos.
- (c) Tem cabeçalho de 8 bytes.
- (d) Permite multicast.

**A4.** No cabeçalho RTP, o campo que permite ao receptor **detectar perdas e reordenar** pacotes é:

- (a) SSRC
- (b) Payload type
- (c) Número de sequência
- (d) Marker

**A5.** Jitter é:

- (a) o atraso médio entre o envio e a chegada de um pacote
- (b) a variação do atraso entre pacotes consecutivos
- (c) a fração de pacotes perdidos
- (d) a largura de banda consumida pela aplicação

**A6.** Ao aumentar a propriedade `latency` do `rtpjitterbuffer` de 50 ms para 500 ms numa rede com jitter alto, espera-se:

- (a) menos pacotes descartados por atraso (`num-late`) e mais atraso fim a fim
- (b) mais pacotes descartados por atraso e menos atraso fim a fim
- (c) recuperação dos pacotes perdidos na rede (`num-lost` vai a zero)
- (d) nenhuma mudança, pois o buffer só reordena pacotes

**A7.** Sobre os quadros do MPEG-2, assinale a correta:

- (a) O quadro I é o menor dos três tipos.
- (b) O quadro P é predito a partir de um quadro anterior e de um posterior.
- (c) O quadro B tem a maior compressão, depende de um quadro futuro e (no MPEG-2) não serve de referência para outros quadros.
- (d) Um GOP sempre começa com um quadro B.

**A8.** O Transport Stream (TS) do MPEG-2 Systems:

- (a) usa pacotes de tamanho variável agrupados em "packs" e é típico do DVD
- (b) usa pacotes fixos de 188 bytes identificados por PID e é típico da TV digital
- (c) só transporta vídeo; o áudio vai em outro fluxo
- (d) não possui informação de tempo

**A9.** No GStreamer, o `decodebin` precisa do sinal `pad-added` porque seu pad de saída é do tipo:

- (a) always
- (b) request
- (c) sometimes (dinâmico)
- (d) ghost estático

**A10.** Na pipeline `videotestsrc ! video/x-raw,width=320,height=240 ! autovideosink`, o trecho `video/x-raw,width=320,height=240`:

- (a) converte qualquer vídeo para 320x240
- (b) é um capsfilter: restringe o formato negociado; quem gera 320x240 é o elemento anterior
- (c) é um codificador de vídeo
- (d) define a resolução da janela, não do fluxo

---

## Parte B - Cálculos (0,4 cada)

Mostre as contas.

**B1. PCM.** Um áudio PCM de 48 kHz, 16 bits, estéreo, com 5 minutos de duração.
(a) Qual a taxa de bits em kbit/s?
(b) Qual o tamanho aproximado do arquivo WAV em MB (ignore o cabeçalho)?
(c) Qual a relação sinal-ruído teórica de quantização (use SNR = 6,02 x b + 1,76 dB)?

**B2. Aliasing.** Um tom de 6 kHz é amostrado a 8 kHz.
(a) Em que frequência ele aparece após a amostragem?
(b) Qual a menor taxa (aproximada) que o representaria corretamente?

**B3. RTP.** Uma chamada usa G.711 A-law (PCMA, 8 kHz, 8 bits, mono) com **30 ms de áudio por pacote**.
(a) Quantos bytes de payload tem cada pacote?
(b) Quanto o timestamp RTP avança de um pacote para o seguinte?
(c) Considerando RTP (12 B) + UDP (8 B) + IP (20 B), qual a taxa na rede em kbit/s?

**B4. Vídeo e compressão.** Vídeo 1280 x 720, RGB 24 bits, 30 quadros/s.
(a) Qual a taxa bruta em MB/s e em Mbit/s?
(b) Se o H.264 entrega esse vídeo a 4 Mbit/s, qual a taxa de compressão C e a redundância relativa R = 1 - 1/C?

**B5. Entropia e Huffman.** Uma imagem tem 4 tons de cinza com probabilidades 0,5 / 0,25 / 0,125 / 0,125.
(a) Calcule a entropia H = -soma(p x log2 p).
(b) Monte um código de Huffman e calcule o comprimento médio.
(c) Comparado a um código fixo de 2 bits, qual a taxa de compressão?

---

## Parte C - Discursivas (0,5 cada)

**C1.** Por que aplicações de tempo real interativo (VoIP, videoconferência) preferem UDP a TCP? O que o RTP acrescenta que o UDP sozinho não oferece? Cite pelo menos três campos do cabeçalho RTP e a função de cada um.

**C2.** Desenhe (em texto) a pipeline do **transmissor** e do **receptor** de áudio RTP do exercício 4 e explique a função de cada elemento. Por que o `udpsrc` do receptor precisa da propriedade `caps`?

**C3.** No exercício 4 foram medidos estes valores, com `netsim` atrasando 30% dos pacotes de 0 a 120 ms e descartando 1%:

| Buffer do jitter | Perda | `num-late` | Latência da pipeline |
|---:|---:|---:|---:|
| 50 ms | 26,8% | 263 | 70 ms |
| 500 ms | 1,4% | 0 | 520 ms |

Explique por que a perda caiu tanto com 500 ms, por que ela **não chegou a zero** e qual configuração você escolheria para uma ligação de voz e para uma transmissão ao vivo de um jogo. Justifique.

**C4.** No exercício 5, um receptor MPEG-TS/UDP aberto depois do transmissor ficava cerca de 7 segundos "recebendo pacotes, mas sem vídeo". O FPS, quando a imagem aparecia, era normal (25). Diagnostique a causa e proponha os ajustes no transmissor, explicando o papel de `key-int-max`, `config-interval=-1` e `tune=zerolatency`.

---

## Parte D - Encontre o erro (0,5 cada)

**D1.** O aluno montou este receptor e não sai som. Aponte **dois** problemas e corrija a pipeline.

```text
gst-launch-1.0 udpsrc port=5004 ! rtpjitterbuffer latency=200 ! rtppcmudepay ! mulawdec ! autoaudiosink
```

(O transmissor é: `audiotestsrc is-live=true ! audioconvert ! audioresample ! audio/x-raw,rate=8000,channels=1 ! mulawenc ! rtppcmupay ! udpsink host=192.168.0.20 port=5004`.)

**D2.** Aponte os erros deste trecho em C (há pelo menos **cinco**) e escreva a versão correta.

```c
GstElement *pipeline = gst_parse_launch(
    "udpsrc name=rede caps=\"application/x-rtp,media=audio,clock-rate=8000,"
    "encoding-name=PCMU,payload=0\" ! rtpjitterbuffer name=jitter ! rtppcmudepay ! "
    "mulawdec ! audioconvert ! autoaudiosink", NULL);

GstElement *rede = gst_bin_get_by_name(GST_BIN(pipeline), "rede");
g_object_set(rede, "port", 5004, "timeout", 3000000000);

GstElement *jitter = gst_bin_get_by_name(GST_BIN(pipeline), "jitter");
g_object_set(jitter, "latency", 200, NULL);

gst_element_set_state(pipeline, GST_STATE_PLAYING);

GstBus *bus = gst_element_get_bus(pipeline);
GstMessage *msg = gst_bus_timed_pop_filtered(bus, 5 * GST_SECOND, GST_MESSAGE_ERROR | GST_MESSAGE_EOS);
if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR)
    g_printerr("erro\n");

gst_object_unref(pipeline);
```

---

## Parte E - Prática (3,0)

Desenvolva **uma** das duas opções em C (ou C++) com GStreamer. Pode partir dos códigos de `exercicio-N/simples/`.

### Opção 1 - Áudio: transmitir pela rede e gravar ao mesmo tempo (integra exercícios 1, 2, 3 e 4)

Faça um programa com dois modos:

```text
./prova transmissor IP PORTA SEGUNDOS ARQUIVO.wav
./prova receptor PORTA LATENCIA_MS SEGUNDOS
```

**Transmissor:**

1. Gera um tom senoidal de 440 Hz ao vivo (`is-live=true`), convertido para 8 kHz, mono, `S16LE`.
2. Usa um `tee` com dois ramos:
   - ramo 1: codifica em **G.711 A-law** (`alawenc`), empacota em RTP (`rtppcmapay`, **payload 8**, **20 ms por pacote**) e envia por UDP para IP:PORTA;
   - ramo 2: grava o mesmo áudio PCM num arquivo **WAV** (`wavenc ! filesink`).
3. Valida IP (`g_hostname_is_ip_address`), porta (1-65535) e segundos (> 0) antes de montar a pipeline.
4. Depois de SEGUNDOS, encerra **de forma que o WAV fique válido** (dica: o `wavenc` só escreve o cabeçalho final ao receber EOS).

**Receptor:**

1. Recebe RTP PCMA na porta, com `rtpjitterbuffer` usando a latência informada e `do-lost=true`, decodifica (`rtppcmadepay ! alawdec`) e toca no alto-falante.
2. A cada **2 segundos**, imprime `num-pushed`, `num-lost`, `num-late` e a porcentagem de perda.
3. Encerra sozinho depois de SEGUNDOS e imprime o resumo final.

**Critérios de correção:** compila (0,5); pipeline do transmissor correta com tee + queues (0,6); WAV válido via EOS (0,4); receptor com caps corretas para PCMA (0,5); estatísticas periódicas (0,5); validações, tratamento de erro do bus e liberação de recursos (0,5).

### Opção 2 - Vídeo: exibir localmente e transmitir (integra exercícios 1 e 5)

Faça um transmissor que gera vídeo de teste (`pattern` escolhido por argumento, 640x360, 25 fps) e, com um `tee`:

- ramo 1: mostra o vídeo numa janela local;
- ramo 2: reduz para **320x180**, codifica em H.264 com baixa latência e um quadro-chave por segundo, empacota em MPEG-TS e envia por UDP para IP:PORTA.

Faça também o receptor (ou mostre o comando de `gst-launch-1.0` / VLC que recebe). O transmissor deve imprimir no terminal o tempo até o **primeiro quadro enviado** pelo `udpsink` (pad probe) e encerrar depois de N segundos.

**Critérios:** compila (0,5); tee + queues corretos (0,6); ramo de rede com `videoscale` + caps + x264 configurado (0,7); probe do primeiro buffer (0,5); receptor compatível (0,4); erros e recursos (0,3).

---

*Boa prova!*
