# Parte 1 - investigacao de desempenho

Todos os numeros abaixo foram medidos com [`scripts/parte1_medir.py`](../scripts/parte1_medir.py) em 25/11/2026: AMD Ryzen 7 7735HS (16 nucleos logicos), Windows 11, GStreamer 1.28.6. A tabela completa esta em [evidencias/parte1/resultados.md](../evidencias/parte1/resultados.md) (CSV ao lado) e os logs de cada execucao em [evidencias/parte1/logs/](../evidencias/parte1/logs/).

## Como foi medido

| Medida | Como | Observacao |
|---|---|---|
| FPS efetivo | Variacao do contador `rendered` do `fpsdisplaysink` (saida `-v` do `gst-launch`, a cada 250 ms) dividida pelo tempo | Medido depois de 2 s de aquecimento, por 6 s. Nos testes UDP, comeca 1 s apos o 1o quadro |
| Quadros descartados | Contador `dropped` do `fpsdisplaysink` | Sao quadros que chegaram **atrasados ao sink**, nao pacotes perdidos na rede |
| CPU | Tempo de CPU do processo `gst-launch` / tempo real / 16 nucleos | Mesma escala do Gerenciador de Tarefas (100% = maquina inteira) |
| Latencia | Tracer `latency` do GStreamer (`GST_TRACERS=latency`): tempo da fonte ate o sink dentro do mesmo processo | No UDP: transmissor = captura ate o `udpsink`; receptor = `udpsrc` ate a tela. O tempo de rede (localhost) fica de fora |
| 1o quadro | Receptor aberto **3 s depois** do transmissor; tempo entre o receptor entrar em PLAYING e exibir o 1o quadro | Simula abrir o VLC ou o cliente com a transmissao ja em andamento. Resolucao de 250 ms |

## 1.1 Reproducao local sem compressao

| Variavel | FPS efetivo | Descartes | CPU % |
|---|---|---|---|
| 640x360 @ 25 (base) | 24,8 | 1 | 2,2 |
| 320x240 | 25,0 | 0 | 1,8 |
| 1280x720 | 25,0 | 0 | 3,8 |
| 15 fps | 15,0 | 0 | 2,1 |
| 30 fps | 30,0 | 0 | 2,4 |

O FPS renderizado acompanha o configurado em todos os casos. Aumentar a resolucao de 640x360 para 1280x720 (4x mais pixels) eleva a CPU de cerca de 2% para 4%, sem perda de fluidez nesta maquina. O descarte isolado no teste base acontece no inicio, enquanto a janela abre.

## 1.2 Codificacao e decodificacao H.264 (mesmo processo)

Base: 640x360 @ 25, `bitrate=500`, `speed-preset=ultrafast`, `tune=zerolatency`. Uma variavel por vez.

| Variavel | FPS efetivo | Descartes | CPU % | Latencia (ms) |
|---|---|---|---|---|
| base | 25,0 | 0 | 2,3 | 1,7 |
| bitrate 200 | 25,0 | 0 | 2,7 | 1,8 |
| bitrate 1500 | 25,0 | 0 | 2,4 | 1,9 |
| preset fast | 25,0 | 0 | 2,9 | 2,9 |
| preset medium | 25,0 | 0 | 2,8 | 2,9 |
| 15 fps | 15,0 | 0 | 2,0 | 1,9 |
| 30 fps | 30,1 | 0 | 2,4 | 1,9 |
| 320x240 | 25,1 | 0 | 2,1 | 1,3 |
| 1280x720 | 25,1 | 0 | 4,4 | 4,0 |
| **sem `tune=zerolatency`** | 24,2 | 1 | 2,4 | **438,6** |

- O bitrate quase nao muda a CPU: o custo do x264 depende mais da resolucao e do preset do que da taxa de saida. Com `pattern=ball` (fundo preto e uma bola), a imagem e simples: o servidor da Parte 2 mede cerca de 210 kbps reais mesmo com alvo de 500. A qualidade visual em cada bitrate nao foi avaliada. O padrao `snow` (ruido), disponivel no servidor, e o pior caso para comparar.
- `fast` e `medium` usam mais CPU e dobram a latencia de codificacao (cerca de 3 ms), mas continuam folgados neste processador.
- 1280x720 e o caso mais pesado: dobra a CPU e a latencia em relacao ao base.
- **Sem `tune=zerolatency`**, o x264 segura cerca de 11 quadros (threads por quadro e lookahead) antes de entregar o primeiro. A latencia passa de 2 ms para **439 ms**, com o mesmo FPS. Isso e **atraso**, nao baixa fluidez.

## 1.3 MPEG-TS/UDP via localhost

O transmissor original e o do exercicio 4 ([`parte1-tutorial.ps1`](../../exercicio-4/scripts/parte1-tutorial.ps1)), com 25 fps para combinar com `key-int-max=25`. O receptor e uma pipeline GStreamer equivalente ao VLC: `udpsrc caps=video/mpegts ! tsdemux ! queue ! h264parse ! avdec_h264 ! videoconvert ! fpsdisplaysink`. Os ajustes foram aplicados um de cada vez sobre o original e depois todos juntos.

| Variante | FPS | CPU TX % | CPU RX % | Latencia TX (ms) | Latencia RX (ms) | **1o quadro (s)** |
|---|---|---|---|---|---|---|
| Original (atividade anterior) | 25,0 | 1,0 | 2,0 | 10,5 | 796 | **7,03** |
| original sem `tune=zerolatency` | 25,0 | 0,8 | 1,9 | 449,1 | 796 | 7,53 |
| + `key-int-max=25` | 25,0 | 0,8 | 2,1 | 10,0 | 799 | **1,09** |
| + `config-interval=-1` | 25,0 | 0,9 | 1,9 | 9,7 | 796 | 7,09 |
| + `alignment=7` | 25,0 | 0,8 | 1,9 | 1,4 | 746 | 7,07 |
| + `sync=false` | 25,0 | 1,0 | 1,9 | 1,4 | 796 | 7,06 |
| **Modificada (todos)** | 25,0 | 1,0 | 2,1 | 1,4 | 755 | **1,07** |
| Modificada + receptor `tsdemux latency=200` | 25,0 | 1,0 | 2,0 | 1,5 | **258** | **0,57** |

O teste em C [`teste_pipeline`](../src/teste_pipeline.c), que monta as mesmas pipelines pelas funcoes da Parte 2, confirma: com o receptor entrando 2 s depois, o 1o quadro aparece apos **7,8 s** na original e **1,1 s** na modificada ([evidencias/teste_pipeline.txt](../evidencias/teste_pipeline.txt)).

### Para que serve cada propriedade

| Elemento / propriedade | Finalidade | Efeito medido |
|---|---|---|
| `x264enc key-int-max=25` | Intervalo maximo entre quadros-chave (IDR). O padrao (0 = automatico) vira **250 quadros** no x264, ou seja, 10 s a 25 fps. O log do x264 mostra `keyint=250` no original e `keyint=25` no modificado | **Decisivo**: o receptor que entra no meio do fluxo so decodifica a partir de um IDR. A espera caiu de 7 s para 1 s |
| `x264enc tune=zerolatency` | Desliga B-frames, lookahead e threads por quadro, para que cada quadro saia assim que e codificado | Ja estava no original. Remove-lo leva a latencia do codificador de 10 para 449 ms |
| `h264parse config-interval=-1` | Reenvia SPS/PPS (parametros do decodificador) junto de **todo** IDR | Sem efeito isolado aqui: o x264 ja repete SPS/PPS antes de cada IDR no fluxo byte-stream. E uma garantia para fontes que nao fazem isso (ex.: cameras, ou um parser que remove os cabecalhos) |
| `mpegtsmux alignment=7` | Agrupa 7 pacotes TS de 188 bytes por buffer = 1316 bytes por datagrama, abaixo do MTU de 1500. E o formato que o VLC e outros receptores esperam | Datagramas de tamanho fixo. Reduziu a latencia ate o udpsink (10 para 1,4 ms). Sem efeito na fluidez via localhost |
| `udpsink sync=false` | Envia cada buffer assim que chega, sem esperar o relogio da pipeline | Latencia TX de 10 para 1,4 ms. Com fonte ao vivo, o tempo ja e ditado pela captura |
| `tsdemux latency` (receptor, extra) | Margem que o demuxer reserva para suavizar o fluxo. Padrao **700 ms** | Responsavel pela maior parte do atraso no receptor. Com 200 ms, a latencia RX caiu de 755 para 258 ms |

## 1.4 Registro e analise dos resultados

| Experimento | FPS | CPU | Fluidez / observacoes |
|---|---|---|---|
| Local sem compressao | 24,8-30,0 (igual ao configurado) | 1,8-3,8% | Fluido em todas as resolucoes e taxas. Latencia < 1 ms |
| Local com H.264 | 25,0 (24,2 sem zerolatency) | 2,0-4,4% | Fluido. Sem `tune=zerolatency`, atraso de 439 ms com o mesmo FPS |
| UDP via localhost | 25,0 depois que o video aparece | TX 1,0% + RX 2,0% | Fluido quando aparece, mas o receptor que entra depois fica **7 s sem video**. Atraso de cerca de 0,8 s no receptor |
| UDP entre dispositivos* | **nao medido nesta rodada** | **nao medido** | Nao havia segundo computador ou celular disponivel durante a medicao. Para medir: `python scripts/parte1_medir.py --receptor 5000` no receptor, com o servidor no outro computador |
| Pipeline modificada | 25,0 | TX 1,0% + RX 2,1% | Video em **1,1 s** ao entrar no meio do fluxo (0,6 s com `tsdemux latency=200`). Latencia do receptor de 0,26 s com o ajuste |

\* O exercicio 4 ja registrou um teste real PC -> celular via hotspot com RTP/UDP (audio), que e outro formato.

### Em qual etapa ocorreu a degradacao

- **Captura, conversao e exibicao local (1.1):** nenhuma degradacao. O FPS medido e igual ao configurado, com CPU abaixo de 4%.
- **Codificacao e decodificacao (1.2):** nenhuma perda de fluidez nesta maquina. O unico problema e o **atraso** sem `tune=zerolatency`, que ja estava na pipeline da atividade anterior.
- **Transporte MPEG-TS/UDP (1.3):** e aqui que aparece o problema da atividade anterior. Nao e perda de pacotes, ja que o FPS em regime e 25 e nao ha descartes. A causa e o **ponto de entrada no fluxo**: com GOP de 250 quadros, quem comeca a receber no meio da transmissao fica sem video ate o proximo IDR, por ate 10 s. Se o transmissor for interrompido antes disso, o receptor nunca exibe nada.

### Baixa fluidez, atraso e ausencia de video

| Sintoma | O que e | Como apareceu nas medicoes |
|---|---|---|
| **Baixa fluidez** | Menos quadros por segundo que o configurado, ou quadros descartados: movimento travado | Nao reproduzida nesta maquina: FPS sempre igual ao configurado, no maximo 1 descarte. A CPU nunca passou de 5% |
| **Atraso** | O video e fluido, mas mostra o que aconteceu ha algum tempo | Codificador sem `zerolatency` (+439 ms) e `tsdemux` com 700 ms de margem no receptor (cerca de 0,8 s no total) |
| **Ausencia de video** | Pacotes chegam, mas nada e exibido | Receptor que entra no meio do fluxo com GOP de 10 s: 7 s com pacotes chegando e zero quadros. No cliente da Parte 2, esse caso aparece como "Recebendo pacotes, mas sem video: aguardando quadro-chave com SPS/PPS" |

Uma armadilha: o campo `average` do `fpsdisplaysink` conta desde o inicio. No caso original, ele mostra cerca de 21 fps mesmo com o video rodando a 25, porque inclui os 7 s sem quadros. Isso pode parecer baixa fluidez quando o problema real foi a ausencia inicial de video. O campo `current` e o FPS efetivo desta tabela nao tem esse vies.

### O que melhorou o desempenho

1. **`key-int-max` = FPS:** eliminou a ausencia de video ao entrar no meio do fluxo (7 s para 1 s). E o ajuste principal.
2. **`tsdemux latency` menor no receptor:** reduziu o atraso do receptor de 0,76 s para 0,26 s. O cliente da Parte 2 usa 200 ms por padrao, ajustavel na interface.
3. **`tune=zerolatency`:** evita cerca de 0,44 s de atraso no codificador. Ja estava no original e foi mantido.
4. **`alignment=7` e `sync=false`:** reduziram a latencia ate o envio de 10 ms para 1,4 ms, um ganho pequeno.

### Hipoteses que continuam sem confirmacao

- **Baixa fluidez por falta de CPU:** nao foi reproduzida. Em um computador mais fraco, `preset medium` a 1280x720 poderia passar do tempo de quadro (40 ms a 25 fps). Aqui, o pior caso usou 4,4% da CPU.
- **Perda de pacotes em Wi-Fi:** via localhost nao ha perda. Entre dispositivos, a perda corromperia quadros ate o proximo IDR. GOP curto ajuda, mas nao foi medido.
- **`alignment=7` e o VLC:** a literatura indica que datagramas de 1316 bytes evitam fragmentacao IP e problemas de leitura no VLC. O VLC nao esta instalado nesta maquina, e via localhost (MTU de 64 KB) nao ha fragmentacao. Por isso o beneficio nao foi demonstrado.
- **`config-interval=-1` isolado:** nao teve efeito porque o x264 ja repete SPS/PPS. Pode ser necessario com outros codificadores.
- **`tsdemux latency` baixa em rede real:** 200 ms pode ser pouco para uma rede com jitter alto, a mesma troca vista no `rtpjitterbuffer` do exercicio 4. Nao foi testado entre dispositivos.
