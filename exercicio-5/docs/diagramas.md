# Diagramas do exercicio 5

## Pipelines (melhor resultado da Parte 1)

```mermaid
flowchart LR
    subgraph S["servidor.exe (transmissor)"]
        A[videotestsrc<br/>is-live=true] --> B[capsfilter<br/>WxH @ FPS] --> C[videoconvert]
        C --> D[x264enc<br/>bitrate, speed-preset<br/>tune=zerolatency<br/>key-int-max=FPS]
        D --> E[h264parse<br/>config-interval=-1] --> F[mpegtsmux<br/>alignment=7] --> G[udpsink<br/>host, port<br/>sync=false]
    end
    G -- "MPEG-TS sobre UDP<br/>datagramas de 1316 bytes" --> H
    subgraph C2["cliente.exe (receptor)"]
        H[udpsrc<br/>port, caps video/mpegts<br/>timeout=3 s] --> I[tsdemux]
        I -. "pad-added<br/>(video/x-h264)" .-> J[queue] --> K[h264parse] --> L[avdec_h264] --> M[videoconvert]
        M --> N[fpsdisplaysink<br/>conta quadros] --> O[gtk4paintablesink / gtksink<br/>ou autovideosink]
    end
```

O `tsdemux` so cria o pad de video depois de ler as tabelas PAT/PMT do fluxo, por isso a ligacao com a `queue` e feita no sinal `pad-added`.

## Threads e eventos

```mermaid
sequenceDiagram
    participant U as Usuario
    participant L as Loop principal (GLib/GTK)
    participant P as Pipeline (threads de streaming)
    U->>L: clique em Iniciar
    L->>L: le os campos e valida (validar_config_*)
    L->>P: criar_pipeline_*() + gst_element_set_state(PLAYING)
    Note over L: retorna na hora: nada bloqueia a interface
    P-->>L: GstBus (gst_bus_add_watch): STATE_CHANGED, ERROR, GstUDPSrcTimeout
    P-->>P: pad probes contam bytes e o 1o quadro (protegidos por GMutex)
    loop a cada 1 s (g_timeout_add_seconds)
        L->>P: le bytes-served / frames-rendered / contadores das sondas
        L->>L: atualiza o indicador de estado
    end
    U->>L: clique em Interromper ou fecha a janela
    L->>P: gst_element_set_state(NULL) + gst_object_unref
```

Nenhuma funcao de GTK e chamada nas threads de streaming: as sondas so escrevem contadores protegidos por `GMutex`, e a interface le esses valores no temporizador do loop principal.

## Indicador de estado do cliente

```mermaid
flowchart TD
    A{chegou algum byte<br/>no udpsrc?} -- nao --> B[Aguardando pacotes na porta N<br/>apos 3 s: confira IP, porta e firewall]
    A -- sim --> C{sem pacotes ha 3 s ou mais?}
    C -- sim --> D[Fluxo interrompido]
    C -- nao --> E{sem pacotes no ultimo segundo?}
    E -- sim --> F[Nenhum pacote no ultimo segundo]
    E -- nao --> G{algum quadro chegou ao sink?}
    G -- nao --> H[Recebendo pacotes, mas sem video:<br/>aguardando quadro-chave com SPS/PPS]
    G -- sim --> I{quadros no ultimo segundo?}
    I -- nao --> J[Recebendo, mas nenhum quadro exibido]
    I -- sim --> K[Reproduzindo video: N fps]
```

O estado `PLAYING` do GStreamer aparece so como informacao extra ("Estado GStreamer"). Ele nao serve de indicador porque nao garante que ha video. Com o `udpsrc`, que e uma fonte ao vivo, a pipeline do receptor fica em `PAUSED -> PLAYING` pendente ate o primeiro quadro chegar ao sink. Depois disso continua em `PLAYING` mesmo que o transmissor pare.
