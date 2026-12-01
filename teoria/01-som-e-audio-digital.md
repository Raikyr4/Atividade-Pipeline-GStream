# 1. Som e áudio digital: amostragem, PCM e compressão

## 1.1 Som

- Som é uma **onda mecânica de pressão** que se propaga num meio (ar). Não se propaga no vácuo.
- **Frequência** (Hz): quantas oscilações por segundo. Define o tom (grave/agudo). Ouvido humano: ~**20 Hz a 20 kHz**. Voz: energia principal entre ~300 Hz e 3,4 kHz (faixa da telefonia).
- **Amplitude**: tamanho da variação de pressão. Define a intensidade (volume). Medida em **decibéis (dB)**, escala logarítmica: +6 dB ~ dobro da amplitude; +10 dB ~ 10x a potência.
- **Timbre**: a "cor" do som, dada pela combinação de harmônicos. É o que diferencia um violão de um piano tocando a mesma nota.
- Som analógico é **contínuo** no tempo e na amplitude. Para o computador, precisa virar uma sequência de números: **digitalização** (conversor A/D). Para tocar, o caminho inverso (D/A).

## 1.2 Digitalização em 2 passos

```text
sinal analógico --(amostragem: discretiza o TEMPO)--> amostras --(quantização: discretiza a AMPLITUDE)--> números (PCM)
```

### Amostragem

- Medir o valor do sinal em intervalos regulares. **Taxa de amostragem** (fs, sample rate) = amostras por segundo, em Hz.
- **Teorema de Nyquist-Shannon**: para reconstruir um sinal, fs deve ser **maior que o dobro** da maior frequência presente: **fs > 2 x fmax**. A metade da taxa (fs/2) é a **frequência de Nyquist**.
- **Aliasing**: frequências acima de fs/2 não somem, elas "dobram" e aparecem como frequências falsas mais baixas (frequência aparente = |f - fs| para f entre fs/2 e fs). Ex.: tom de 5 kHz amostrado a 8 kHz soa como 3 kHz. Por isso existe o **filtro anti-aliasing** (passa-baixa) antes do A/D.
- Taxas comuns:

| Taxa | Uso | Banda útil (fs/2) |
|---:|---|---:|
| 8 kHz | Telefonia, G.711 (PCMU/PCMA) | 4 kHz |
| 16 kHz | Voz "wideband" (VoIP HD) | 8 kHz |
| 44,1 kHz | CD de áudio | 22,05 kHz |
| 48 kHz | Vídeo, TV, Opus, profissional | 24 kHz |
| 96 / 192 kHz | Estúdio (hi-res) | 48 / 96 kHz |

44,1 kHz cobre os 20 kHz da audição com folga para o filtro anti-aliasing.

### Quantização

- Cada amostra é arredondada para um dos 2^N níveis possíveis, onde N = **bits por amostra** (profundidade, bit depth).
- O arredondamento gera **erro/ruído de quantização**. Mais bits = degraus menores = menos ruído.
- **Faixa dinâmica ~ 6,02 x N dB** (regra prática: ~6 dB por bit):

| Bits | Níveis | Faixa dinâmica |
|---:|---:|---:|
| 8 | 256 | ~48 dB |
| 16 | 65.536 | ~96 dB (CD) |
| 24 | 16.777.216 | ~144 dB (estúdio) |

- Quantização **uniforme** (degraus iguais) é a do PCM linear. Quantização **não uniforme / logarítmica** (mu-law, A-law) usa degraus menores para sons fracos e maiores para fortes: com 8 bits consegue qualidade parecida com ~13-14 bits lineares para voz.

## 1.3 PCM (Pulse Code Modulation)

- PCM = a representação "crua" do áudio digital: a sequência de amostras quantizadas, **sem compressão**. É o que está dentro de um WAV comum e é o `audio/x-raw` do GStreamer.
- Parâmetros que definem um PCM: **taxa de amostragem, bits por amostra, número de canais, formato** (com/sem sinal, inteiro/float, endianness). No GStreamer: `audio/x-raw,format=S16LE,rate=44100,channels=2`.
  - `S16LE` = signed 16 bits little-endian. `U8` = unsigned 8 bits. `F32LE` = float 32 bits. `S16BE` = big-endian (usado no RTP L16, "ordem de rede").
  - **Intercalado** (interleaved): estéreo guarda L R L R L R...
- **Taxa de bits do PCM**:

```text
taxa (bit/s) = taxa_de_amostragem x bits_por_amostra x canais
```

| Caso | Conta | Resultado |
|---|---|---:|
| CD | 44.100 x 16 x 2 | **1.411.200 bit/s = 1.411,2 kbit/s** |
| Exercício 2, opção B | 8.000 x 16 x 1 | 128 kbit/s |
| Telefonia G.711 | 8.000 x 8 x 1 | **64 kbit/s** |
| 48 kHz, 24 bits, estéreo | 48.000 x 24 x 2 | 2.304 kbit/s |

- **Tamanho de arquivo** = taxa / 8 x segundos. 1 minuto de CD: 1.411.200 / 8 x 60 = 10.584.000 bytes (~10,6 MB).
- **Bytes por quadro de áudio** (frame = uma amostra de cada canal) = bits/8 x canais. CD: 2 x 2 = 4 bytes.

## 1.4 Compressão de áudio

Por que comprimir: 1,4 Mbit/s é caro para guardar e para transmitir pela rede.

### Sem perda (lossless)

- Reconstrói **exatamente** o PCM original. Usa redundância estatística (predição + codificação entrópica).
- Exemplos: **FLAC**, ALAC, WavPack. Reduz tipicamente para ~50-60% do tamanho.

### Com perda (lossy)

- Descarta informação que o ouvido **não percebe** (modelo **psicoacústico**):
  - **Mascaramento em frequência**: um som forte esconde sons fracos de frequência próxima.
  - **Mascaramento temporal**: um som forte esconde sons fracos logo antes/depois.
  - Limiar absoluto de audição: sons abaixo dele não precisam ser codificados.
- Funciona no **domínio da frequência** (transformadas como MDCT, banco de filtros).
- Exemplos: **MP3**, **AAC** (usado em MP4), **Vorbis** (WebM antigo, Ogg), **Opus** (VoIP e web moderna; baixa latência, 6 a 510 kbit/s).
- Taxas típicas: MP3/AAC 128-320 kbit/s para música (~10x menor que o CD).

### Codecs de voz (telefonia/VoIP)

| Codec | Taxa | Observação |
|---|---:|---|
| **G.711 mu-law (PCMU)** | 64 kbit/s | 8 kHz, 8 bits logarítmico. América do Norte/Japão. RTP payload type **0** |
| **G.711 A-law (PCMA)** | 64 kbit/s | Europa/Brasil. RTP payload type **8** |
| G.722 | 64 kbit/s | Wideband (16 kHz) |
| G.729 | 8 kbit/s | Muito comprimido, mais latência de codificação |
| Opus | 6-510 kbit/s | Adaptativo, voz e música |

- G.711 é "compressão" só no sentido de que 16 bits viram 8 bits por amostra (companding logarítmico). Não usa modelo psicoacústico, então tem latência quase zero e custo de CPU mínimo. Por isso foi usado nos exercícios 3 e 4.

### Troca (trade-off) na escolha do codec

| Mais compressão | Custo |
|---|---|
| Menos bits na rede/disco | Mais CPU, mais **latência** de codificação (blocos maiores, lookahead), mais perda de qualidade, mais sensível a perda de pacote |

## 1.5 Contêiner x codec

- **Codec** = como os dados estão codificados (PCM, AAC, MP3, Opus, H.264, VP8).
- **Contêiner** = o "envelope" que guarda uma ou mais faixas, timestamps e metadados (WAV, MP4, MOV, MKV, WebM, Ogg, MPEG-TS).
- WAV normalmente guarda PCM; MP4 guarda AAC + H.264; MOV aceita PCM (por isso o exercício 2 usou MOV); `mp4mux` **não** aceita PCM.
- No GStreamer: *muxer* junta faixas num contêiner (`qtmux`, `mp4mux`, `matroskamux`, `mpegtsmux`, `wavenc`); *demuxer* separa (`qtdemux`, `matroskademux`, `tsdemux`); `decodebin` descobre os dois sozinho.

## 1.6 Onde isso aparece nos exercícios

- Exercício 2: PCM A (44,1 kHz / 16 bits / estéreo) x PCM B (8 kHz / 16 bits / mono). B soa "abafado" (só até 4 kHz) e mono.
- Exercício 3 e 4: `audioresample` para 8 kHz + `mulawenc` (PCMU, 64 kbit/s).
- [`exercicio-2/simples/01_audio_pcm_wav.c`](../exercicio-2/simples/01_audio_pcm_wav.c): gera WAV com taxa/bits/canais escolhidos e demonstra aliasing.
