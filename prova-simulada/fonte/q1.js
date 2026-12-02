/* Bloco 1: conceitos de multimidia, imagem digital, compressao */

/* ---------- Conceitos de multimidia ---------- */
mc("multimidia", `Qual definição descreve melhor um <b>sistema multimídia</b>?`,
  ["Um sistema que integra, de forma controlada por computador, pelo menos uma mídia contínua (áudio, vídeo) e uma discreta (texto, imagem)",
   "Qualquer programa que exibe texto formatado na tela",
   "Um sistema que só reproduz vídeo armazenado em disco",
   "Uma rede de computadores com alta largura de banda"],
  0, `A ideia central é a <b>integração</b> de várias mídias, tipicamente combinando mídias discretas (independentes do tempo) e contínuas (dependentes do tempo), sob controle do computador.`);

mc("multimidia", `Quanto à <b>natureza espaço-temporal</b>, áudio e vídeo são classificados como mídias:`,
  ["Contínuas (dinâmicas), pois o significado depende do tempo de apresentação",
   "Discretas (estáticas), pois são formadas por amostras",
   "Sintetizadas, pois são geradas pelo computador",
   "Lineares, pois não permitem interação"],
  0, `Mídias <b>contínuas</b> (áudio, vídeo, animação) têm relação temporal: tocar fora do ritmo muda o conteúdo. Mídias <b>discretas</b> (texto, imagem estática, gráfico) não dependem do tempo.`);

mc("multimidia", `Quanto à <b>origem</b>, uma foto tirada com câmera e um gráfico desenhado por software são, respectivamente:`,
  ["Capturada e sintetizada",
   "Sintetizada e capturada",
   "Contínua e discreta",
   "Linear e não linear"],
  0, `Mídia <b>capturada</b> vem do mundo real por um dispositivo (câmera, microfone). Mídia <b>sintetizada</b> é gerada pelo computador (desenho vetorial, texto, áudio MIDI, animação).`);

vf("multimidia", `Um sistema multimídia <b>distribuído</b> depende de uma rede para entregar as mídias, enquanto um sistema <b>standalone</b> roda tudo localmente na própria máquina.`,
  true, `Essa é a divisão entre as classes de sistema vistas em aula: standalone (local, ex.: um jogo offline ou um CD interativo) e distribuído (servidor + rede + cliente, ex.: VOD, videoconferência).`);

mc("multimidia", `Videoconferência e telefonia IP são exemplos de serviços de:`,
  ["Conversação (interativos, tempo real, bidirecionais)",
   "Recuperação (o usuário busca conteúdo armazenado)",
   "Mensagem (troca assíncrona, sem tempo real)",
   "Difusão sem retorno"],
  0, `Serviços de <b>conversação</b> exigem baixíssima latência nos dois sentidos. Serviços de <b>mensagem</b> são assíncronos (e-mail multimídia). Serviços de <b>recuperação</b> são do tipo VOD/IOD, em que o usuário pede conteúdo pronto.`);

mc("multimidia", `VOD (Video on Demand) se caracteriza por:`,
  ["O usuário escolhe o conteúdo armazenado e o horário de assistir, podendo pausar e avançar",
   "Todos os usuários assistem ao mesmo conteúdo no mesmo instante",
   "Exigir latência abaixo de 150 ms nos dois sentidos",
   "Não usar compressão"],
  0, `VOD é um serviço de recuperação: conteúdo pré-gravado entregue sob pedido. Por isso tolera alguns segundos de buffer no início.`);

/* ---------- Imagem digital ---------- */
mc("imagem", `Numa imagem digital monocromática f(x, y), o valor de f num ponto representa:`,
  ["O nível de cinza (intensidade) do pixel na posição (x, y)",
   "A quantidade de pixels da imagem",
   "A frequência de amostragem da câmera",
   "O número de bits do arquivo"],
  0, `O ponto (x, y) é o <b>pixel</b> (picture element) e f(x, y) é o seu <b>nível de cinza</b>.`);

num("imagem", `Quantos níveis de cinza diferentes uma imagem com <b>8 bits por pixel</b> consegue representar?`,
  256, 0.001, "níveis", `Níveis = 2<sup>b</sup> = 2<sup>8</sup> = 256 (de 0 a 255). Com 1 bit seriam 2 (preto e branco); com 4 bits, 16.`);

mc("imagem", `O <b>filtro de Bayer</b> é usado em sensores de câmeras para:`,
  ["Capturar cor: cada fotossítio recebe só uma cor (R, G ou B) num padrão 2x2, e o demosaicing estima as cores que faltam",
   "Comprimir a imagem com perdas antes de gravar",
   "Remover o ruído de quantização",
   "Converter RGB para escala de cinza"],
  0, `O padrão 2x2 tem dois verdes, um vermelho e um azul (o olho é mais sensível ao verde). Cada pixel do sensor registra só uma cor; o <b>demosaicing</b> interpola as outras duas a partir dos vizinhos.`);

vf("imagem", `No padrão de Bayer, há mais filtros <b>verdes</b> do que vermelhos ou azuis.`,
  true, `São 2 verdes para 1 vermelho e 1 azul em cada bloco 2x2, porque a visão humana é mais sensível à luminância, que depende principalmente do verde.`);

num("imagem", `Uma cratera de 550 km de diâmetro ocupa <b>55 pixels</b> na imagem. Quantos km cada pixel representa?`,
  10, 0.01, "km/pixel", `550 / 55 = 10 km por pixel. Com 27 pixels seria cerca de 20 km por pixel: menos resolução, medidas menos precisas.`);

num("imagem", `Uma imagem RGB de 640 x 480 com 8 bits por canal (24 bits por pixel), sem compressão, ocupa quantos <b>bytes</b>?`,
  921600, 0.001, "bytes", `640 x 480 = 307.200 pixels. Cada pixel tem 3 bytes: 307.200 x 3 = 921.600 bytes (cerca de 0,92 MB).`);

mc("imagem", `A vizinhança <b>N4(p)</b> do pixel p = (x, y) é formada por:`,
  ["(x-1, y), (x+1, y), (x, y-1), (x, y+1): os vizinhos horizontais e verticais",
   "Os quatro vizinhos diagonais",
   "Os oito vizinhos em volta de p",
   "Os quatro pixels dos cantos da imagem"],
  0, `N4 = horizontais e verticais. ND = os 4 diagonais (compartilham só um vértice com p). N8 = N4 + ND.`);

mc("imagem", `A vizinhança <b>N8(p)</b> é igual a:`,
  ["N4(p) unida com ND(p)",
   "N4(p) sem ND(p)",
   "Só os vizinhos diagonais",
   "Dois anéis de N4 em volta de p"],
  0, `N8 = N4 (4 vizinhos de aresta) + ND (4 vizinhos de vértice) = 8 vizinhos.`);

mc("imagem", `Para que dois pixels estejam <b>conectados</b>, é preciso que:`,
  ["Sejam adjacentes (segundo N4, N8 ou m) e seus valores atendam a um critério de similaridade, por exemplo pertencer ao conjunto V",
   "Tenham exatamente a mesma coordenada x",
   "Estejam na mesma linha da imagem",
   "Tenham valores diferentes"],
  0, `Conectividade = adjacência + critério de similaridade. A conectividade <b>m</b> (mista) foi criada para eliminar caminhos duplicados que a conectividade-8 permite.`);

num("imagem", `Dados p = (2, 3) e q = (5, 7), qual a distância <b>Euclidiana</b> De(p, q)?`,
  5, 0.01, "", `De = sqrt((5-2)^2 + (7-3)^2) = sqrt(9 + 16) = sqrt(25) = 5.`);

num("imagem", `Dados p = (2, 3) e q = (5, 7), qual a distância <b>city-block</b> (D4) entre eles?`,
  7, 0.01, "", `Dcb = |x1 - x2| + |y1 - y2| = 3 + 4 = 7. É o caminho andando só na horizontal e na vertical.`);

num("imagem", `Dados p = (2, 3) e q = (5, 7), qual a distância <b>chessboard</b> (D8, tabuleiro de xadrez)?`,
  4, 0.01, "", `Dch = max(|x1 - x2|, |y1 - y2|) = max(3, 4) = 4. É o número de movimentos de um rei no xadrez.`);

vf("imagem", `Reduzir a resolução de uma imagem de 1280x720 para 320x240 e depois ampliá-la de volta recupera todos os detalhes originais.`,
  false, `A redução descarta informação (amostras). Ampliar depois só interpola os pixels existentes; os detalhes perdidos não voltam.`);

mc("imagem", `Sobre a história da imagem digital vista em aula, assinale a correta:`,
  ["A primeira imagem digital (a foto de um bebê, 5 x 5 cm) foi feita por Russell Kirsch no NBS, hoje NIST",
   "A imagem Lena foi criada por computador em 1990 para testar o JPEG 2000",
   "A primeira aplicação de processamento de imagens foi o reconhecimento facial",
   "Visão computacional é apenas o armazenamento de imagens em disco"],
  0, `Kirsch fez a primeira imagem digital no NBS. A Lena é uma foto de 1972 digitalizada em 1973 por pesquisadores da USC para testar compressão. Uma das primeiras aplicações foi melhorar imagens de jornal enviadas por cabo submarino entre Londres e Nova York.`);

/* ---------- Compressao ---------- */
mc("compressao", `A <b>taxa de compressão</b> C e a <b>redundância relativa</b> R são definidas como:`,
  ["C = n1 / n2 e R = 1 - 1/C, em que n1 e n2 são os bits antes e depois",
   "C = n2 / n1 e R = 1 + C",
   "C = n1 - n2 e R = C / n1",
   "C = log2(n1) e R = 1/C"],
  0, `Exemplo: 8 bits/pixel para 2,7 bits/pixel dá C = 2,96 e R = 1 - 1/2,96 = 0,663, ou seja, 66,3% dos dados eram redundantes.`);

num("compressao", `Uma imagem passa de 8 bits/pixel para 2,7 bits/pixel. Qual a <b>redundância relativa R</b>, em %?`,
  66.25, 0.012, "%", `C = 8 / 2,7 = 2,963. R = 1 - 1/C = 1 - 0,3375 = 0,6625, cerca de 66,3%.`);

mc("compressao", `Os três tipos de redundância explorados na compressão de imagens são:`,
  ["De codificação, interpixel (espacial/temporal) e psicovisual",
   "De rede, de transporte e de aplicação",
   "Sonora, visual e textual",
   "De cabeçalho, de payload e de checksum"],
  0, `<b>Codificação</b>: códigos maiores que o necessário (resolvida por Huffman). <b>Interpixel</b>: pixels vizinhos parecidos (RLE, LZW, predição, DCT). <b>Psicovisual</b>: informação que o olho não percebe (quantização, com perdas).`);

mc("compressao", `Qual etapa do modelo de compressão é a <b>única irreversível</b>, responsável pelas perdas?`,
  ["Quantizador",
   "Mapeador",
   "Codificador de símbolos",
   "Decodificador de símbolos"],
  0, `O codificador tem mapeador (reduz redundância interpixel, reversível), quantizador (reduz redundância psicovisual, <b>irreversível</b>) e codificador de símbolos (reduz redundância de codificação, reversível). Por isso o decodificador não tem "quantizador inverso".`);

num("compressao", `Uma fonte tem 4 símbolos com probabilidades 0,5 / 0,25 / 0,125 / 0,125. Qual a <b>entropia</b> H em bits/símbolo?`,
  1.75, 0.01, "bits/símbolo", `H = -soma(p log2 p) = 0,5x1 + 0,25x2 + 0,125x3 + 0,125x3 = 0,5 + 0,5 + 0,375 + 0,375 = 1,75.`);

mc("compressao", `A entropia de uma fonte indica:`,
  ["O número médio mínimo de bits por símbolo que um código sem perdas pode atingir",
   "O número máximo de símbolos da fonte",
   "A taxa de compressão de um codificador com perdas",
   "O tamanho do cabeçalho do arquivo"],
  0, `É o limite teórico de Shannon. Nenhum código sem perdas tem comprimento médio menor que H. O Huffman chega perto dele (e igual quando as probabilidades são potências de 1/2).`);

num("compressao", `No exemplo de Huffman da aula, os símbolos têm probabilidades 0,4 / 0,3 / 0,1 / 0,1 / 0,06 / 0,04 e recebem os códigos 1 / 00 / 011 / 0100 / 01010 / 01011. Qual o <b>comprimento médio</b> Lmed?`,
  2.2, 0.01, "bits/símbolo", `Lmed = soma(l x p) = 0,4x1 + 0,3x2 + 0,1x3 + 0,1x4 + 0,06x5 + 0,04x5 = 0,4 + 0,6 + 0,3 + 0,4 + 0,3 + 0,2 = 2,2 bits/símbolo, contra 3 bits de um código fixo para 6 símbolos.`);

mc("compressao", `No algoritmo de Huffman, a cada passo da etapa de redução de fontes:`,
  ["Somam-se as duas menores probabilidades, formando um novo símbolo, até restarem dois",
   "Somam-se as duas maiores probabilidades",
   "Divide-se o conjunto de símbolos ao meio",
   "Cada símbolo recebe um código de tamanho fixo"],
  0, `Ordena-se por probabilidade, junta-se as duas menores, reordena e repete. Depois se volta atribuindo 0 e 1 a cada ramo. Símbolos frequentes ficam com códigos curtos.`);

vf("compressao", `O código de Huffman é <b>prefixo</b>: nenhuma palavra-código é início de outra, por isso a decodificação é única e instantânea.`,
  true, `Exemplo: 1, 00, 011, 0100... Lendo bit a bit, assim que uma palavra completa aparece ela é decodificada sem ambiguidade.`);

mc("compressao", `Sobre o <b>LZW</b>, assinale a correta:`,
  ["Constrói um dicionário durante a codificação: sequências novas S+c ganham índices a partir de 256, e só os índices vão para a saída",
   "Precisa enviar a tabela de probabilidades junto com o arquivo",
   "É um método com perdas usado no JPEG",
   "Só funciona para texto, nunca para imagens"],
  0, `O dicionário começa com os 256 valores de 8 bits. Na aula, a sequência 39 39 126 126 gerou as entradas 256 (39-39), 257 (39-126), 258 (126-126), 259 (126-39) e assim por diante. É sem perdas e é usado em GIF, TIFF e PDF.`);

mc("compressao", `A <b>codificação por comprimento de corrida (RLE)</b> funciona bem em:`,
  ["Imagens com longas sequências de pixels iguais, como desenhos e imagens binárias",
   "Ruído aleatório, onde cada pixel é diferente do vizinho",
   "Áudio com muitos harmônicos",
   "Qualquer dado, sempre reduzindo o tamanho"],
  0, `RLE troca uma sequência repetida por (valor, quantidade). Em dados sem repetição ela pode até aumentar o tamanho.`);

mc("compressao", `Na ordem do <b>JPEG</b> (com perdas), as etapas são:`,
  ["Blocos 8x8, deslocamento de -128, DCT, quantização pela matriz de normalização, zigue-zague e codificação entrópica (RLE + Huffman)",
   "Huffman, depois DCT, depois blocos 8x8",
   "Quantização, depois DCT, depois deslocamento de +128",
   "LZW sobre a imagem inteira, sem dividir em blocos"],
  0, `A DCT concentra a energia nos coeficientes de baixa frequência (o DC fica no canto superior esquerdo, -415 no exemplo da aula). A quantização zera os de alta frequência e é onde ocorre a perda.`);

vf("compressao", `A DCT, sozinha, já comprime a imagem com perdas.`,
  false, `A DCT é uma transformada <b>reversível</b>: só muda a representação (do espaço para frequência). A perda vem da <b>quantização</b> dos coeficientes, que é feita depois.`);

mc("compressao", `Por que a quantização do JPEG usa passos maiores para coeficientes de alta frequência?`,
  ["Porque o olho humano é pouco sensível a detalhes finos (redundância psicovisual), então dá para descartá-los com pouca perda percebida",
   "Porque coeficientes de alta frequência são sempre negativos",
   "Para aumentar a resolução da imagem",
   "Porque o Huffman não consegue codificar números pequenos"],
  0, `A matriz de normalização tem valores pequenos no canto do DC (16, 11, 10...) e grandes nas altas frequências. Dividir e arredondar zera muitos coeficientes, que o zigue-zague + RLE comprimem muito bem.`);
