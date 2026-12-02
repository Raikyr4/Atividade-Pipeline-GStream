/* Bloco 4: GStreamer (conceitos, gst-launch, API C) e resultados dos exercicios */

/* ---------- GStreamer: conceitos e linha de comando ---------- */
mc("gstcli", `Na pipeline <code>videotestsrc ! videoconvert ! autovideosink</code>, os papéis dos elementos são:`,
  ["Fonte, processamento (conversão de formato) e saída (sink)",
   "Saída, fonte e conversão",
   "Codificador, muxer e decodificador",
   "Três fontes de vídeo em paralelo"],
  0, `Todo pipeline segue Fonte -> Processamento -> Saída. O <code>!</code> liga o pad src de um elemento ao pad sink do próximo.`);

mc("gstcli", `Qual comando mostra as <b>propriedades</b>, pads e caps de um elemento?`,
  ["gst-inspect-1.0 videotestsrc",
   "gst-launch-1.0 videotestsrc",
   "gst-device-monitor-1.0 videotestsrc",
   "gst-play-1.0 --props videotestsrc"],
  0, `<code>gst-inspect-1.0</code> sem argumento lista todos os plugins. <code>gst-device-monitor-1.0 Video</code> lista câmeras disponíveis.`);

mc("gstcli", `Em <code>videotestsrc ! video/x-raw,width=320,height=240 ! autovideosink</code>, o trecho do meio é:`,
  ["Um capsfilter: restringe o formato negociado entre os elementos; quem gera 320x240 é o videotestsrc",
   "Um elemento que redimensiona qualquer vídeo para 320x240",
   "Um codificador de vídeo",
   "O tamanho da janela, não do fluxo"],
  0, `Se a fonte não conseguir produzir aquele formato, a negociação falha (not-negotiated). Para redimensionar de verdade é preciso <code>videoscale</code> antes das caps; para mudar FPS, <code>videorate</code>.`);

mc("gstcli", `Os estados de um elemento GStreamer, na ordem, são:`,
  ["NULL, READY, PAUSED, PLAYING",
   "STOP, START, RUN, END",
   "INIT, OPEN, PLAY, CLOSE",
   "READY, NULL, PLAYING, PAUSED"],
  0, `NULL: nada alocado. READY: recursos alocados. PAUSED: dados fluindo até o sink, que segura o primeiro buffer (preroll). PLAYING: o relógio corre.`);

mc("gstcli", `Qual pipeline recebe áudio RTP PCMU corretamente?`,
  ["udpsrc port=5004 caps=\"application/x-rtp,media=audio,clock-rate=8000,encoding-name=PCMU,payload=0\" ! rtpjitterbuffer latency=200 ! rtppcmudepay ! mulawdec ! audioconvert ! autoaudiosink",
   "udpsrc port=5004 ! rtpjitterbuffer ! rtppcmudepay ! mulawdec ! autoaudiosink",
   "udpsrc port=5004 caps=\"audio/x-raw\" ! mulawdec ! autoaudiosink",
   "udpsink port=5004 ! rtppcmupay ! mulawenc ! autoaudiosink"],
  0, `O UDP não diz o que traz: sem <code>caps</code> no udpsrc o rtpjitterbuffer e o depay não sabem o formato. Também falta audioconvert antes do sink na segunda opção.`);

mc("gstcli", `Por que um <code>tee</code> precisa de um <code>queue</code> no começo de cada ramo?`,
  ["Cada queue cria uma thread nova; sem isso um ramo bloqueado (por exemplo um sink sincronizado) trava os outros e a pipeline pode não sair do preroll",
   "O tee só aceita um ramo sem queue",
   "O queue comprime o vídeo",
   "O queue converte o formato de pixel"],
  0, `Padrão: <code>... ! tee name=t  t. ! queue ! ramo1  t. ! queue ! ramo2</code>.`);

mc("gstcli", `No transmissor de vídeo do exercício 5, por que se usa <code>x264enc tune=zerolatency</code>?`,
  ["Desliga o lookahead e os quadros B, que fazem o encoder segurar quadros antes de emitir; a latência do encoder caiu de ~439 ms para ~2 ms",
   "Aumenta a qualidade em troca de latência",
   "Torna o vídeo sem perdas",
   "Muda o contêiner para MPEG-TS"],
  0, `Sem zerolatency o x264 espera vários quadros para decidir melhor. Bom para arquivo, ruim para ao vivo.`);

mc("gstcli", `Para que serve <code>key-int-max=25</code> no x264enc a 25 quadros/s?`,
  ["Forçar um quadro-chave (IDR) a cada 1 s, para um receptor que entra no meio começar a mostrar rápido",
   "Limitar a taxa a 25 kbit/s",
   "Usar 25 quadros B seguidos",
   "Definir a resolução em 25 linhas"],
  0, `O decodificador só começa num IDR. Com GOP longo o receptor ficava ~7 s sem imagem; com key-int-max o primeiro quadro passou a sair em ~1 s.`);

mc("gstcli", `E <code>h264parse config-interval=-1</code>?`,
  ["Repete SPS/PPS antes de cada quadro IDR, para o decodificador ter os parâmetros mesmo entrando no meio do fluxo",
   "Desliga o parser",
   "Envia SPS/PPS só no primeiro quadro",
   "Muda o perfil para Baseline"],
  0, `SPS/PPS são os parâmetros de sequência e imagem do H.264. Sem eles o avdec_h264 não decodifica nada.`);

mc("gstcli", `Qual pipeline transmite vídeo H.264 em MPEG-TS por UDP com baixa latência?`,
  ["videotestsrc is-live=true ! videoconvert ! x264enc tune=zerolatency key-int-max=25 ! h264parse config-interval=-1 ! mpegtsmux alignment=7 ! udpsink host=127.0.0.1 port=5000 sync=false",
   "videotestsrc ! mpegtsmux ! x264enc ! udpsink port=5000",
   "videotestsrc ! x264enc ! udpsrc host=127.0.0.1 port=5000",
   "videotestsrc ! h264parse ! x264enc ! mp4mux ! udpsink port=5000"],
  0, `Ordem certa: fonte -> converter -> codificar -> parse -> mux -> rede. mp4mux não serve para streaming ao vivo porque escreve o índice no fim.`);

mc("gstcli", `No receptor MPEG-TS, o que faz <code>tsdemux latency=200</code>?`,
  ["Reduz a margem de espera do demux (padrão 700 ms); no exercício a latência do receptor caiu de ~755 ms para ~258 ms",
   "Aumenta o buffer para 200 s",
   "Define a porta 200",
   "Descarta 200 pacotes"],
  0, `O tsdemux segura dados para alinhar PCR/PTS. Diminuir a margem acelera a exibição, com risco de engasgos se a rede variar muito.`);

mc("gstcli", `Qual pipeline grava 5 s de tom senoidal em WAV PCM 16 bits?`,
  ["audiotestsrc num-buffers=250 freq=440 ! audioconvert ! audio/x-raw,format=S16LE,rate=44100,channels=1 ! wavenc ! filesink location=tom.wav",
   "audiotestsrc ! wavenc ! autoaudiosink",
   "audiotestsrc ! mulawenc ! filesink location=tom.wav",
   "filesrc location=tom.wav ! wavenc ! audiotestsrc"],
  0, `Com num-buffers a fonte envia EOS sozinha e o wavenc fecha o cabeçalho. O audioconvert garante que o formato pedido nas caps possa ser produzido.`);

mc("gstcli", `Para que serve <code>sync=false</code> no <code>udpsink</code> de um transmissor ao vivo?`,
  ["Envia cada buffer assim que chega, sem esperar o relógio da pipeline pelo timestamp; a fonte ao vivo já dita o ritmo",
   "Desliga o envio",
   "Sincroniza áudio e vídeo",
   "Liga a criptografia"],
  0, `Com sync=true o sink espera o horário do PTS, o que soma latência se o encoder atrasar.`);

/* ---------- GStreamer: API C ---------- */
mc("gstc", `Qual a ordem mínima de um programa GStreamer em C?`,
  ["gst_init, criar a pipeline (gst_parse_launch ou factory_make + bin_add + link), set_state PLAYING, esperar no bus, set_state NULL, unref",
   "set_state PLAYING, gst_init, unref, criar a pipeline",
   "gst_parse_launch, gst_init, esperar no bus, gst_deinit",
   "criar a pipeline, unref, set_state PLAYING"],
  0, `Os seis passos do 01_esqueleto.c. Sempre voltar para NULL antes do <code>gst_object_unref</code> da pipeline.`);

mc("gstc", `O que está errado em <code>g_object_set(rede, "port", 5004, "timeout", 3000000000);</code>?`,
  ["Falta o NULL final, e a propriedade timeout do udpsrc é guint64 em nanossegundos: o literal precisa ser passado como (guint64) ou com GST_SECOND",
   "port não é propriedade do udpsrc",
   "g_object_set só aceita uma propriedade por vez",
   "Nada, está correto"],
  0, `Forma certa: <code>g_object_set(rede, "port", 5004, "timeout", (guint64)(3 * GST_SECOND), NULL);</code>. Em varargs, o tipo do valor precisa bater com o da propriedade.`);

mc("gstc", `Como ligar o <code>decodebin</code> (ou <code>tsdemux</code>) ao próximo elemento em C?`,
  ["Conectar o sinal \"pad-added\" e, no callback, ligar o pad novo ao sink do próximo elemento com gst_pad_link",
   "gst_element_link(decodebin, proximo) antes do PLAYING sempre funciona",
   "gst_element_request_pad_simple no decodebin",
   "Não é possível em C, só no gst-launch"],
  0, `O pad de saída do decodebin é <b>sometimes</b>: só existe depois que ele descobre o formato. Os pads do tee (src_%u) e do qtmux (video_%u) são <b>request</b>.`);

mc("gstc", `Os três tipos de disponibilidade de pad são:`,
  ["Always (sempre existe), sometimes (aparece em tempo de execução) e request (criado quando pedido)",
   "Input, output e bidirecional",
   "Static, dynamic e ghost apenas",
   "Audio, video e data"],
  0, `Always: gst_element_get_static_pad. Sometimes: sinal pad-added. Request: gst_element_request_pad_simple (GStreamer >= 1.20; antes, gst_element_get_request_pad).`);

mc("gstc", `Como definir uma propriedade do tipo <b>enum ou flags</b> (como <code>tune</code> ou <code>speed-preset</code> do x264enc) pelo nome em texto?`,
  ["gst_util_set_object_arg(G_OBJECT(enc), \"tune\", \"zerolatency\");",
   "g_object_set(enc, \"tune\", \"zerolatency\", NULL);",
   "gst_element_set_state(enc, \"zerolatency\");",
   "gst_caps_from_string(\"tune=zerolatency\");"],
  0, `g_object_set com string numa propriedade enum/flags passa um ponteiro onde se espera um inteiro: comportamento errado. gst_util_set_object_arg converte o texto, como o gst-launch faz.`);

mc("gstc", `Qual o jeito certo de encerrar um transmissor que grava WAV (ou MP4/MOV) para o arquivo ficar <b>válido</b>?`,
  ["gst_element_send_event(pipeline, gst_event_new_eos()) e esperar a mensagem EOS no bus antes de ir para NULL",
   "Ir direto para GST_STATE_NULL",
   "Chamar exit(0)",
   "Fechar o arquivo com fclose"],
  0, `O EOS percorre a pipeline; wavenc e qtmux reescrevem cabeçalho/índice ao recebê-lo. Ir direto para NULL deixa o arquivo truncado ou sem cabeçalho final.`);

mc("gstc", `<code>gst_bus_timed_pop_filtered(bus, 5 * GST_SECOND, GST_MESSAGE_ERROR | GST_MESSAGE_EOS)</code> retornou. O que o código <b>precisa</b> verificar antes de usar <code>GST_MESSAGE_TYPE(msg)</code>?`,
  ["Se msg não é NULL: quando o tempo esgota sem mensagem, a função retorna NULL",
   "Se a pipeline está em NULL",
   "Se o bus tem mais de 5 mensagens",
   "Nada, ela nunca retorna NULL"],
  0, `Depois de usar, <code>gst_message_unref(msg)</code>. Em C++, o OR de flags precisa de cast <code>(GstMessageType)</code>.`);

mc("gstc", `Num programa com GTK, um pad probe (que roda na thread de streaming) quer atualizar um rótulo da janela. Como fazer?`,
  ["Agendar a atualização com g_idle_add, que roda a função na thread principal do GMainLoop",
   "Chamar gtk_label_set_text direto dentro da probe",
   "Criar uma nova janela dentro da probe",
   "Usar sleep até a interface atualizar"],
  0, `GTK não é thread-safe. Toda chamada de interface deve acontecer na thread principal.`);

mc("gstc", `Num pad probe de uma vez só (medir o primeiro buffer), a função de callback deve retornar:`,
  ["GST_PAD_PROBE_REMOVE",
   "GST_PAD_PROBE_DROP",
   "GST_PAD_PROBE_OK, sempre",
   "GST_FLOW_ERROR"],
  0, `OK deixa passar e mantém a probe. DROP descarta o buffer. REMOVE deixa passar e remove a probe. No udpsrc, use BUFFER | BUFFER_LIST no tipo da probe.`);

mc("gstc", `Como imprimir estatísticas a cada 1 s sem travar a pipeline?`,
  ["Usar um GMainLoop com gst_bus_add_watch e g_timeout_add_seconds(1, funcao, dados), que lê as propriedades do rtpjitterbuffer",
   "Um while(1) com sleep(1) dentro do callback do bus",
   "Uma probe que imprime a cada buffer",
   "Chamar gst_bus_timed_pop_filtered com tempo 0 num laço sem pausa"],
  0, `A função do timeout retorna G_SOURCE_CONTINUE (TRUE) para repetir. As estatísticas vêm de g_object_get(jitter, \"stats\", &estrutura, NULL) com campos num-pushed, num-lost, num-late, avg-jitter.`);

mc("gstc", `O receptor do exercício 4 detecta que o transmissor parou porque:`,
  ["O udpsrc com a propriedade timeout envia uma mensagem de elemento \"GstUDPSrcTimeout\" ao bus quando fica esse tempo sem pacotes",
   "O udpsrc recebe EOS pela rede",
   "O rtpjitterbuffer gera um erro fatal",
   "O UDP avisa o fim da conexão"],
  0, `UDP não tem conexão nem fim. O código trata GST_MESSAGE_ELEMENT e compara o nome da estrutura com "GstUDPSrcTimeout".`);

vf("gstc", `gst_bin_get_by_name devolve uma referência nova ao elemento, que deve ser liberada com gst_object_unref quando não for mais usada.`,
  true, `Funções "get" do GStreamer em geral devolvem referência (transfer full). O mesmo vale para gst_element_get_static_pad e gst_element_get_bus.`);

mc("gstc", `Como criar caps em C com o mesmo texto usado no gst-launch?`,
  ["gst_caps_from_string(\"video/x-raw,width=320,height=180\") e depois g_object_set(capsfilter, \"caps\", caps, NULL); gst_caps_unref(caps);",
   "gst_element_factory_make(\"video/x-raw\", NULL)",
   "g_object_set(fonte, \"width\", 320, NULL)",
   "gst_parse_launch(\"caps\", NULL)"],
  0, `Também existe gst_caps_new_simple(\"video/x-raw\", \"width\", G_TYPE_INT, 320, ..., NULL).`);

vf("gstc", `gst_element_link_many(a, b, c, NULL) precisa do NULL no final da lista.`,
  true, `Funções variádicas do GLib/GStreamer usam NULL como terminador: gst_bin_add_many, gst_element_link_many, g_object_set, g_object_get.`);

mc("gstc", `Qual linha valida corretamente um endereço IP passado por argumento?`,
  ["if (!g_hostname_is_ip_address(argv[2])) { g_printerr(\"IP invalido\\n\"); return 1; }",
   "if (argv[2] == \"127.0.0.1\") ...",
   "if (atoi(argv[2]) > 0) ...",
   "if (strlen(argv[2]) == 4) ..."],
  0, `Comparar strings com == compara ponteiros em C. Porta: converter com atoi/strtol e checar 1 a 65535.`);

/* ---------- Resultados dos exercicios ---------- */
mc("exercicios", `No exercício 4, com netsim atrasando 30% dos pacotes de 0 a 120 ms e descartando 1%: buffer de 50 ms deu 26,8% de perda (263 late) e 500 ms deu 1,4% (0 late). Por que a perda com 500 ms não foi zero?`,
  ["Porque o netsim descarta 1% dos pacotes de verdade; o buffer só resolve atraso, não perda real",
   "Porque 500 ms ainda era pouco para o atraso de 120 ms",
   "Porque o PCMU não suporta buffer grande",
   "Porque o loopback perde pacotes"],
  0, `Com 500 ms todo atraso de até 120 ms chega a tempo (num-late = 0). Sobra a perda real (1% configurado, ~1,4% medido).`);

mc("exercicios", `Ainda no exercício 4: para uma <b>ligação de voz</b> nessa rede, qual buffer é mais adequado?`,
  ["Algo próximo do atraso máximo da rede (~120 a 150 ms): cobre quase todo o jitter sem passar do limite de conversa",
   "500 ms, pois não perde nada",
   "50 ms, pois é o menor",
   "5 s, como no streaming armazenado"],
  0, `500 ms de latência atrapalha a conversa. Para uma transmissão ao vivo de um jogo, 500 ms (ou mais) é aceitável e elimina os descartes por atraso.`);

mc("exercicios", `No exercício 5, um receptor MPEG-TS aberto depois do transmissor ficava ~7 s "recebendo pacotes mas sem vídeo". A causa era:`,
  ["GOP longo do x264 (quadro-chave raro): o decodificador esperava o próximo IDR para começar",
   "Falta de caps no udpsrc",
   "Perda de pacotes na rede",
   "O FPS estava em 1 quadro/s"],
  0, `Os pacotes chegavam (a probe do udpsrc disparava logo), mas o primeiro quadro decodificado só saía no próximo IDR. Com key-int-max=25 e config-interval=-1 caiu de 7,03 s para 1,09 s.`);

mc("exercicios", `No exercício 2, por que <code>dec. ! queue ! ...</code> logo depois do decodebin numa string do gst_parse_launch é arriscado?`,
  ["O gst_parse_launch liga o próximo pad que aparecer: o vídeo pode cair no ramo de áudio. O primeiro elemento depois de dec. deve ser videoconvert ou audioconvert, que só aceitam o tipo certo",
   "O queue não aceita vídeo",
   "O decodebin não tem pads de saída",
   "O queue reduz a resolução"],
  0, `Os conversores filtram pelo tipo de caps, então cada pad dinâmico vai para o ramo compatível.`);

mc("exercicios", `No exercício 1, a probe que conta quadros calcula o FPS a partir de:`,
  ["Número de buffers e diferença entre PTS do primeiro e do último buffer (FPS nominal do fluxo)",
   "Tamanho do arquivo",
   "Taxa de bits do udpsink",
   "Número de pads do tee"],
  0, `FPS = (quadros - 1) / (PTS_último - PTS_primeiro). É o FPS dos timestamps, não necessariamente o que a tela mostrou.`);

vf("exercicios", `Usar audiotestsrc direto com caps format=U8 ou S24LE pode falhar a negociação; colocar audioconvert entre a fonte e as caps resolve.`,
  true, `O audiotestsrc só produz alguns formatos. O audioconvert converte para o formato pedido pelas caps.`);
