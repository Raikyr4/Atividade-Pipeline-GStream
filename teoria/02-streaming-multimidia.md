# 2. Streaming multimídia: codificação, transmissão e recepção

## 2.1 O que é streaming

- **Streaming** = reproduzir a mídia **enquanto ela chega**, sem baixar o arquivo inteiro antes. Contraste com **download** (baixa tudo, depois toca).
- Tipos:
  - **Sob demanda** (VoD): conteúdo gravado (YouTube, Netflix). Tolera alguns segundos de buffer. Costuma usar HTTP/TCP (HLS, DASH).
  - **Ao vivo** (live): evento acontecendo agora (transmissão esportiva). Atraso de alguns segundos é aceitável.
  - **Interativo / conversacional** (tempo real): videochamada, VoIP, jogos. Exige **baixa latência** (< ~150 ms de boca a ouvido, recomendação ITU-T G.114). Usa RTP/UDP (WebRTC também).
- Os exercícios 3, 4 e 5 são streaming ao vivo de baixa latência sobre UDP.

## 2.2 A cadeia completa

```text
TRANSMISSOR                                                          RECEPTOR
captura -> pré-proc. -> CODIFICAÇÃO -> EMPACOTAMENTO -> TRANSMISSÃO ~~rede~~> RECEPÇÃO -> buffer de jitter -> desempacota -> DECODIFICAÇÃO -> sincroniza -> exibe/toca
(mic/câm.)  (escala,    (comprime)     (RTP / MPEG-TS)  (UDP/IP)              (UDP)      (reordena, espera)  (tira cabeçalho) (descomprime)   (relógio)   (sink)
            reamostra)
```

| Etapa | O que faz | Elementos GStreamer dos exercícios |
|---|---|---|
| Captura / geração | Produz amostras ou quadros brutos | `audiotestsrc`, `autoaudiosrc`, `videotestsrc`, `autovideosrc`, `filesrc`+`decodebin` |
| Pré-processamento | Ajusta formato, taxa, resolução | `audioconvert`, `audioresample`, `videoconvert`, `videoscale`, `videorate` |
| Codificação | Comprime | `mulawenc` (PCMU), `x264enc` (H.264), `opusenc`, `avenc_aac` |
| Empacotamento | Divide em pacotes com cabeçalho de tempo/sequência | `rtppcmupay`, `rtph264pay`, `mpegtsmux` |
| Transmissão | Envia pela rede | `udpsink host= port=` |
| Recepção | Recebe datagramas | `udpsrc port= caps=` |
| Buffer de jitter | Reordena, absorve variação de atraso, detecta perda | `rtpjitterbuffer latency=`, `tsdemux latency=` |
| Desempacotamento | Remove cabeçalhos, remonta quadros | `rtppcmudepay`, `rtph264depay`, `tsdemux` |
| Decodificação | Descomprime | `mulawdec`, `avdec_h264`, `opusdec` |
| Apresentação | Toca no tempo certo (relógio) | `autoaudiosink`, `autovideosink` |

## 2.3 Codificação de vídeo (o necessário)

- Vídeo bruto é enorme: 640 x 360 x 1,5 bytes (I420) x 25 fps = **8,64 MB/s (~69 Mbit/s)**. H.264 a 500 kbit/s = ~138x menor.
- **Formato de cor**: RGB (3 bytes/pixel) x **YUV/YCbCr** (luminância Y + crominância). **I420** = YUV 4:2:0: crominância em 1/4 da resolução (o olho é menos sensível à cor) = 1,5 bytes por pixel. GRAY8 = 1 byte por pixel (só Y).
- Redundâncias exploradas:
  - **Espacial** (intra-quadro): pixels vizinhos parecidos. Transformada (DCT), quantização, codificação entrópica, como um JPEG.
  - **Temporal** (inter-quadro): quadros seguidos parecidos. **Estimativa/compensação de movimento**: codifica só "o que mudou e para onde moveu".
- Tipos de quadro:
  - **I** (intra): independente, como uma foto. Grande. **IDR** = quadro I que "zera" as referências: o decodificador pode começar nele.
  - **P** (preditivo): referencia quadros anteriores. Menor.
  - **B** (bidirecional): referencia anteriores e **futuros**. Menor ainda, mas exige reordenação = **mais latência**. `tune=zerolatency` desliga B-frames e lookahead.
- **GOP** (Group of Pictures): sequência que começa num I/IDR. `key-int-max` no `x264enc` limita o tamanho do GOP. GOP longo = melhor compressão, mas quem entra no meio espera mais pela imagem e um erro se propaga até o próximo I.
- **SPS/PPS** (H.264): parâmetros de configuração (resolução, perfil). O decodificador precisa deles antes do primeiro quadro. `h264parse config-interval=-1` os repete antes de cada IDR.
- **Bitrate**: CBR (constante, previsível para a rede) x VBR (varia com a complexidade da cena). `x264enc bitrate=` em kbit/s.
- **speed-preset**: ultrafast ... veryslow. Mais lento = melhor compressão no mesmo bitrate, mais CPU e mais latência.

## 2.4 Formatos de transporte

| | RTP | MPEG-TS |
|---|---|---|
| O que é | Protocolo de transporte de tempo real (cabeçalho por pacote) | Contêiner de transmissão (pacotes fixos de **188 bytes**) |
| Origem | IETF (RFC 3550), VoIP, WebRTC | TV digital (DVB, ISDB-Tb), IPTV |
| Faixas | Uma sessão RTP por mídia (áudio e vídeo em portas separadas) | Várias faixas multiplexadas no mesmo fluxo (PIDs, tabelas PAT/PMT) |
| Sobre UDP | Sim | Sim (7 x 188 = 1316 bytes por datagrama) |
| Exercícios | 3 e 4 (áudio PCMU) | 4 parte 1 e 5 (vídeo H.264), VLC `udp://@:5000` |

- Quem entra no meio de um MPEG-TS lê PAT/PMT (repetidas periodicamente) e espera um IDR.
- Streaming por HTTP (HLS/DASH) divide o vídeo em segmentos de alguns segundos sobre TCP. Escala bem e passa por firewall, mas tem latência de vários segundos.

## 2.5 Recepção e reprodução

- O receptor **não sabe** o formato do que chega por UDP: precisa ser **declarado** (caps do `udpsrc`) ou descrito por um **SDP** (Session Description Protocol), que é o que o VLC usa para RTP dinâmico. PCMU payload 0 é tipo estático: o VLC reconhece sem SDP.
- **Buffering**: guardar um pouco antes de tocar para absorver jitter (ver [04](04-latencia-jitter-buffer-perda.md)).
- **Sincronização**: cada buffer tem um **PTS** (presentation timestamp). O sink espera o relógio chegar ao PTS para apresentar (`sync=true`). Áudio e vídeo ficam alinhados (*lip sync*) porque usam o mesmo relógio da pipeline. No RTP, o timestamp + RTCP Sender Report fazem esse papel entre fluxos diferentes.
- **Decodificador precisa de ponto de entrada**: no vídeo, um IDR com SPS/PPS. Sem isso: "recebendo pacotes, mas sem vídeo" (exercício 5).

## 2.6 Taxa de bits e banda

```text
taxa de vídeo bruto = largura x altura x bytes_por_pixel x fps x 8   (bit/s)
taxa de áudio PCM   = taxa_amostragem x bits x canais                (bit/s)
taxa na rede        = taxa do codec + overhead de cabeçalhos (RTP/UDP/IP)
```

Exemplo (exercício 5): 640x360 @ 25 fps, alvo 500 kbit/s, MPEG-TS. Com imagem simples (`pattern=ball`) o servidor mediu ~210 kbit/s reais: o codificador gasta menos bits quando a cena é fácil.

## 2.7 Qualidade de serviço (QoS) e problemas típicos

| Problema | Efeito em áudio | Efeito em vídeo | Causa comum |
|---|---|---|---|
| Latência alta | Conversa "atropelada", eco perceptível | Atraso entre ação e imagem | Buffers grandes, codificador com lookahead, rede longa |
| Jitter | Picotes se o buffer é pequeno | Travadas, quadros atrasados | Wi-Fi, congestionamento |
| Perda de pacotes | Cliques, cortes de 20 ms | Blocos/artefatos até o próximo I | Congestionamento, sinal fraco |
| Banda insuficiente | Perda em rajada | Perda, travamento | Bitrate maior que o enlace |
| Falta de IDR | - | Tela preta por segundos | GOP longo (`key-int-max` ausente) |
