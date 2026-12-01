# Teoria para a prova

Material de estudo dos tópicos da parte teórica, com exemplos tirados dos exercícios deste repositório. O resumo de uma página está em [`../RESUMO-PROVA.md`](../RESUMO-PROVA.md).

1. [Som e áudio digital: amostragem, PCM e compressão](01-som-e-audio-digital.md)
2. [Streaming multimídia: codificação, transmissão e recepção](02-streaming-multimidia.md)
3. [Protocolos UDP e RTP](03-udp-e-rtp.md)
4. [Latência, jitter, buffering e perda de pacotes](04-latencia-jitter-buffer-perda.md)
5. [Estrutura e funcionamento de pipelines multimídia (GStreamer)](05-pipelines-gstreamer.md)
6. [Cola da API do GStreamer para a parte prática](06-cola-api-gstreamer.md)
7. [Perguntas de treino com resposta](07-perguntas-de-treino.md)

Códigos simples e comentados de cada exercício (ponto de partida para a prova prática):

| Pasta | Conteúdo |
|---|---|
| [`exercicio-1/simples`](../exercicio-1/simples/README.md) | Esqueleto, elementos na mão, `tee` com dois ramos, pad probe |
| [`exercicio-2/simples`](../exercicio-2/simples/README.md) | WAV com taxa/bits/canais, conversão para MOV (texto e na mão) |
| [`exercicio-3/simples`](../exercicio-3/simples/README.md) | Transmissor e receptor RTP/PCMU |
| [`exercicio-4/simples`](../exercicio-4/simples/README.md) | RTP entre dispositivos, estatísticas por segundo, `netsim` |
| [`exercicio-5/simples`](../exercicio-5/simples/README.md) | Vídeo H.264/MPEG-TS/UDP, interfaces GTK do servidor e do cliente |

Compilar qualquer um no Windows: `powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 <arquivo.c> [-Gtk gtk4]` (da raiz do repositório).
