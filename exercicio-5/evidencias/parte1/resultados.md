Medido em 2026-11-25 19:54 | AMD Ryzen 7 7735HS with Radeon Graphics | 16 nucleos logicos | Windows 11 | GStreamer 1.28.6

CPU = tempo de CPU do processo / tempo real / nucleos (escala do Gerenciador de Tarefas). FPS efetivo = variacao de quadros exibidos pelo fpsdisplaysink / tempo. Descartes = quadros descartados pelo sink (nao sao perdas de pacote). Latencia = tracer latency do GStreamer, da fonte ate o sink dentro do mesmo processo (nos testes UDP: transmissor = captura ate o udpsink; receptor = udpsrc ate a tela). 1o quadro = tempo entre o receptor (aberto depois do transmissor) entrar em PLAYING e exibir o 1o quadro, com resolucao de 250 ms.

| Grupo | Experimento | Variavel | FPS efetivo | Descartes | CPU total % | CPU TX % | CPU RX % | Latencia pipeline (ms) | Latencia receptor (ms) | 1o quadro (s) |
|---|---|---|---|---|---|---|---|---|---|---|
| 1.1 | Local sem compressao (base) | 640x360 @ 25 | 24.8 | 1 | 2.2 |  |  | 0.8 |  |  |
| 1.1 | Local sem compressao | 320x240 | 25.0 | 0 | 1.8 |  |  | 0.5 |  |  |
| 1.1 | Local sem compressao | 1280x720 | 25.0 | 0 | 3.8 |  |  | 0.7 |  |  |
| 1.1 | Local sem compressao | 15 fps | 15.0 | 0 | 2.1 |  |  | 0.6 |  |  |
| 1.1 | Local sem compressao | 30 fps | 30.0 | 0 | 2.4 |  |  | 0.5 |  |  |
| 1.2 | Local com H.264 (base) | 500 kbps, ultrafast, 640x360 @ 25 | 25.0 | 0 | 2.3 |  |  | 1.7 |  |  |
| 1.2 | Local com H.264 | bitrate 200 | 25.0 | 0 | 2.7 |  |  | 1.8 |  |  |
| 1.2 | Local com H.264 | bitrate 1500 | 25.0 | 0 | 2.4 |  |  | 1.9 |  |  |
| 1.2 | Local com H.264 | preset fast | 25.0 | 0 | 2.9 |  |  | 2.9 |  |  |
| 1.2 | Local com H.264 | preset medium | 25.0 | 0 | 2.8 |  |  | 2.9 |  |  |
| 1.2 | Local com H.264 | 15 fps | 15.0 | 0 | 2.0 |  |  | 1.9 |  |  |
| 1.2 | Local com H.264 | 30 fps | 30.1 | 0 | 2.4 |  |  | 1.9 |  |  |
| 1.2 | Local com H.264 | 320x240 | 25.1 | 0 | 2.1 |  |  | 1.3 |  |  |
| 1.2 | Local com H.264 | 1280x720 | 25.1 | 0 | 4.4 |  |  | 4.0 |  |  |
| 1.2 | Local com H.264 | sem tune=zerolatency | 24.2 | 1 | 2.4 |  |  | 438.6 |  |  |
| 1.3 | UDP via localhost (original) | pipeline da atividade anterior | 25.0 | 0 | 3.0 | 1.0 | 2.0 | 10.5 | 796.4 | 7.03 |
| 1.3 | UDP via localhost | original sem tune=zerolatency | 25.0 | 0 | 2.6 | 0.8 | 1.9 | 449.1 | 795.9 | 7.53 |
| 1.3 | UDP via localhost | + key-int-max=25 | 25.0 | 0 | 2.9 | 0.8 | 2.1 | 10.0 | 799.2 | 1.09 |
| 1.3 | UDP via localhost | + config-interval=-1 | 25.0 | 0 | 2.8 | 0.9 | 1.9 | 9.7 | 796.4 | 7.09 |
| 1.3 | UDP via localhost | + alignment=7 | 25.0 | 0 | 2.7 | 0.8 | 1.9 | 1.4 | 745.9 | 7.07 |
| 1.3 | UDP via localhost | + sync=false | 25.0 | 0 | 2.9 | 1.0 | 1.9 | 1.4 | 795.6 | 7.06 |
| 1.3 | Pipeline modificada | todos os ajustes | 25.0 | 0 | 3.0 | 1.0 | 2.1 | 1.4 | 755.3 | 1.07 |
| 1.3 | Pipeline modificada | todos + receptor tsdemux latency=200 | 25.0 | 0 | 3.0 | 1.0 | 2.0 | 1.5 | 257.5 | 0.57 |
