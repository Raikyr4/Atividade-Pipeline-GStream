MATÉRIA: SISTEMAS MULTIMÍDIA

GRUPO:

RAIKY SAHB
PEDRO MACEDO

EXERCICIOS:

- [exercicio-1](exercicio-1/README.md): pipeline de video com GStreamer
- [exercicio-2](exercicio-2/README.md): H.264 e PCM em MOV
- [exercicio-3](exercicio-3/README.md): streaming de audio RTP/UDP (local)
- [exercicio-4](exercicio-4/README.md): streaming entre dispositivos (RTP/UDP entre duas maquinas + teste com VLC)
- [exercicio-5](exercicio-5/README.md): diagnostico de desempenho (FPS, CPU, MPEG-TS/UDP) e interfaces GTK do servidor e do cliente

ESTUDO PARA A PROVA:

- **Guia e simulado online:** <https://raikyr4.github.io/Atividade-Pipeline-GStream/>. Aba "Guia em capitulos": todo o conteudo explicado do zero, como uma historia em 20 capitulos (imagem, compressao, MPEG, som, audio digital, redes, UDP/RTP, QoS, GStreamer, C e os exercicios 1 a 5). Aba "Simulado": 167 questoes (objetivas, calculos e discursivas com resposta-modelo). Fonte em [prova-simulada/fonte/](prova-simulada/fonte/); publicado pelo workflow [pages.yml](.github/workflows/pages.yml) a cada push em `prova-simulada/`
- **[RECEITAS-PRATICA.md](RECEITAS-PRATICA.md): trechos prontos para a parte pratica.** Roteiro do dia da prova, tabela "se pedirem X, use Y", pipelines prontas (audio, RTP PCMU/PCMA, tee, netsim, video, MPEG-TS) e trechos de C (propriedades, caps, pad-added, tee, probes, GMainLoop, EOS, GTK)
- [modelos/modelo_base.c](modelos/modelo_base.c): programa modelo para copiar na prova (`transmissor`, `receptor`, `local`), com validacao de argumentos, estatisticas do jitter buffer, EOS e probes prontas. Basta trocar as pipelines nos `#define`
- [prova-simulada/PROVA.md](prova-simulada/PROVA.md) e [GABARITO.md](prova-simulada/GABARITO.md): prova simulada em texto, com parte pratica em C
- [RESUMO-PROVA.md](RESUMO-PROVA.md): resumo de tudo que cai (teoria + pipelines prontas)
- [teoria/](teoria/README.md): audio digital, streaming, UDP/RTP, latencia/jitter/perda, pipelines GStreamer, cola da API e perguntas de treino
- `exercicio-N/simples/`: codigos curtos e comentados de cada exercicio, para adaptar na prova pratica. Compile no Windows com `scripts/compilar-simples.ps1`
