/* Bloco 2: MPEG-1/2, MPEG-4/H.264, som e acustica, audio digital */

/* ---------- MPEG-1/2 e TV digital ---------- */
num("mpeg2", `Um vídeo Full HD (1920 x 1080), RGB 24 bits, 30 quadros/s, sem compressão. Quantos <b>bytes por segundo</b> ele gera?`,
  186624000, 0.001, "bytes/s", `1920 x 1080 = 2.073.600 pixels x 3 bytes = 6.220.800 bytes por quadro. x 30 = 186.624.000 bytes/s (cerca de 186,6 MB/s). Um filme de 2 h daria 186.624.000 x 7200 = 1,34 x 10^12 bytes.`);

num("mpeg2", `Vídeo 1280 x 720, RGB 24 bits, 30 quadros/s. Qual a taxa bruta em <b>Mbit/s</b>?`,
  663.55, 0.01, "Mbit/s", `1280 x 720 x 3 = 2.764.800 bytes/quadro. x 30 = 82.944.000 bytes/s = 82,9 MB/s. x 8 = 663,6 Mbit/s.`);

num("mpeg2", `Esse mesmo vídeo 720p (663,6 Mbit/s brutos) é entregue pelo H.264 a <b>4 Mbit/s</b>. Qual a taxa de compressão C?`,
  165.9, 0.015, ":1", `C = 663,55 / 4 = 165,9. Redundância relativa R = 1 - 1/165,9 = 0,994: 99,4% dos bits brutos eram dispensáveis.`);

mc("mpeg2", `Sobre os quadros do MPEG, assinale a correta:`,
  ["I é codificado sozinho (intra); P é predito de um I ou P anterior; B usa referências anteriores e posteriores e tem a maior compressão",
   "I é o menor quadro, pois só guarda diferenças",
   "P depende de um quadro futuro",
   "B é obrigatório no início de cada GOP"],
  0, `Tamanho típico: I > P > B. O quadro I é o ponto de entrada do decodificador. No MPEG-2 o B não serve de referência para outros quadros.`);

mc("mpeg2", `Na sequência de exibição I B B P B B P, por que a <b>ordem de transmissão</b> é diferente (I P B B P B B)?`,
  ["Porque os quadros B precisam do quadro de referência posterior já decodificado antes deles",
   "Para embaralhar o conteúdo e dificultar pirataria",
   "Porque o quadro I é sempre enviado por último",
   "Porque o UDP reordena os pacotes"],
  0, `Daí vêm os dois carimbos de tempo do MPEG: <b>DTS</b> (quando decodificar) e <b>PTS</b> (quando exibir). Em quadros B eles são iguais; em I e P o DTS vem antes do PTS.`);

mc("mpeg2", `O <b>GOP</b> (Group of Pictures) é:`,
  ["O conjunto de quadros que começa num quadro I e vai até o próximo I",
   "Um pacote de 188 bytes do Transport Stream",
   "O cabeçalho de um arquivo WAV",
   "A tabela de quantização do MPEG"],
  0, `GOP longo comprime mais (menos quadros I) mas demora mais para o receptor começar a mostrar e se recuperar de erros. GOP curto faz o contrário.`);

mc("mpeg2", `Na <b>estimação de movimento</b>, o codificador:`,
  ["Procura, para cada macrobloco 16x16, o bloco mais parecido no quadro de referência e envia o vetor de movimento mais o resíduo",
   "Mede a velocidade da câmera com um sensor",
   "Envia todos os quadros como quadros I",
   "Reduz a resolução quando há muito movimento"],
  0, `A busca usa uma janela em volta da posição original e um critério como a soma das diferenças absolutas (SAD). É a redundância <b>temporal</b> entre quadros, a maior fonte de compressão do vídeo.`);

mc("mpeg2", `A subamostragem de crominância <b>4:2:0</b> significa:`,
  ["A luminância Y fica completa e cada componente de cor (Cb, Cr) tem metade da resolução na horizontal e na vertical",
   "Todas as componentes têm resolução completa",
   "A cor tem metade da resolução só na horizontal",
   "O vídeo não tem cor"],
  0, `4:4:4 = cor completa. 4:2:2 = cor pela metade na horizontal (perfil profissional de estúdio do MPEG-2). 4:2:0 = metade nas duas direções, um quarto das amostras de cor (DVD, TV digital, H.264 comum).`);

mc("mpeg2", `No MPEG-2, <b>perfil</b> e <b>nível</b> definem, respectivamente:`,
  ["O conjunto de ferramentas de codificação (croma, tipos de predição, escalabilidade) e os limites numéricos (resolução, taxa de bits, quadros/s)",
   "O tamanho do pacote TS e o número de canais de áudio",
   "A cor do vídeo e o volume do áudio",
   "O codec de áudio e o codec de vídeo"],
  0, `Exemplo clássico: <b>MP@ML</b> (Main Profile @ Main Level), usado em DVD e na difusão SD.`);

mc("mpeg2", `Comparando <b>Program Stream</b> e <b>Transport Stream</b> do MPEG-2 Systems:`,
  ["PS tem pacotes longos e variáveis para meios confiáveis (DVD); TS tem pacotes fixos de 188 bytes, identificados por PID, para meios com erro (TV digital, IPTV)",
   "PS é para TV digital e TS é para DVD",
   "Os dois usam pacotes de 1500 bytes",
   "TS não carrega informação de tempo"],
  0, `O TS carrega várias programações, tabelas PAT/PMT e o relógio PCR. Os pacotes pequenos e fixos limitam o estrago de um erro e facilitam a sincronização.`);

num("mpeg2", `Um pacote MPEG-TS tem 188 bytes. Com <code>mpegtsmux alignment=7</code>, quantos bytes de TS vão em cada datagrama UDP?`,
  1316, 0.001, "bytes", `7 x 188 = 1316 bytes. Mais 8 de UDP e 20 de IP dá 1344, abaixo do MTU de 1500 da Ethernet, então não há fragmentação IP.`);

mc("mpeg2", `Qual é o padrão de TV digital terrestre adotado no <b>Brasil</b>?`,
  ["ISDB-Tb (SBTVD)", "ATSC", "DVB-T", "NTSC"],
  0, `DVB-T é europeu, ATSC é norte-americano e o Brasil adotou o ISDB-Tb (SBTVD), derivado do japonês. NTSC é a TV analógica antiga dos EUA.`);

/* ---------- MPEG-4, H.264 e codecs ---------- */
mc("mpeg4", `A ideia central do <b>MPEG-4</b> (Parte 2 / BIFS) em relação ao MPEG-2 é:`,
  ["Tratar a cena como composição de objetos de mídia (fundo, pessoa, texto, sprites) que podem ser codificados e manipulados separadamente",
   "Usar apenas quadros I",
   "Abandonar a compensação de movimento",
   "Servir só para áudio"],
  0, `O MPEG-4 introduziu objetos audiovisuais, descrição de cena (BIFS, Parte 11) e interatividade. Um fundo estático, por exemplo, pode ser enviado uma vez como sprite.`);

mc("mpeg4", `Qual alternativa descreve corretamente a diferença entre <b>codec</b> e <b>contêiner</b>?`,
  ["Codec comprime e descomprime (H.264, AAC, MP3); contêiner organiza e sincroniza as faixas num arquivo ou fluxo (MP4, MKV, MPEG-TS, WAV)",
   "São a mesma coisa com nomes diferentes",
   "Contêiner é o algoritmo de compressão e codec é a extensão do arquivo",
   "MP4 é um codec de vídeo"],
  0, `Um arquivo .mp4 pode ter vídeo H.264 e áudio AAC. No GStreamer: x264enc/avenc_aac são codecs; mp4mux/qtmux/mpegtsmux/wavenc criam contêineres.`);

mc("mpeg4", `Em relação ao MPEG-2, o H.264/AVC ganhou eficiência principalmente por:`,
  ["Ferramentas mais finas: blocos de tamanho variável, várias referências, predição intra, filtro de desblocagem e codificação entrópica CABAC/CAVLC",
   "Usar resolução menor obrigatoriamente",
   "Eliminar os quadros P e B",
   "Comprimir com LZW"],
  0, `O H.264 entrega a mesma qualidade com cerca de metade da taxa do MPEG-2. Perfis comuns: Baseline (baixa latência, sem B), Main e High.`);

mc("mpeg4", `Ordene a evolução dos codecs de vídeo pela data de padronização:`,
  ["H.264/AVC (2003), HEVC/H.265 (2013), AV1 (2018), VVC/H.266 (2020)",
   "HEVC (2003), H.264 (2013), VVC (2018), AV1 (2020)",
   "AV1 (2003), H.264 (2013), HEVC (2018), VVC (2020)",
   "VVC (2003), AV1 (2013), HEVC (2018), H.264 (2020)"],
  0, `Cada geração reduz a taxa em cerca de 50% para a mesma qualidade, à custa de mais processamento. AV1 é aberto e livre de royalties.`);

vf("mpeg4", `O HEVC (H.265) usa blocos de codificação (CTU) de até 64x64, maiores que os macroblocos 16x16 do H.264, o que ajuda em resoluções altas como 4K.`,
  true, `Blocos maiores representam áreas homogêneas com menos bits. É uma das razões do ganho do HEVC em 4K.`);

/* ---------- Som e acustica ---------- */
mc("som", `O som é:`,
  ["Uma onda mecânica longitudinal: precisa de meio material e as moléculas vibram na direção de propagação",
   "Uma onda eletromagnética que se propaga no vácuo",
   "Uma onda transversal, como a luz",
   "Um fluxo de moléculas que viajam da fonte até o ouvido"],
  0, `Regiões de compressão e rarefação viajam pelo ar; as moléculas só oscilam em volta da posição. Numa campânula sem ar não se ouve a campainha.`);

mc("som", `Associe corretamente as qualidades do som às grandezas físicas:`,
  ["Altura (grave/agudo) = frequência; intensidade (forte/fraco) = amplitude; timbre = forma de onda (harmônicos)",
   "Altura = amplitude; intensidade = frequência; timbre = velocidade",
   "Altura = timbre; intensidade = fase; timbre = frequência",
   "Altura = comprimento do instrumento; intensidade = timbre"],
  0, `Duas notas de mesma frequência e intensidade em instrumentos diferentes soam diferentes por causa do timbre: o conjunto de harmônicos, que se vê no espectro (FFT).`);

num("som", `Um som de 1700 Hz se propaga no ar a 340 m/s. Qual o <b>comprimento de onda</b>, em metros?`,
  0.2, 0.01, "m", `v = lambda x f, então lambda = v / f = 340 / 1700 = 0,2 m.`);

num("som", `A intensidade de um som é <b>1000 vezes</b> a intensidade de referência I0. Qual o nível sonoro em dB?`,
  30, 0.01, "dB", `NIS = 10 log(I / I0) = 10 log(1000) = 10 x 3 = 30 dB.`);

num("som", `Dobrar a intensidade de um som aumenta o nível sonoro em aproximadamente quantos dB?`,
  3.01, 0.02, "dB", `10 log(2) = 3,01 dB. Para dobrar a <b>amplitude</b> (pressão) seriam 20 log(2) = 6,02 dB.`);

mc("som", `A faixa de frequências audíveis pelo ser humano é aproximadamente:`,
  ["20 Hz a 20 kHz", "2 Hz a 2 kHz", "200 Hz a 200 kHz", "20 kHz a 200 kHz"],
  0, `Abaixo de 20 Hz é infrassom; acima de 20 kHz, ultrassom. Por isso o CD usa 44,1 kHz: um pouco mais que o dobro de 20 kHz.`);

vf("som", `A escala em decibéis é logarítmica porque o ouvido percebe a intensidade de forma aproximadamente logarítmica, numa faixa enorme (de 10^-12 a cerca de 1 W/m^2).`,
  true, `0 dB é o limiar da audição (I0 = 10^-12 W/m^2) e por volta de 120 dB fica o limiar da dor.`);

/* ---------- Audio digital e PCM ---------- */
mc("audio", `As três etapas da digitalização PCM, na ordem, são:`,
  ["Amostragem (tempo), quantização (amplitude) e codificação (bits)",
   "Quantização, amostragem e compressão",
   "Codificação, amostragem e modulação",
   "Compressão, empacotamento e transmissão"],
  0, `Amostrar = medir fs vezes por segundo. Quantizar = arredondar cada medida para um entre 2^b níveis. Codificar = escrever cada nível com b bits.`);

mc("audio", `Pelo teorema de <b>Nyquist</b>, um sinal com componentes até fmax só é reconstruído sem aliasing se:`,
  ["fs > 2 x fmax", "fs = fmax", "fs > fmax / 2", "o número de bits for maior que 16"],
  0, `Para voz telefônica (até ~3,4 kHz) usa-se 8 kHz. Para música (até 20 kHz), 44,1 ou 48 kHz. Bits por amostra não têm relação com aliasing.`);

num("audio", `Um tom de <b>6 kHz</b> é amostrado a <b>8 kHz</b>. Em que frequência ele aparece após a amostragem (alias)?`,
  2, 0.01, "kHz", `f' = |f - k x fs| para o k que coloca o resultado entre 0 e fs/2: |6 - 8| = 2 kHz. O correto seria usar fs > 12 kHz.`);

num("audio", `Um tom puro de <b>7 kHz</b> é amostrado a <b>8 kHz</b>. Que frequência se ouve na reprodução?`,
  1, 0.01, "kHz", `|7 - 8| = 1 kHz. Esse foi o exemplo da atividade em Python: o tom agudo vira um tom grave.`);

mc("audio", `Como se evita o aliasing na prática?`,
  ["Com um filtro passa-baixa antialiasing antes do conversor, cortando acima de fs/2, e escolhendo fs adequada",
   "Aumentando o número de bits por amostra",
   "Comprimindo o áudio em MP3",
   "Reduzindo o volume do sinal"],
  0, `O filtro remove o que não pode ser representado antes da amostragem. Depois de amostrado, o alias é indistinguível de um tom real.`);

num("audio", `Qual a taxa de bits de um áudio PCM de qualidade de CD: <b>44,1 kHz, 16 bits, estéreo</b>? (em kbit/s)`,
  1411.2, 0.001, "kbit/s", `44.100 x 16 x 2 = 1.411.200 bit/s = 1411,2 kbit/s.`);

num("audio", `Quantos MB ocupa <b>1 minuto</b> de áudio de CD (44,1 kHz, 16 bits, estéreo), ignorando o cabeçalho?`,
  10.584, 0.01, "MB", `1.411.200 bit/s x 60 s / 8 = 10.584.000 bytes, cerca de 10,6 MB.`);

num("audio", `Um MP3 a 128 kbit/s substitui o áudio de CD (1411,2 kbit/s). Qual a taxa de compressão aproximada?`,
  11.025, 0.01, ":1", `1411,2 / 128 = 11,0, o famoso "11:1" do MP3 a 128 kbit/s.`);

num("audio", `Qual a taxa de bits do PCM telefônico (G.711): <b>8 kHz, 8 bits, mono</b>? (em kbit/s)`,
  64, 0.001, "kbit/s", `8000 x 8 x 1 = 64.000 bit/s = 64 kbit/s, a taxa de um canal de telefonia digital.`);

num("audio", `Um áudio PCM de <b>48 kHz, 16 bits, estéreo</b> dura <b>5 minutos</b>. Qual o tamanho em MB (ignore o cabeçalho)?`,
  57.6, 0.01, "MB", `48.000 x 16 x 2 = 1.536.000 bit/s. x 300 s = 460.800.000 bits / 8 = 57.600.000 bytes = 57,6 MB.`);

num("audio", `Pela fórmula SNR = 6,02 x b + 1,76 dB, qual a relação sinal-ruído de quantização teórica para <b>16 bits</b>?`,
  98.08, 0.005, "dB", `6,02 x 16 + 1,76 = 96,32 + 1,76 = 98,08 dB. Cada bit a mais acrescenta cerca de 6 dB.`);

num("audio", `Quantos níveis de quantização existem com <b>16 bits</b> por amostra?`,
  65536, 0.001, "níveis", `2^16 = 65.536. Com 3 bits seriam 8 níveis; com 8 bits, 256; com 24 bits, 16.777.216.`);

mc("audio", `O <b>erro de quantização</b> é:`,
  ["A diferença entre o valor real da amostra e o nível em que ela foi arredondada; diminui ao aumentar os bits",
   "O aliasing causado por fs baixa",
   "A perda de pacotes na rede",
   "O tempo que o conversor leva para medir o sinal"],
  0, `Ele aparece como ruído de fundo. É por isso que 8 bits soa "chiado" e 16 bits soa limpo.`);

mc("audio", `O cabeçalho padrão de um arquivo <b>WAV</b> PCM tem:`,
  ["44 bytes: bloco RIFF/WAVE, sub-bloco fmt (formato, canais, taxa, bits) e sub-bloco data com o tamanho dos dados",
   "188 bytes, como o MPEG-TS",
   "12 bytes, como o RTP",
   "Nenhum cabeçalho: WAV é só PCM cru"],
  0, `Os campos de tamanho do cabeçalho só são conhecidos no fim. Por isso o <code>wavenc</code> precisa receber <b>EOS</b> para reescrever o cabeçalho e o arquivo ficar válido.`);

vf("audio", `Aumentar os bits por amostra de 8 para 16 resolve o aliasing de um tom de 6 kHz amostrado a 8 kHz.`,
  false, `Bits mexem na amplitude (ruído de quantização). Aliasing é problema de frequência de amostragem: só aumentar fs (ou filtrar antes) resolve.`);
