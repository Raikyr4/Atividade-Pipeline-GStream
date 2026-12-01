# Exercício 4 - versões simples para a prova

Áudio RTP/UDP **entre dois dispositivos**, com estatísticas por segundo e simulação de rede ruim. Código completo: [`../src/principal.cpp`](../src/principal.cpp). Resultados medidos: [`../docs/experimentos.md`](../docs/experimentos.md).

> **Atenção:** mesmas pipelines e funções do exercício original (testado), mas estes arquivos **não foram compilados nesta máquina**. Compile antes da prova.

| Arquivo | O que mostra |
|---|---|
| [transmissor.c](transmissor.c) | IP obrigatório e validado, fonte `seno`/`bipe`/`mic`, pacotes de 20 ms (`max-ptime`), `netsim` opcional |
| [receptor.c](receptor.c) | Estilo orientado a eventos: `GMainLoop` + `gst_bus_add_watch` + `g_timeout_add_seconds`. Estatísticas a cada segundo e aviso de `udpsrc timeout` |

## Compilar e executar

Linux, nesta pasta:

```bash
mkdir -p build
gcc transmissor.c -o build/transmissor $(pkg-config --cflags --libs gstreamer-1.0)
gcc receptor.c -o build/receptor $(pkg-config --cflags --libs gstreamer-1.0)
```

Windows, da raiz do repositório:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-4/simples/receptor.c
```

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-4/simples/transmissor.c
```

```powershell
$env:PATH = "$env:GSTREAMER_1_0_ROOT_MINGW_X86_64\bin;" + $env:PATH
```

Roteiro entre duas máquinas (A transmite, B recebe):

1. Em B: `ipconfig` (Windows) ou `ip addr` (Linux) para pegar o IPv4. Libere a porta: `New-NetFirewallRule -DisplayName "RTP 5004" -Direction Inbound -Protocol UDP -LocalPort 5004 -Action Allow` (PowerShell como administrador).
2. Em B: `receptor 5004 50 30`.
3. Em A: `transmissor IP_DE_B 5004 bipe`.
4. Repita em B com `receptor 5004 500 30` e compare.

Na mesma máquina, para ver o efeito do jitter: `receptor 5004 50 20` e `transmissor 127.0.0.1 5004 seno simular`.

## Resultados do exercício (loopback + netsim)

| Rede | Latência do jitter buffer | Perdidos | Atrasados (`num-late`) | Latência da pipeline |
|---|---:|---:|---:|---:|
| loopback | 50 ms | 0 % | 0 | 70 ms |
| loopback | 500 ms | 0 % | 0 | 520 ms |
| loopback + netsim | 50 ms | **26,8 %** | 263 | 70 ms |
| loopback + netsim | 500 ms | **1,4 %** | 0 | 520 ms |

Leitura: sem jitter as duas latências entregam tudo, só muda o atraso. Com atrasos de até 120 ms, o buffer de 50 ms descarta 1 em cada 4 pacotes (áudio picotado); o de 500 ms absorve o jitter e sobra só o ~1 % que o `netsim` descarta de propósito, que nenhum buffer recupera.

## Como adaptar

| Pedido | O que mudar |
|---|---|
| Transmitir um arquivo de música/vídeo | Fonte `uridecodebin uri=file:///... ! audioconvert` (o `gst_parse_launch` liga o pad dinâmico sozinho) |
| Mais ou menos áudio por pacote | `max-ptime` (ns): 10 ms = 10000000, 40 ms = 40000000 |
| Mais jitter simulado | `netsim max-delay=300 delay-probability=0.5` |
| Mais perda simulada | `netsim drop-probability=0.05` |
| Gravar CSV das estatísticas | Em `a_cada_segundo`, além do `g_print`, `fprintf` num `FILE*` aberto no `main` |
| Ctrl+C mostrando o resumo (Linux) | `#include <glib-unix.h>` e `g_unix_signal_add(SIGINT, ao_acabar_tempo, &app)` |
| Receber vídeo também | Outra porta e outra pipeline (ver exercício 5) |

## Pontos para explicar

- **Estilo bloqueante x orientado a eventos**: o exercício 3 usa `gst_bus_timed_pop_filtered` num laço; aqui o `GMainLoop` chama funções quando algo acontece. Interfaces gráficas exigem o segundo estilo, pois não podem travar.
- **20 ms por pacote**: 160 bytes de PCMU + 12 (RTP) + 8 (UDP) + 20 (IP) = 200 bytes a cada 20 ms = **80 kbit/s** na rede, para 64 kbit/s de áudio. Pacotes maiores reduzem o overhead mas aumentam o atraso e o tamanho do corte quando um se perde.
- **Firewall e isolamento de clientes**: Wi-Fi de faculdade costuma bloquear tráfego entre clientes. Use hotspot do celular ou cabo.
- **Perda x atraso**: `num-lost` = nunca chegou (rede). `num-late` = chegou depois do prazo do buffer (problema de latência configurada baixa demais para o jitter).
