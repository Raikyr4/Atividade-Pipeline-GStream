# 7. Perguntas de treino (com resposta)

Tente responder antes de abrir a resposta.

## Áudio digital

<details><summary>1. O que diz o teorema de Nyquist? Qual taxa mínima para gravar até 20 kHz?</summary>

A taxa de amostragem precisa ser maior que o dobro da maior frequência do sinal: fs > 2 x fmax. Para 20 kHz, mais de 40 kHz. O CD usa 44,1 kHz (sobra margem para o filtro anti-aliasing).
</details>

<details><summary>2. O que é aliasing e como evitar?</summary>

Frequências acima de fs/2 aparecem como frequências falsas mais baixas depois da amostragem (ex.: 5 kHz a 8 kHz vira 3 kHz). Evita-se com filtro passa-baixa (anti-aliasing) antes do conversor A/D, ou com taxa de amostragem maior.
</details>

<details><summary>3. Calcule a taxa de bits do PCM do CD e da telefonia.</summary>

CD: 44.100 x 16 x 2 = 1.411.200 bit/s (1.411,2 kbit/s). Telefonia G.711: 8.000 x 8 x 1 = 64.000 bit/s.
</details>

<details><summary>4. Quanto ocupa 3 minutos de áudio PCM 48 kHz, 16 bits, estéreo?</summary>

48.000 x 16 x 2 = 1.536.000 bit/s = 192.000 bytes/s. x 180 s = 34.560.000 bytes (~34,6 MB).
</details>

<details><summary>5. O que muda ao passar de 8 para 16 bits por amostra?</summary>

A quantização fica 256 vezes mais fina (256 para 65.536 níveis). O ruído de quantização cai e a faixa dinâmica sobe de ~48 dB para ~96 dB (~6 dB por bit). A taxa de bits dobra.
</details>

<details><summary>6. Diferença entre compressão com perda e sem perda? Dê exemplos.</summary>

Sem perda reconstrói exatamente o original (FLAC, ALAC). Com perda descarta o que o ouvido não percebe usando modelo psicoacústico (mascaramento), alcançando taxas bem menores (MP3, AAC, Opus, Vorbis).
</details>

<details><summary>7. Por que o G.711 (PCMU) foi usado nos exercícios?</summary>

É simples, padronizado para RTP (payload type 0, estático), não exige SDP, tem latência de codificação praticamente nula e custo de CPU mínimo. Desvantagem: só 8 kHz mono (qualidade de telefone) e 64 kbit/s.
</details>

<details><summary>8. O que é mu-law?</summary>

Quantização logarítmica (companding): mais níveis para amplitudes pequenas, menos para grandes. Com 8 bits obtém qualidade de voz parecida com ~13-14 bits lineares.
</details>

## Streaming e protocolos

<details><summary>9. Por que streaming em tempo real usa UDP e não TCP?</summary>

TCP retransmite perdas e entrega em ordem: um pacote perdido segura todos os seguintes (head-of-line blocking) e a retransmissão chega tarde demais para ser tocada. Em tempo real é melhor perder um pedaço do que atrasar tudo. UDP é sem conexão e sem retransmissão; o RTP + jitter buffer cuidam de ordem e tempo.
</details>

<details><summary>10. Quais campos do cabeçalho RTP e para que servem?</summary>

Versão, padding, extensão, CC, marker (fim de quadro), payload type (codec), número de sequência (perda e reordenação), timestamp (ritmo de reprodução e jitter, em unidades do clock-rate), SSRC (identifica a fonte). 12 bytes fixos.
</details>

<details><summary>11. Diferença entre número de sequência e timestamp no RTP?</summary>

Sequência conta pacotes (+1 por pacote). Timestamp conta tempo de mídia (+160 por pacote de 20 ms em PCMU a 8 kHz). Pacotes de um mesmo quadro de vídeo têm o mesmo timestamp e sequências diferentes.
</details>

<details><summary>12. O que é RTCP?</summary>

Protocolo de controle que acompanha o RTP (porta + 1). Relatórios do transmissor (SR: pacotes enviados, relação com relógio real para sincronizar áudio e vídeo) e do receptor (RR: fração perdida, jitter). Usa até ~5% da banda.
</details>

<details><summary>13. Calcule a taxa na rede de PCMU com pacotes de 20 ms.</summary>

Payload 160 bytes + RTP 12 + UDP 8 + IP 20 = 200 bytes, 50 pacotes/s: 200 x 8 x 50 = 80 kbit/s.
</details>

<details><summary>14. Por que o receptor (udpsrc) precisa de caps?</summary>

O UDP só entrega bytes; não informa que o conteúdo é RTP, qual codec, nem o clock-rate. As caps declaram o formato (ou um SDP faz isso) e precisam coincidir com o transmissor.
</details>

<details><summary>15. O que é payload type dinâmico?</summary>

Valores 96-127, sem significado fixo. Transmissor e receptor combinam o codec via SDP (ou caps). Usado em H.264, Opus, L16 etc.
</details>

<details><summary>16. Diferença entre RTP e MPEG-TS?</summary>

RTP é um protocolo de transporte de tempo real com cabeçalho por pacote (sequência, timestamp), uma sessão por mídia. MPEG-TS é um contêiner de transmissão com pacotes fixos de 188 bytes, multiplexando várias faixas num fluxo (TV digital). Os dois podem ir sobre UDP.
</details>

<details><summary>17. O que é GOP e por que key-int-max importa?</summary>

GOP é a sequência de quadros entre dois quadros-chave (I/IDR). O receptor só começa a decodificar num IDR. Com o padrão do x264 (250 quadros), quem entra no meio pode esperar 10 s a 25 fps. No exercício 5, key-int-max=25 baixou o tempo até o 1º quadro de ~7 s para ~1,1 s.
</details>

<details><summary>18. Para que servem tune=zerolatency e config-interval=-1?</summary>

zerolatency desliga lookahead e B-frames do x264 (latência de codificação de ~439 ms para ~2 ms no exercício). config-interval=-1 no h264parse repete SPS/PPS antes de cada IDR, para quem entra no meio do fluxo conseguir configurar o decodificador.
</details>

## Latência, jitter, perda

<details><summary>19. Defina latência, jitter e perda.</summary>

Latência: atraso total da origem ao destino. Jitter: variação desse atraso entre pacotes. Perda: pacotes que não chegam (ou chegam tarde demais para serem usados).
</details>

<details><summary>20. Como funciona o jitter buffer e qual a troca envolvida?</summary>

Segura os pacotes por um tempo (latency), reordena pela sequência e entrega no ritmo dos timestamps. Pacotes que chegam depois do prazo são descartados. Buffer maior absorve mais jitter mas aumenta o atraso; menor dá menos atraso e mais cortes.
</details>

<details><summary>21. Aumentar o buffer resolve perda de pacotes?</summary>

Não. Resolve atraso variável. Pacote perdido na rede continua perdido; precisa de FEC, retransmissão ou ocultação.
</details>

<details><summary>22. Interprete o resultado do exercício 4 com netsim.</summary>

Com atrasos de até 120 ms, buffer de 50 ms teve 26,8% de perda (263 atrasados): áudio picotado, latência 70 ms. Buffer de 500 ms: 1,4% de perda (só o descarte proposital do netsim) e 0 atrasados, mas 520 ms de latência.
</details>

<details><summary>23. Cite técnicas contra perda de pacotes.</summary>

Ocultação (repetir/interpolar), FEC (redundância), retransmissão seletiva (NACK, se o RTT permitir), intercalação, pacotes menores, mais quadros-chave no vídeo, redução de bitrate.
</details>

<details><summary>24. Quais as fontes de latência numa transmissão de vídeo?</summary>

Captura, codificação (lookahead, B-frames), empacotamento, rede (propagação, filas), jitter buffer / demux (tsdemux 700 ms por padrão), decodificação e sincronização no sink.
</details>

<details><summary>25. Por que na mesma máquina 50 ms e 500 ms dão o mesmo resultado?</summary>

No loopback quase não há jitter (~6 ms); todos os pacotes chegam antes de qualquer prazo. Só muda a latência (70 x 520 ms).
</details>

## GStreamer

<details><summary>26. O que são elemento, pad, caps, bin e pipeline?</summary>

Elemento: bloco de processamento. Pad: porta de entrada (sink) ou saída (src). Caps: formato aceito/produzido por um pad. Bin: elemento que contém outros. Pipeline: bin principal com relógio e bus.
</details>

<details><summary>27. Quais os estados de uma pipeline?</summary>

NULL (nada alocado), READY (recursos abertos), PAUSED (preroll: primeiro buffer no sink, relógio parado), PLAYING (fluindo). Voltar a NULL libera tudo.
</details>

<details><summary>28. Tipos de pad e um exemplo de cada.</summary>

Always (sink do videoconvert), sometimes (src do decodebin/tsdemux, ligado em pad-added), request (src_%u do tee, video_%u do qtmux).
</details>

<details><summary>29. Por que usar queue depois do tee?</summary>

O queue cria uma nova thread por ramo. Sem ele, um ramo bloqueado (sink esperando o relógio ou o preroll) trava os outros e a pipeline pode não sair de PAUSED.
</details>

<details><summary>30. capsfilter converte o formato?</summary>

Não. Só restringe a negociação. Quem converte é videoconvert, videoscale, videorate, audioconvert, audioresample.
</details>

<details><summary>31. Para que serve o bus? Os dados passam por ele?</summary>

Leva mensagens (erro, EOS, mudança de estado) das threads de streaming para a aplicação. Os dados de mídia não passam pelo bus; passam pelos pads.
</details>

<details><summary>32. O que é EOS e por que é importante ao gravar arquivo?</summary>

End Of Stream: evento de fim de fluxo. Muxers (qtmux, mp4mux) gravam o índice no fim; sem EOS o arquivo fica corrompido. No terminal, gst-launch-1.0 -e envia EOS no Ctrl+C.
</details>

<details><summary>33. gst_bus_timed_pop_filtered x gst_bus_add_watch?</summary>

O primeiro espera (bloqueia) por uma mensagem; bom para linha de comando. O segundo registra um callback no GMainLoop e não bloqueia; obrigatório em interfaces gráficas.
</details>

<details><summary>34. Por que não chamar funções GTK dentro de uma pad probe?</summary>

A probe roda na thread de streaming; a GTK só pode ser usada na thread principal. Usa-se g_idle_add para agendar a atualização no loop principal.
</details>

<details><summary>35. O que é pad probe?</summary>

Callback instalado num pad que é chamado para cada buffer (ou evento) que passa. Serve para medir (contar quadros, PTS, primeiro quadro) ou alterar o fluxo (DROP).
</details>

<details><summary>36. Qual a diferença entre gst_parse_launch e montar na mão?</summary>

gst_parse_launch usa a sintaxe do gst-launch e liga pads dinâmicos/request sozinho; montar na mão usa gst_element_factory_make, gst_bin_add_many, gst_element_link_many e exige tratar pad-added e request pads, mas dá controle total.
</details>

<details><summary>37. Como saber as propriedades e os tipos de um elemento?</summary>

gst-inspect-1.0 nome_do_elemento.
</details>

<details><summary>38. O que significa "PLAYING não garante vídeo"?</summary>

A pipeline pode estar em PLAYING, recebendo pacotes, mas sem IDR/SPS/PPS para decodificar: tela preta. O exercício 5 detecta isso com probes (1º pacote x 1º quadro).
</details>
