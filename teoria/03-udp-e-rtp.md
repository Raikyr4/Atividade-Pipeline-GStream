# 3. Protocolos UDP e RTP

## 3.1 Onde ficam na pilha

```text
Aplicação:   mídia codificada (PCMU, H.264)        -> GStreamer
             RTP (+ RTCP)  ou  MPEG-TS              -> rtppcmupay / mpegtsmux
Transporte:  UDP  (ou TCP)                          -> udpsink / udpsrc
Rede:        IP (endereço, roteamento)
Enlace:      Ethernet / Wi-Fi (MTU ~1500 bytes)
```

RTP **não** é um protocolo de transporte de verdade no sentido do SO: ele roda **em cima** do UDP, dentro da aplicação.

## 3.2 UDP (User Datagram Protocol, RFC 768)

- **Sem conexão**: não há handshake. O transmissor envia mesmo que ninguém esteja ouvindo (por isso o exercício 3 "funciona" sem receptor).
- **Sem garantia de entrega, de ordem ou de não duplicação**. Sem retransmissão, sem controle de congestionamento, sem controle de fluxo.
- Mantém as **fronteiras de mensagem**: cada `send` é um datagrama.
- Cabeçalho de **8 bytes**: porta de origem (16 bits), porta de destino (16), comprimento (16), checksum (16).
- Suporta **multicast** e **broadcast** (um envio, vários receptores).

### Por que UDP para tempo real (e não TCP)

| TCP | Problema para tempo real |
|---|---|
| Retransmite perdas | O pacote retransmitido chega **tarde demais** para ser tocado: inútil e ainda atrasa os seguintes |
| Entrega em ordem (*head-of-line blocking*) | Uma perda segura **todos** os dados seguintes até a retransmissão chegar: travadas |
| Controle de congestionamento | Reduz a taxa bruscamente; a mídia ao vivo não pode "esperar" |
| Handshake de 3 vias | Atraso para começar |

Na mídia em tempo real, é melhor **perder** 20 ms de áudio do que **atrasar** tudo. A aplicação (RTP + jitter buffer) trata ordem, perda e tempo do jeito que convém à mídia.

TCP é usado em streaming **sob demanda** (HLS, DASH, RTMP), onde alguns segundos de buffer escondem as retransmissões.

### Portas e firewall

- Porta identifica o processo: `udpsrc port=5004` "escuta" nessa porta. Dois programas não podem escutar a mesma porta (erro "Address already in use").
- Faixa válida 1-65535. Convenção: RTP em porta **par**, RTCP na ímpar seguinte (5004/5005).
- O firewall do **receptor** precisa liberar UDP de entrada na porta. Wi-Fi público pode ter **isolamento de clientes** (bloqueia tráfego entre dispositivos).

### MTU e fragmentação

- MTU Ethernet = 1500 bytes. Datagramas maiores são fragmentados pelo IP; perder um fragmento perde o datagrama inteiro.
- Por isso: `mpegtsmux alignment=7` (7 x 188 = 1316 bytes) e `rtph264pay` divide quadros grandes em vários pacotes (`mtu=1400` por padrão).

## 3.3 RTP (Real-time Transport Protocol, RFC 3550)

O que o RTP acrescenta ao UDP: **informação de tempo e de sequência**, para o receptor reconstruir o fluxo.

### Cabeçalho fixo: 12 bytes

```text
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|V=2|P|X|  CC   |M|     PT      |       número de sequência     |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                           timestamp                           |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                             SSRC                              |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

| Campo | Bits | Para que serve |
|---|---:|---|
| V (versão) | 2 | Sempre 2 |
| P (padding) | 1 | Há bytes de preenchimento no fim |
| X (extensão) | 1 | Há cabeçalho de extensão |
| CC | 4 | Quantos CSRC (fontes misturadas) seguem |
| **M (marker)** | 1 | Marca evento: fim de um quadro de vídeo, início de fala |
| **PT (payload type)** | 7 | Qual codec. 0 = PCMU, 8 = PCMA, 96-127 = dinâmicos (H.264, Opus...) |
| **Número de sequência** | 16 | +1 a cada pacote. Detecta **perda** e **reordenação**. Volta a 0 depois de 65535 |
| **Timestamp** | 32 | Instante da 1ª amostra, em unidades do **clock-rate** do codec. Permite tocar no ritmo certo e medir jitter |
| **SSRC** | 32 | Identificador aleatório da fonte (distingue fluxos) |

- **Clock-rate**: áudio normalmente = taxa de amostragem (PCMU 8000 Hz). Vídeo = **90000 Hz** sempre.
- **Sequência x timestamp**: a sequência conta *pacotes*; o timestamp conta *tempo de mídia*. Ex.: PCMU com 20 ms por pacote: sequência +1, timestamp **+160** (8000 x 0,020). No vídeo, vários pacotes do mesmo quadro têm o **mesmo** timestamp e o último tem M=1.
- O RTP **não garante** nada (nem entrega, nem QoS): só dá as informações para o receptor lidar com os problemas.

### Payload types estáticos x dinâmicos

| PT | Codec | Clock |
|---:|---|---:|
| 0 | PCMU (G.711 mu-law) | 8000 |
| 3 | GSM | 8000 |
| 8 | PCMA (G.711 A-law) | 8000 |
| 9 | G.722 | 8000 (sim, por erro histórico) |
| 96-127 | Dinâmicos: H.264, Opus, L16... definidos por **SDP** | conforme SDP |

Payload dinâmico exige que os dois lados combinem o significado (SDP ou caps no GStreamer).

### Payloader e depayloader

- **Payloader** (`rtppcmupay`, `rtph264pay`, `rtpopuspay`): pega a mídia codificada, divide em pedaços que caibam na MTU e põe o cabeçalho RTP. Propriedades úteis: `pt`, `mtu`, `max-ptime` / `min-ptime` (ns de mídia por pacote), `config-interval` (H.264).
- **Depayloader** (`rtppcmudepay`, `rtph264depay`): remove o cabeçalho e remonta os quadros.
- Caps RTP no receptor (exercício 3/4):

```text
application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0
```

### Overhead (conta clássica)

PCMU com 20 ms por pacote:

```text
payload = 8000 amostras/s x 0,020 s x 1 byte = 160 bytes
cabeçalhos = RTP 12 + UDP 8 + IP 20 = 40 bytes
pacote = 200 bytes, 50 pacotes/s
taxa IP = 200 x 8 x 50 = 80.000 bit/s = 80 kbit/s  (para 64 kbit/s de áudio: 25% de overhead)
```

| ms por pacote | Payload | Pacotes/s | Taxa IP | Overhead |
|---:|---:|---:|---:|---:|
| 10 | 80 B | 100 | 96 kbit/s | 50% |
| 20 | 160 B | 50 | 80 kbit/s | 25% |
| 40 | 320 B | 25 | 72 kbit/s | 12,5% |
| 128 (exercício 3) | 1024 B | ~7,8 | ~66,5 kbit/s | ~4% |

Pacote maior = menos overhead, porém **mais atraso de empacotamento** (tem que juntar 128 ms antes de enviar) e cada perda corta mais som. 20 ms é o padrão de VoIP.

## 3.4 RTCP (RTP Control Protocol)

- Canal de **controle** paralelo ao RTP (porta RTP + 1). Usa no máximo ~5% da banda.
- **SR** (Sender Report): transmissor informa pacotes/bytes enviados e relaciona timestamp RTP com relógio real (NTP): permite **sincronizar áudio e vídeo** de fluxos diferentes.
- **RR** (Receiver Report): receptor informa **fração perdida**, perdas acumuladas, maior sequência recebida e **jitter entre chegadas**. Serve de feedback de QoS (o transmissor pode baixar o bitrate).
- **SDES** (nome da fonte, CNAME), **BYE** (saída).
- No GStreamer: `rtpbin` gerencia RTP + RTCP + jitter buffer. Os exercícios usaram RTP puro (sem RTCP) com `rtpjitterbuffer` direto.

## 3.5 Protocolos relacionados (para reconhecer)

| Protocolo | Função |
|---|---|
| SDP | Descreve a sessão: IP, porta, codec, PT, clock-rate |
| RTSP | "Controle remoto" de streaming (PLAY, PAUSE) sobre TCP; mídia vai por RTP |
| SIP | Sinalização de chamadas VoIP (convida, toca, atende); mídia por RTP |
| SRTP | RTP com criptografia e autenticação |
| WebRTC | Tempo real no navegador: RTP/SRTP + ICE/STUN/TURN para atravessar NAT |
| HLS / DASH | Streaming adaptativo por HTTP/TCP em segmentos |

## 3.6 Resumo em uma frase

UDP entrega datagramas rápido e sem garantias; RTP põe em cada um **sequência** (ordem e perda), **timestamp** (ritmo e jitter), **SSRC** (fonte) e **PT** (codec); o receptor usa isso no **jitter buffer** para reconstruir a mídia no tempo certo.
