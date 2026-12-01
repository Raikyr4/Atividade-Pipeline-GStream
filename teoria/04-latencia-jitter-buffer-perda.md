# 4. Latência, jitter, buffering e perda de pacotes

## 4.1 Latência (atraso)

**Latência** = tempo entre o evento na origem e sua apresentação no destino ("boca a ouvido", "câmera a tela"). É um **atraso**, medido em ms.

Componentes (somam):

| Componente | Origem | Exemplo nos exercícios |
|---|---|---|
| Captura / bufferização da fonte | Tamanho do bloco do microfone/placa | `audiotestsrc` com 1024 amostras = 128 ms por buffer a 8 kHz |
| **Empacotamento** | Juntar N ms de mídia antes de enviar | `max-ptime=20 ms` |
| **Codificação** | Lookahead, B-frames, threads por quadro | `x264enc` sem `tune=zerolatency`: **~439 ms**; com: ~2 ms |
| Serialização | Tempo de "colocar os bits no fio" = tamanho / banda | Desprezível em rede local |
| **Propagação** | Distância / velocidade do sinal | ~5 ms por 1000 km de fibra |
| Filas nos roteadores | Congestionamento | Varia: é a principal causa de **jitter** |
| **Buffer de jitter** | Espera proposital no receptor | `rtpjitterbuffer latency=50` ou `500`; `tsdemux latency=700` (padrão) |
| Decodificação + renderização | Decodificador, sincronização com o relógio, tela | |

- Referência ITU-T G.114 para conversa: **até ~150 ms** de ida é bom; acima de ~400 ms é ruim para interação.
- **Latência não é largura de banda**: um link pode ter muita banda e muita latência (satélite) ou o contrário.
- No GStreamer, cada elemento informa sua latência numa *query* de latência; a pipeline soma e o sink atrasa a apresentação por esse total. No exercício 4: jitter buffer de 50 ms resultou em **70 ms** de latência da pipeline; 500 ms em **520 ms**.

## 4.2 Jitter

**Jitter** = **variação** do atraso entre pacotes consecutivos. **Não** é o atraso em si.

```text
transmissor envia a cada 20 ms:   0    20    40    60    80   (ms)
chegada sem jitter:              50    70    90   110   130   -> intervalo constante 20 ms (latência 50 ms, jitter 0)
chegada com jitter:              50    95    92   140   131   -> intervalos irregulares, até fora de ordem
```

- Causas: filas variáveis nos roteadores, Wi-Fi (retransmissões no enlace, disputa do meio), rotas diferentes, CPU ocupada.
- Consequência sem tratamento: o áudio toca em "solavancos"; pacotes que chegam depois da hora de tocar são inúteis.
- **Cálculo do RTP (RFC 3550)**: para pacotes i-1 e i, com S = timestamp RTP e R = chegada:

```text
D = (R_i - R_{i-1}) - (S_i - S_{i-1})     diferença entre o intervalo de chegada e o de envio
J = J + (|D| - J) / 16                     média móvel suavizada (o "avg-jitter" do rtpjitterbuffer é parecido)
```

- Exemplo real (exercício 4): `ping` do PC ao celular no hotspot variou de **6 a 91 ms** (média 44 ms): essa variação é o jitter do Wi-Fi.
- No loopback (127.0.0.1) o jitter medido foi ~6 ms; com `netsim` (atrasos de 0 a 120 ms em 30% dos pacotes) subiu para ~51-63 ms.

## 4.3 Buffering e o buffer de jitter

- **Buffer de jitter** (*jitter buffer*, *playout buffer*): fila no receptor que **segura** os pacotes por um tempo fixo (ou adaptativo) antes de tocar.
  - Reordena pelo número de sequência.
  - Entrega em ritmo constante, pelo timestamp.
  - Pacote que chega **depois do prazo** é descartado (conta como atrasado, `num-late`, e na prática equivale a perdido).
  - Pacote que nunca chega: marcado como perdido (`num-lost`); `do-lost=true` avisa os elementos seguintes para esconderem a falha.
- **A troca fundamental**:

| Buffer pequeno (ex.: 50 ms) | Buffer grande (ex.: 500 ms) |
|---|---|
| Baixa latência (bom para conversa) | Latência alta (conversa difícil) |
| Pouca tolerância a jitter: muitos `num-late`, áudio picotado | Absorve jitter grande: quase nenhum `num-late` |

- Regra prática: o buffer precisa ser **maior que a variação de atraso** esperada. Buffers adaptativos (WebRTC, `rtpjitterbuffer mode=`) ajustam o tamanho conforme o jitter medido.
- **Não recupera perdas**: se o pacote sumiu na rede, nenhum buffer o traz de volta.
- Outros buffers na pipeline: `queue` (fila entre threads), `tsdemux latency`, buffer do socket (`udpsrc buffer-size`), cache do VLC.

### Resultado do exercício 4 (memorize)

| Rede | Buffer | Perdidos | `num-late` | Latência |
|---|---:|---:|---:|---:|
| loopback | 50 ms | 0% | 0 | 70 ms |
| loopback | 500 ms | 0% | 0 | 520 ms |
| loopback + netsim | 50 ms | **26,8%** | **263** | 70 ms |
| loopback + netsim | 500 ms | **1,4%** | 0 | 520 ms |

- Sem jitter: as duas configurações entregam tudo; só muda o atraso. Rede local "boa" **não demonstra** a troca.
- Com jitter de até 120 ms: 50 ms descarta ~1 em 4 pacotes; 500 ms absorve tudo e sobra só o ~1% que o `netsim` derruba de propósito.

## 4.4 Perda de pacotes

- **Causas**: congestionamento (fila do roteador cheia: descarta), erros no enlace (Wi-Fi fraco), buffer do socket do receptor cheio, pacote atrasado além do buffer de jitter.
- **Detecção**: lacuna no **número de sequência** RTP (ex.: chegaram 101, 102, 104: o 103 se perdeu ou está atrasado).
- **Medida**: taxa de perda = perdidos / (recebidos + perdidos). RTCP RR informa a "fração perdida".
- **Efeitos**: áudio com cliques/cortes (cada pacote de 20 ms perdido = 20 ms de silêncio); vídeo com blocos e artefatos que **se propagam** até o próximo quadro I (porque P e B dependem de quadros anteriores).
- **Tolerância**: voz aceita ~1-3% de perda com ocultação; vídeo é mais sensível.
- Perdas em **rajada** são piores que perdas espalhadas.

### Como lidar

| Técnica | Como funciona | Custo |
|---|---|---|
| **Ocultação** (PLC, *packet loss concealment*) | Receptor "inventa" o trecho: repete o último, interpola, silêncio suave | Nenhum na rede; qualidade cai |
| **FEC** (*forward error correction*) | Envia redundância (ex.: XOR de pacotes, ou cópia em baixa qualidade do anterior) para reconstruir sem retransmitir | Mais banda |
| **Retransmissão seletiva** (RTX/NACK) | Receptor pede só o que faltou; útil se o RTT é menor que o buffer | Mais latência; não serve para RTT alto |
| **Intercalação** (*interleaving*) | Espalha amostras vizinhas por pacotes diferentes: uma perda vira vários buracos pequenos | Mais latência |
| Pacotes menores | Cada perda corta menos mídia (20 ms em vez de 128 ms) | Mais overhead |
| Mais quadros-chave (vídeo) | Erro dura menos (até o próximo IDR) | Mais bits |
| Adaptar bitrate | Baixar a taxa quando há perda (feedback RTCP) | Qualidade menor |

## 4.5 Relação entre os conceitos

```text
rede variavel --> JITTER --> precisa de BUFFER --> buffer aumenta a LATENCIA
                    |
                    +--> buffer pequeno demais --> pacotes atrasados = PERDA efetiva
```

Escolher o buffer = escolher entre **atraso** e **cortes**. Aplicação interativa: buffer pequeno, aceita alguma perda. Transmissão ao vivo unidirecional: buffer maior, quase sem cortes.

## 4.6 Perguntas que costumam cair

1. *Jitter e latência são a mesma coisa?* Não. Latência é o atraso; jitter é a variação desse atraso.
2. *Aumentar o buffer de jitter resolve perda de pacotes?* Não. Resolve **atraso variável** (pacotes que chegariam tarde). Pacote perdido na rede continua perdido.
3. *Por que testar na mesma máquina não mostra diferença entre 50 e 500 ms?* Porque no loopback quase não há jitter; todos os pacotes chegam bem antes de qualquer prazo.
4. *O que é `num-late`?* Pacotes que chegaram depois do tempo de apresentação; o jitter buffer descarta.
5. *Por que o primeiro quadro de vídeo demora?* O decodificador precisa de um IDR (+ SPS/PPS). Com GOP de 250 quadros a 25 fps, pode levar até 10 s.
6. *Qual a latência mínima do receptor de áudio do exercício 4?* Pelo menos a do jitter buffer (50 ms), mais a do sink (~20 ms): 70 ms medidos.
