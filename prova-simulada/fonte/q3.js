/* Bloco 3: aplicacoes de rede multimidia, UDP/RTP/RTCP, latencia/jitter/perda */

/* ---------- Aplicacoes de rede multimidia ---------- */
mc("redes", `As três grandes categorias de aplicações de rede multimídia vistas em aula são:`,
  ["Streaming armazenado, streaming ao vivo e tempo real interativo",
   "Texto, imagem e vídeo",
   "TCP, UDP e IP",
   "Standalone, distribuída e híbrida"],
  0, `Armazenado: conteúdo pré-gravado sob demanda (Netflix, YouTube). Ao vivo: gerado agora, um emissor para muitos (lives, IPTV, jogos de futebol). Interativo: duas ou mais partes conversando (VoIP, Meet, jogos online).`);

mc("redes", `Qual categoria tem o requisito de latência <b>mais rígido</b>?`,
  ["Tempo real interativo (idealmente abaixo de ~150 ms boca-ouvido; acima de ~400 ms a conversa fica difícil)",
   "Streaming armazenado",
   "Streaming ao vivo",
   "Todas têm o mesmo requisito"],
  0, `No armazenado, alguns segundos de buffer inicial são aceitáveis. No ao vivo, alguns segundos de atraso em relação ao evento são tolerados. Na conversa, atraso grande faz as pessoas falarem uma por cima da outra.`);

mc("redes", `Na arquitetura típica de streaming armazenado, qual o papel da <b>CDN</b>?`,
  ["Manter réplicas do conteúdo em servidores distribuídos perto dos usuários, reduzindo atraso e carga na origem",
   "Codificar o vídeo em H.264",
   "Garantir entrega sem perdas usando UDP",
   "Substituir o buffer do player"],
  0, `Cadeia: servidor de origem (vídeo original) -> CDN (réplicas perto) -> rede do usuário (última milha, Wi-Fi, 4G/5G) -> player (monta o buffer e reproduz).`);

mc("redes", `O <b>streaming adaptativo</b> (DASH / HLS) funciona assim:`,
  ["O vídeo é codificado em várias qualidades e cortado em segmentos de poucos segundos; o player escolhe a qualidade do próximo segmento conforme a banda medida",
   "O servidor envia sempre a maior qualidade e o player descarta quadros",
   "Usa RTP sobre UDP com retransmissão",
   "O usuário escolhe manualmente uma única qualidade para o filme todo"],
  0, `Roda sobre HTTP (TCP), atravessa firewalls e aproveita caches e CDNs. Um manifesto (MPD no DASH, m3u8 no HLS) lista as versões e os segmentos.`);

mc("redes", `Associe o protocolo à sua função:`,
  ["SIP: sinalização (iniciar, modificar, encerrar sessões); RTSP: controle remoto do fluxo (PLAY, PAUSE); RTP: transporte da mídia; RTCP: relatórios de qualidade",
   "SIP: transporte da mídia; RTP: sinalização; RTSP: compressão",
   "RTCP: transporte do vídeo; RTP: controle de PLAY e PAUSE",
   "RTSP: criptografia; SIP: correção de erros"],
  0, `Nenhum desses protocolos garante qualidade de serviço por si só. WebRTC junta RTP/RTCP (SRTP), ICE/STUN/TURN e codecs no navegador para o tempo real interativo.`);

vf("redes", `O streaming armazenado normalmente usa HTTP sobre TCP, enquanto o tempo real interativo prefere RTP sobre UDP.`,
  true, `No armazenado, o buffer de vários segundos absorve as retransmissões do TCP. Na conversa não dá tempo de retransmitir: um pacote atrasado já é inútil.`);

mc("redes", `O <b>buffer de reprodução</b> (playout buffer) no cliente serve para:`,
  ["Absorver a variação de atraso (jitter) da rede, guardando um pouco de mídia antes de tocar, ao custo de atraso inicial",
   "Comprimir o vídeo antes de exibir",
   "Aumentar a resolução da imagem",
   "Eliminar a necessidade de codec"],
  0, `Se a rede atrasa um pouco, o player consome o que já tem guardado. Se o buffer esvazia, o vídeo trava (rebuffering).`);

mc("redes", `<b>FEC</b> (Forward Error Correction) é uma técnica que:`,
  ["Envia redundância junto com os dados para o receptor reconstruir pacotes perdidos sem pedir retransmissão",
   "Pede ao emissor que reenvie o pacote perdido",
   "Aumenta o tamanho do jitter buffer",
   "Criptografa o fluxo RTP"],
  0, `Útil no tempo real, onde retransmitir chega tarde. Custa banda extra. Outras técnicas: codecs resilientes, intercalação, ocultação de perda (PLC) e NACK quando há tempo.`);

/* ---------- UDP, RTP e RTCP ---------- */
mc("udprtp", `Qual alternativa <b>NÃO</b> é característica do UDP?`,
  ["Retransmite automaticamente os datagramas perdidos",
   "Não estabelece conexão antes de enviar",
   "Tem cabeçalho de 8 bytes",
   "Permite multicast"],
  0, `O UDP não tem confirmação, retransmissão, controle de congestionamento nem ordenação. Só portas, tamanho e checksum. Por isso é leve e de baixa latência.`);

mc("udprtp", `Por que o TCP é ruim para voz interativa?`,
  ["Porque retransmite pacotes perdidos e entrega tudo em ordem: um pacote perdido segura os seguintes (head-of-line blocking) e o atraso cresce",
   "Porque o TCP não funciona na Internet",
   "Porque o TCP não tem portas",
   "Porque o TCP comprime o áudio com perdas"],
  0, `Na voz é melhor perder 20 ms de áudio (e disfarçar com PLC) do que travar a conversa esperando a retransmissão.`);

mc("udprtp", `No cabeçalho RTP, o campo que permite ao receptor <b>detectar perdas e reordenar</b> pacotes é:`,
  ["Número de sequência", "SSRC", "Payload type", "Marker"],
  0, `O sequence number (16 bits) aumenta 1 a cada pacote. Um salto indica perda; um número menor que o anterior indica pacote fora de ordem.`);

mc("udprtp", `Para que serve o <b>timestamp</b> do RTP?`,
  ["Indicar o instante de amostragem do primeiro byte do payload, em unidades do relógio da mídia, para tocar no ritmo certo e medir jitter",
   "Contar quantos pacotes foram enviados",
   "Identificar a fonte do fluxo",
   "Informar a hora do relógio de parede do emissor"],
  0, `Ele avança pela quantidade de amostras: no PCMU de 8 kHz com 20 ms por pacote, avança 160 a cada pacote. O horário de parede vem do RTCP SR.`);

mc("udprtp", `O campo <b>SSRC</b> do RTP identifica:`,
  ["A fonte de sincronização: um número aleatório que distingue cada fluxo (câmera, microfone) numa sessão",
   "O tipo de codec usado",
   "O tamanho do payload",
   "A porta UDP de destino"],
  0, `Cada fonte escolhe seu SSRC. O <b>payload type</b> (7 bits) é que diz o codec: 0 = PCMU, 8 = PCMA, 96-127 dinâmicos.`);

mc("udprtp", `Qual o <b>payload type</b> estático do G.711 A-law (PCMA)?`,
  ["8", "0", "96", "33"],
  0, `PCMU (mu-law) = 0, PCMA (A-law) = 8, MPEG-TS = 33. Tipos de 96 a 127 são dinâmicos, combinados por SDP.`);

mc("udprtp", `O cabeçalho fixo do RTP tem quantos bytes?`,
  ["12 bytes", "8 bytes", "20 bytes", "188 bytes"],
  0, `RTP 12 + UDP 8 + IP 20 = 40 bytes de cabeçalho por pacote de voz.`);

mc("udprtp", `O <b>RTCP</b> serve para:`,
  ["Enviar relatórios periódicos (SR e RR) com perda, jitter e tempo, e sincronizar fluxos (como áudio e vídeo), usando no máximo ~5% da banda",
   "Transportar o áudio codificado",
   "Retransmitir pacotes perdidos sempre",
   "Estabelecer a chamada telefônica"],
  0, `Por convenção usa a porta RTP + 1. Os relatórios permitem que o emissor se adapte (baixar a taxa, por exemplo).`);

num("udprtp", `G.711 PCMU (8 kHz, 8 bits, mono) com <b>20 ms</b> por pacote. Quantos bytes de <b>payload</b> tem cada pacote?`,
  160, 0.001, "bytes", `8000 amostras/s x 0,020 s = 160 amostras x 1 byte = 160 bytes.`);

num("udprtp", `No mesmo fluxo PCMU de 20 ms, quantos pacotes são enviados por segundo?`,
  50, 0.001, "pacotes/s", `1 s / 20 ms = 50 pacotes por segundo.`);

num("udprtp", `PCMU com 20 ms por pacote: considerando RTP 12 + UDP 8 + IP 20 bytes, qual a taxa na rede em <b>kbit/s</b>?`,
  80, 0.005, "kbit/s", `(160 + 40) bytes x 8 x 50 pacotes/s = 80.000 bit/s = 80 kbit/s. O codec gera 64 kbit/s; os cabeçalhos somam 16 kbit/s (20% do pacote).`);

num("udprtp", `PCMA com <b>30 ms</b> por pacote. Quanto o <b>timestamp RTP</b> avança de um pacote para o seguinte?`,
  240, 0.001, "", `Relógio de 8000 Hz x 0,030 s = 240 unidades. O payload também tem 240 bytes.`);

num("udprtp", `PCMA com 30 ms por pacote (payload 240 B) + 40 B de cabeçalhos. Qual a taxa na rede em <b>kbit/s</b>?`,
  74.67, 0.01, "kbit/s", `280 bytes x 8 = 2240 bits a cada 30 ms. 2240 / 0,030 = 74.667 bit/s, cerca de 74,7 kbit/s. Pacotes maiores reduzem o overhead, mas aumentam a latência.`);

num("udprtp", `Vídeo em RTP usa relógio de <b>90 kHz</b>. A 25 quadros/s, quanto o timestamp avança de um quadro para o seguinte?`,
  3600, 0.001, "", `90.000 / 25 = 3600. Todos os pacotes de um mesmo quadro têm o mesmo timestamp; o bit <b>marker</b> marca o último pacote do quadro.`);

/* ---------- Latencia, jitter, buffer e perda ---------- */
mc("qos", `<b>Jitter</b> é:`,
  ["A variação do atraso entre pacotes consecutivos",
   "O atraso médio fim a fim",
   "A fração de pacotes perdidos",
   "A largura de banda do enlace"],
  0, `Se os pacotes saem a cada 20 ms e chegam com intervalos de 5, 40, 15, 30 ms, há jitter. O RFC 3550 define uma estimativa suavizada: J = J + (|D| - J) / 16.`);

mc("qos", `Quais componentes somam a <b>latência fim a fim</b> numa chamada de voz?`,
  ["Captura e empacotamento, codificação, propagação e filas na rede, jitter buffer, decodificação e reprodução",
   "Apenas a distância física entre os computadores",
   "Apenas o tamanho do jitter buffer",
   "Apenas o tempo de compressão"],
  0, `Exemplo: 20 ms de empacotamento + alguns ms de codec + 30 a 100 ms de rede + 50 a 200 ms de jitter buffer. Cada componente conta.`);

mc("qos", `Aumentar a <code>latency</code> do <code>rtpjitterbuffer</code> numa rede com muito jitter tende a:`,
  ["Diminuir os pacotes que chegam tarde demais (num-late) e aumentar o atraso fim a fim",
   "Aumentar os pacotes atrasados e diminuir o atraso",
   "Recuperar pacotes realmente perdidos na rede",
   "Não mudar nada, pois o buffer só reordena"],
  0, `É o compromisso central: buffer maior = mais tolerância à variação, porém mais atraso. Pacotes descartados pela rede não voltam com buffer nenhum.`);

num("qos", `Um <code>rtpjitterbuffer</code> com latency de <b>200 ms</b> recebe pacotes de 20 ms de áudio. Quantos pacotes ele consegue segurar?`,
  10, 0.001, "pacotes", `200 / 20 = 10 pacotes.`);

num("qos", `Ao final de um teste, o jitter buffer reportou num-pushed = 970 e num-lost = 30. Qual a perda em %?`,
  3, 0.01, "%", `perda = lost / (pushed + lost) = 30 / 1000 = 3%.`);

mc("qos", `Qual a diferença entre um pacote <b>perdido</b> e um pacote <b>atrasado</b> (late) para o jitter buffer?`,
  ["Perdido nunca chega; atrasado chega depois do instante em que deveria tocar e é descartado. Para o áudio, os dois viram silêncio ou PLC",
   "Não há diferença: os dois são retransmitidos",
   "Pacote atrasado é tocado mais rápido para compensar",
   "Pacote perdido é recuperado pelo UDP"],
  0, `Com <code>do-lost=true</code> o rtpjitterbuffer avisa o depayloader sobre a lacuna. O <code>num-late</code> cai ao aumentar o buffer; a perda real da rede não.`);

mc("qos", `Para ocultar a perda de um pacote de voz sem pedir retransmissão, o receptor pode usar:`,
  ["PLC (packet loss concealment): repetir ou interpolar o áudio anterior",
   "TCP",
   "Aumentar a taxa de amostragem",
   "Trocar o payload type"],
  0, `PLC trabalha no receptor. FEC trabalha no emissor (redundância). NACK pede retransmissão, só útil quando o atraso permite.`);

vf("qos", `Numa rede local sem congestionamento (loopback), o jitter buffer de 50 ms e o de 500 ms deram 0% de perda; a diferença entre eles ficou só na latência.`,
  true, `No exercício 4, sem netsim: 50 ms deu ~70 ms de latência e 500 ms deu ~520 ms, ambos sem perda. Sem jitter, buffer grande só acrescenta atraso.`);
