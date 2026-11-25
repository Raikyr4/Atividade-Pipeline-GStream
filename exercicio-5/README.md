# Exercicio 5 - diagnostico e evolucao do sistema de streaming

Atividade final: "Diagnostico e evolucao de um sistema de streaming multimidia".

- **Parte 1 (investigacao de desempenho):** o script [`scripts/parte1_medir.py`](scripts/parte1_medir.py) roda as pipelines do enunciado e mede FPS, CPU, latencia e tempo ate o primeiro quadro. Os resultados e a analise estao em [docs/parte1-analise.md](docs/parte1-analise.md).
- **Parte 2 (interfaces graficas):** [`servidor.c`](src/servidor.c) (transmissor) e [`cliente.c`](src/cliente.c) (receptor) usam GTK. As pipelines sao montadas pelas funcoes de [`pipeline.c`](src/pipeline.c), elemento por elemento, sem `gst-launch`.

## O que foi encontrado na Parte 1

A pipeline MPEG-TS/UDP da atividade anterior **funciona quando o receptor ja esta aberto**. O problema aparece quando o receptor entra depois do transmissor, que e o caso comum ao abrir o VLC: o video so aparece no proximo quadro-chave (IDR). Sem `key-int-max`, o x264 gera um IDR a cada **250 quadros** (10 s a 25 fps). Nesse intervalo o receptor recebe pacotes mas nao tem o que decodificar, e isso parece "ausencia de video".

| Receptor entrando 2 s depois do transmissor (`teste_pipeline`) | 1o quadro apos |
|---|---|
| Pipeline original (atividade anterior) | **7,8 s** |
| Pipeline modificada (`key-int-max=25`, `config-interval=-1`, `alignment=7`, `sync=false`) | **1,1 s** |

O FPS, quando o video aparece, e 25 nos dois casos, sem quadros descartados. Nesta maquina nao houve baixa fluidez: o problema era **ausencia de video** (GOP longo) mais **atraso** no receptor. O `tsdemux` reserva 700 ms por padrao; com 200 ms, a latencia do receptor cai de 755 para 258 ms. A tabela completa (FPS, CPU, latencia e cada ajuste isolado) e a tabela 1.4 estao em [docs/parte1-analise.md](docs/parte1-analise.md).

## Estrutura

```text
exercicio-5/
  src/pipeline.h, pipeline.c   construcao, validacao e controle das pipelines (so GStreamer)
  src/servidor.c               interface do transmissor
  src/cliente.c                interface do receptor, com video embutido
  src/gtk_compat.h             mesma interface compilando com GTK 3 ou GTK 4
  src/teste_pipeline.c         teste automatico das pipelines, sem interface
  scripts/compilar.ps1         compila no Windows (SDK MinGW do GStreamer)
  scripts/executar.ps1         abre servidor, cliente ou teste
  scripts/parte1_medir.py      experimentos da Parte 1 (FPS, CPU, latencia)
  scripts/capturar_janelas.ps1 abre os dois programas e salva imagens das janelas
  docs/                        analise da Parte 1 e diagramas
  evidencias/                  resultados medidos, logs e capturas de tela
```

## Requisitos

| | Windows (testado) | Linux |
|---|---|---|
| GStreamer | SDK MinGW x64 1.28 (Runtime + Development) | `libgstreamer1.0-dev`, plugins good/bad/ugly e `gstreamer1.0-libav` |
| Interface | GTK 4.20, que ja vem no SDK do GStreamer | GTK 3 (`libgtk-3-dev`) ou GTK 4 |
| Video embutido | `gtk4paintablesink` (vem no SDK) | `gtksink` (`gstreamer1.0-gtk3`) ou `gtk4paintablesink` (`gstreamer1.0-gtk4`) |
| Compilador | `gcc` MinGW-w64 x64 (o w64devkit em `.ferramentas/` e usado se existir) | `gcc` + `pkg-config` |
| Parte 1 | Python 3.9+ (so biblioteca padrao) | idem |

**Por que GTK 4 no Windows?** O enunciado prefere GTK 3, mas pede bibliotecas e compilador compativeis entre si (arquitetura e toolchain). O SDK MinGW do GStreamer 1.28 ja traz GTK 4 compilado com o mesmo toolchain, alem do `gtk4paintablesink` para embutir o video. Instalar um GTK 3 separado (MSYS2) misturaria duas copias de GLib. O codigo usa so widgets que existem nas duas versoes (GtkBox, GtkGrid, GtkLabel, GtkEntry, GtkButton, GtkComboBoxText, GtkSpinButton, GtkCheckButton). As poucas funcoes que mudam ficam em [`gtk_compat.h`](src/gtk_compat.h), entao o mesmo fonte compila com `gtk+-3.0`.

Para verificar as dependencias:

```powershell
& "$env:GSTREAMER_1_0_ROOT_MINGW_X86_64\bin\pkg-config.exe" --modversion gtk4 gstreamer-1.0
```

```bash
pkg-config --modversion gtk+-3.0 gstreamer-1.0   # Linux
```

## Compilar e executar

### Windows

```powershell
powershell -ExecutionPolicy Bypass -File ./scripts/compilar.ps1
```

```powershell
powershell -ExecutionPolicy Bypass -File ./scripts/executar.ps1 -Programa cliente
```

```powershell
powershell -ExecutionPolicy Bypass -File ./scripts/executar.ps1 -Programa servidor
```

```powershell
powershell -ExecutionPolicy Bypass -File ./scripts/executar.ps1 -Programa teste
```

### Linux (GTK 3)

```bash
gcc src/servidor.c src/pipeline.c -o servidor $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0)
gcc src/cliente.c src/pipeline.c -o cliente $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0)
gcc src/teste_pipeline.c src/pipeline.c -o teste_pipeline $(pkg-config --cflags --libs gstreamer-1.0)
```

Ou com CMake: `cmake -B build && cmake --build build` (`-DUSAR_GTK4=ON` para GTK 4).

> O caminho GTK 3 foi escrito com as APIs equivalentes, mas **so o GTK 4 foi compilado e testado** nesta maquina (Windows, sem GTK 3 disponivel).

### Opcoes de demonstracao

Os dois programas aceitam `--iniciar`, que clica em Iniciar ao abrir, e `--encerrar-apos=S`, que fecha a janela depois de S segundos. Foi assim que as capturas de [evidencias/](evidencias/) foram feitas, com [`scripts/capturar_janelas.ps1`](scripts/capturar_janelas.ps1).

## Parte 2: como as interfaces atendem aos requisitos

| Requisito | Servidor (transmissor) | Cliente (receptor) |
|---|---|---|
| Rede | IP de destino (`GtkEntry`) e porta UDP (`GtkSpinButton`) | Porta UDP de recepcao e latencia do `tsdemux` (`GtkSpinButton`) |
| Qualidade / reproducao | Resolucao, taxa de quadros, imagem de teste e speed-preset (`GtkComboBoxText`), bitrate (`GtkSpinButton`), mais os 5 ajustes da Parte 1.3 (`GtkCheckButton`) | Area de video na propria janela (`GtkPicture` + `gtk4paintablesink`, ou `gtksink` no GTK 3) ou janela separada (`autovideosink`) |
| Botoes | Iniciar e Interromper | Iniciar e Interromper |
| Estado | Bolinha colorida + texto: Parado / Iniciando / Transmitindo / Erro. Taxa real enviada (`bytes-served` do `udpsink`) | Aguardando pacotes / Recebendo sem video / Reproduzindo N fps / Fluxo interrompido / Erro. Quadros exibidos e descartados, kbps, tempo ate o 1o pacote e o 1o quadro |

![Servidor](evidencias/gui_servidor.png) ![Cliente](evidencias/gui_cliente.png)

Pontos pedidos no enunciado e onde estao no codigo:

- **Valores da interface:** `compat_entrada_texto()` (`gtk_entry_get_text` no GTK 3, `gtk_editable_get_text` no GTK 4) e `gtk_spin_button_get_value_as_int()`, em `ler_interface()` de `servidor.c`.
- **Validacao antes de iniciar:** `validar_config_transmissor()` / `validar_config_receptor()` recusam IP invalido, porta fora de 1-65535, resolucao impar, bitrate fora da faixa e latencia fora de 0-5000 ms. O erro aparece no indicador, sem abrir a pipeline.
- **`g_object_set()` e `gst_element_set_state()`:** em `criar_pipeline_transmissor()`, `criar_pipeline_receptor()`, `iniciar_pipeline()` (PLAYING) e `encerrar_pipeline()` (NULL + `gst_object_unref`).
- **Nada bloqueante nos eventos:** `gst_element_set_state()` retorna na hora (ASYNC). Erros e mudancas de estado chegam pelo `gst_bus_add_watch()`, tratado no loop principal. As estatisticas sao lidas por `g_timeout_add_seconds()`.
- **PLAYING nao e garantia de video:** o cliente usa duas sondas (pad probes), uma para os bytes que chegam ao `udpsrc` e outra para o primeiro quadro que chega ao sink. Ver [docs/diagramas.md](docs/diagramas.md).
- **Receptor compativel com o transmissor:** os dois usam H.264 em MPEG-TS sobre UDP. O `udpsrc` declara `video/mpegts,systemstream=true,packetsize=188`. O mesmo fluxo abre no VLC em `udp://@:5000`.
- **Liberacao de recursos:** Interromper e fechar a janela levam a pipeline a NULL e removem a vigia do barramento, o temporizador e o paintable/widget de video.
- **Desafio adicional (video na janela):** no GTK 4, o `gtk4paintablesink` fornece um `GdkPaintable` exibido num `GtkPicture`. No GTK 3, o `gtksink` fornece um widget. Esses sinks substituem o `GstVideoOverlay` + `gst_video_overlay_set_window_handle()`, que exigiria o handle nativo da janela.

## Entre dois computadores

1. No receptor, descubra o IPv4 (`ipconfig`), abra o cliente e clique em Iniciar. Na primeira vez, o Windows pergunta se o `cliente.exe` pode usar a rede: permita, ou libere a porta num PowerShell **como administrador**:

   ```powershell
   New-NetFirewallRule -DisplayName "MPEG-TS 5000" -Direction Inbound -Protocol UDP -LocalPort 5000 -Action Allow
   ```

2. No transmissor, abra o servidor, digite o IP do receptor e clique em Iniciar.
3. Para medir o receptor com o script da Parte 1: `python scripts/parte1_medir.py --receptor 5000`.

Em redes que isolam os clientes (Wi-Fi da faculdade), use o hotspot do celular ou um cabo, como no exercicio 4.

## Problemas comuns

| Sintoma | Causa provavel | O que fazer |
|---|---|---|
| Cliente em "Aguardando pacotes" | IP/porta errados, firewall ou rede com isolamento | Confira o IP do receptor e libere a porta UDP |
| Video com cerca de 1 s de atraso | `tsdemux latency` alta (700 ms e o padrao do GStreamer) | Reduza a latencia do tsdemux no cliente (200 ms e o padrao do programa) |
| "Recebendo pacotes, mas sem video" por varios segundos | Transmissor sem `key-int-max` / `config-interval`: falta um IDR com SPS/PPS | Deixe os ajustes da Parte 1.3 marcados no servidor |
| "Address already in use" no cliente | Outro programa (VLC, outro cliente) ja usa a porta | Feche o outro receptor ou troque a porta |
| `Failed to load module ... libgiolibproxy.dll` | Modulo opcional de proxy do GIO, ausente no SDK | Pode ignorar |
| `GtkText - did not receive a focus-out event` | Aviso do GTK 4 no Windows ao trocar de janela | Pode ignorar |
