# Exercício 2 - versões simples para a prova

Áudio digital (amostragem, PCM) e conversão de arquivo (H.264 + PCM em MOV). Código completo da atividade: [`../src/principal.cpp`](../src/principal.cpp).

> **Atenção:** escritos com as mesmas funções e elementos das aulas, mas **não compilados nesta máquina** (sem GStreamer/gcc aqui). Compile antes da prova para conferir.

| Arquivo | O que mostra |
|---|---|
| [01_audio_pcm_wav.c](01_audio_pcm_wav.c) | Gera tom e grava WAV escolhendo taxa, bits e canais. Calcula a taxa de bits e avisa de aliasing (Nyquist) |
| [02_converter_mov_texto.c](02_converter_mov_texto.c) | Exercício 2 com `gst_parse_launch`: `decodebin` -> H.264 + PCM (A ou B) -> `qtmux` |
| [03_converter_mov_manual.c](03_converter_mov_manual.c) | O mesmo, elemento por elemento: `pad-added` do `decodebin` e pads *request* do `qtmux` |

## Compilar e executar

Linux, dentro desta pasta:

```bash
mkdir -p build
gcc 01_audio_pcm_wav.c -o build/01_audio_pcm_wav $(pkg-config --cflags --libs gstreamer-1.0)
./build/01_audio_pcm_wav cd.wav 44100 16 2 440 3
./build/01_audio_pcm_wav tel.wav 8000 8 1 440 3
./build/01_audio_pcm_wav alias.wav 8000 16 1 5000 3
```

Windows, da raiz do repositório:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compilar-simples.ps1 exercicio-2/simples/02_converter_mov_texto.c
```

```powershell
$env:PATH = "$env:GSTREAMER_1_0_ROOT_MINGW_X86_64\bin;" + $env:PATH
```

```powershell
.\exercicio-2\simples\build\02_converter_mov_texto.exe exercicio-1\midia\exemplo.webm saida_A.mov A
```

## Contas que o 01 imprime (e que caem na teoria)

| Configuração | Conta | Taxa de bits | 1 minuto |
|---|---|---:|---:|
| CD | 44100 x 16 x 2 | 1.411.200 bit/s | ~10,6 MB |
| Opção A do exercício | 44100 x 16 x 2 | 1.411.200 bit/s | ~10,6 MB |
| Opção B do exercício | 8000 x 16 x 1 | 128.000 bit/s | ~0,96 MB |
| Telefonia (G.711) | 8000 x 8 x 1 | 64.000 bit/s | ~0,48 MB |

- **Nyquist**: só se representa sem aliasing frequências **abaixo de taxa/2**. Com 8000 Hz, o limite é 4000 Hz. Um tom de 5000 Hz amostrado a 8000 Hz aparece como 3000 Hz (8000 - 5000): isso é **aliasing**. Ouça `alias.wav`.
- **Bits por amostra** (quantização): cada bit dá ~6 dB de faixa dinâmica. 8 bits ~ 48 dB (chiado audível), 16 bits ~ 96 dB.
- **Canais**: estéreo dobra a taxa em relação ao mono.

## Pipeline do exercício 2

```text
            +-> videoconvert -> I420 -> x264enc -> h264parse -> queue -+
filesrc -> decodebin                                                   +-> qtmux -> filesink (.mov)
            +-> audioconvert -> audioresample -> PCM (A/B) -> queue ---+
```

Linha de comando equivalente:

```bash
gst-launch-1.0 -e filesrc location=entrada.webm ! decodebin name=d \
  qtmux name=m ! filesink location=saida.mov \
  d. ! videoconvert ! video/x-raw,format=I420 ! x264enc tune=zerolatency ! h264parse ! queue ! m. \
  d. ! audioconvert ! audioresample ! audio/x-raw,format=S16LE,rate=44100,channels=2 ! queue ! m.
```

`-e` manda EOS ao apertar Ctrl+C, para o muxer fechar o arquivo.

## Como adaptar

| Pedido | O que mudar |
|---|---|
| Outro contêiner | `matroskamux` (.mkv), `avimux` (.avi). `mp4mux` **não aceita PCM**: use `avenc_aac` ou `voaacenc` no áudio |
| Áudio comprimido | `audioconvert ! avenc_aac ! queue ! mux.` ou `opusenc` (Opus vai bem em `matroskamux`/`webmmux`) |
| Só áudio para WAV | `... ! audioconvert ! audioresample ! audio/x-raw,... ! wavenc ! filesink` |
| Só extrair o áudio | Ligar só o ramo de áudio e não criar o de vídeo |
| Outra qualidade de vídeo | `x264enc bitrate=500 speed-preset=fast key-int-max=30` |
| Reduzir resolução antes de codificar | `videoscale ! video/x-raw,width=640,height=360` antes do `x264enc` |
| Usar microfone | `autoaudiosrc` no lugar do `audiotestsrc` |

## Pontos para explicar

- **Contêiner x codec**: MOV/MP4/MKV/WebM organizam faixas e timestamps (contêiner). H.264/VP8/AAC/PCM são formas de codificar os dados (codec).
- **Uma pipeline só**: vídeo e áudio vêm do mesmo arquivo e precisam chegar juntos ao `qtmux` para serem intercalados pelos timestamps.
- **`queue` antes do muxer**: cada ramo ganha uma thread; o muxer espera dados dos dois.
- **EOS fecha o arquivo**: o `qtmux` grava o índice (*moov*) no fim. Matar o programa antes deixa o arquivo corrompido.
- **Por que MOV e não MKV** (do exercício): o leitor de MKV do Windows não tocava PCM estéreo; em MOV funciona.
