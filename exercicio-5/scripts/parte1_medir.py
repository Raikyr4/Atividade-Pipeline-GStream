"""Parte 1 - mede FPS, CPU e latencia das pipelines da investigacao de desempenho.

Roda cada experimento com gst-launch-1.0 e registra:
  * FPS efetivo: quadros exibidos por segundo, contados pelo fpsdisplaysink (last-message);
  * quadros descartados pelo sink (atraso na renderizacao, NAO perda de pacote);
  * CPU do processo: tempo de CPU / tempo real / nucleos (mesma escala do Gerenciador de Tarefas);
  * latencia interna da pipeline (tracer "latency" do GStreamer, da fonte ate o sink no mesmo processo);
  * nos testes UDP: tempo ate o primeiro quadro com o receptor entrando DEPOIS do transmissor.

Uso:
  python scripts/parte1_medir.py                 # todos os experimentos locais e UDP via localhost
  python scripts/parte1_medir.py --grupo 1.3     # so um grupo (1.1, 1.2, 1.3)
  python scripts/parte1_medir.py --receptor 5000 --rotulo "UDP entre dispositivos"
      mede apenas o receptor nesta maquina; o transmissor roda em outro computador.

Resultados: evidencias/parte1/resultados.csv, resultados.md e logs/.
"""
from __future__ import annotations

import argparse
import csv
import ctypes
import datetime as dt
import os
import platform
import re
import shlex
import shutil
import subprocess
import sys
import threading
import time
from dataclasses import dataclass, field
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
SAIDA = RAIZ / "evidencias" / "parte1"

FPS = "fpsdisplaysink text-overlay=true fps-update-interval=250"
CAPS_TS = '"video/mpegts,systemstream=(boolean)true,packetsize=(int)188"'
RECEPTOR = f"udpsrc port={{porta}} caps={CAPS_TS} ! tsdemux latency={{latencia}} ! queue ! h264parse ! avdec_h264 ! videoconvert ! {FPS}"


def fonte(w=640, h=360, fps=25):
    return f"videotestsrc is-live=true pattern=ball ! video/x-raw,width={w},height={h},framerate={fps}/1 ! videoconvert"


def h264_local(w=640, h=360, fps=25, bitrate=500, preset="ultrafast", tune="tune=zerolatency"):
    return (f"{fonte(w, h, fps)} ! x264enc {tune} speed-preset={preset} bitrate={bitrate} "
            f"! h264parse ! avdec_h264 ! videoconvert ! {FPS}")


def transmissor(keyint=False, zerolatency=True, config=False, alinhamento=False, sem_sync=False, porta=5000):
    """Pipeline MPEG-TS/UDP da atividade anterior (exercicio 4, a 25 fps) mais os ajustes da 1.3."""
    enc = "x264enc" + (" tune=zerolatency" if zerolatency else "") + " bitrate=500 speed-preset=ultrafast"
    enc += " key-int-max=25" if keyint else ""
    return (f"{fonte()} ! {enc} ! h264parse" + (" config-interval=-1" if config else "")
            + " ! mpegtsmux" + (" alignment=7" if alinhamento else "")
            + f" ! udpsink host=127.0.0.1 port={porta}" + (" sync=false" if sem_sync else ""))


@dataclass
class Experimento:
    grupo: str
    nome: str
    variavel: str
    pipeline: str             # pipeline local, ou transmissor nos testes UDP
    receptor: str | None = None


def experimentos(porta: int) -> list[Experimento]:
    r = RECEPTOR.format(porta=porta, latencia=700)  # 700 ms = padrao do tsdemux
    tx = lambda **k: transmissor(porta=porta, **k)  # noqa: E731
    todos = dict(keyint=True, config=True, alinhamento=True, sem_sync=True)
    return [
        # 1.1 Reproducao local sem compressao: uma variavel por vez a partir de 640x360 @ 25 fps.
        Experimento("1.1", "Local sem compressao (base)", "640x360 @ 25", f"{fonte()} ! {FPS}"),
        Experimento("1.1", "Local sem compressao", "320x240", f"{fonte(320, 240)} ! {FPS}"),
        Experimento("1.1", "Local sem compressao", "1280x720", f"{fonte(1280, 720)} ! {FPS}"),
        Experimento("1.1", "Local sem compressao", "15 fps", f"{fonte(fps=15)} ! {FPS}"),
        Experimento("1.1", "Local sem compressao", "30 fps", f"{fonte(fps=30)} ! {FPS}"),
        # 1.2 Codificacao + decodificacao H.264 no mesmo processo.
        Experimento("1.2", "Local com H.264 (base)", "500 kbps, ultrafast, 640x360 @ 25", h264_local()),
        Experimento("1.2", "Local com H.264", "bitrate 200", h264_local(bitrate=200)),
        Experimento("1.2", "Local com H.264", "bitrate 1500", h264_local(bitrate=1500)),
        Experimento("1.2", "Local com H.264", "preset fast", h264_local(preset="fast")),
        Experimento("1.2", "Local com H.264", "preset medium", h264_local(preset="medium")),
        Experimento("1.2", "Local com H.264", "15 fps", h264_local(fps=15)),
        Experimento("1.2", "Local com H.264", "30 fps", h264_local(fps=30)),
        Experimento("1.2", "Local com H.264", "320x240", h264_local(320, 240)),
        Experimento("1.2", "Local com H.264", "1280x720", h264_local(1280, 720)),
        Experimento("1.2", "Local com H.264", "sem tune=zerolatency", h264_local(tune="")),
        # 1.3 MPEG-TS/UDP via localhost. O receptor entra depois do transmissor.
        Experimento("1.3", "UDP via localhost (original)", "pipeline da atividade anterior", tx(), r),
        Experimento("1.3", "UDP via localhost", "original sem tune=zerolatency", tx(zerolatency=False), r),
        Experimento("1.3", "UDP via localhost", "+ key-int-max=25", tx(keyint=True), r),
        Experimento("1.3", "UDP via localhost", "+ config-interval=-1", tx(config=True), r),
        Experimento("1.3", "UDP via localhost", "+ alignment=7", tx(alinhamento=True), r),
        Experimento("1.3", "UDP via localhost", "+ sync=false", tx(sem_sync=True), r),
        Experimento("1.3", "Pipeline modificada", "todos os ajustes", tx(**todos), r),
        Experimento("1.3", "Pipeline modificada", "todos + receptor tsdemux latency=200", tx(**todos),
                    RECEPTOR.format(porta=porta, latencia=200)),
    ]


# ---------------------------------------------------------------- CPU do processo

def tempo_cpu(proc: subprocess.Popen) -> float | None:
    """Segundos de CPU (usuario + sistema) do processo, ou None se indisponivel."""
    try:
        if os.name == "nt":
            k32 = ctypes.windll.kernel32
            ft = [ctypes.c_ulonglong() for _ in range(4)]
            if not k32.GetProcessTimes(ctypes.c_void_p(int(proc._handle)), *[ctypes.byref(f) for f in ft]):
                return None
            return (ft[2].value + ft[3].value) / 1e7  # unidades de 100 ns
        campos = Path(f"/proc/{proc.pid}/stat").read_text().rsplit(")", 1)[1].split()
        return (int(campos[11]) + int(campos[12])) / os.sysconf("SC_CLK_TCK")
    except (OSError, AttributeError, ValueError, IndexError):
        return None


# ---------------------------------------------------------------- leitura da saida do gst-launch

RE_FPS = re.compile(r"last-message = rendered: (\d+), dropped: (\d+)")
RE_LAT = re.compile(r"latency, .*?time=\(guint64\)(\d+)")
RE_ERRO = re.compile(r"^(ERROR|WARNING|ERRO|AVISO)", re.I)


@dataclass
class Processo:
    rotulo: str
    args: list[str]
    proc: subprocess.Popen | None = None
    inicio: float = 0.0
    t_playing: float | None = None  # gst-launch leva ~1-2 s para carregar os plugins antes disso
    amostras: list[tuple[float, int, int]] = field(default_factory=list)  # (t, exibidos, descartados)
    latencias: list[tuple[float, float]] = field(default_factory=list)    # (t, ms)
    mensagens: list[str] = field(default_factory=list)
    trava: threading.Lock = field(default_factory=threading.Lock)

    def iniciar(self, gst_launch: str):
        env = dict(os.environ, GST_TRACERS="latency", GST_DEBUG="GST_TRACER:7")
        self.proc = subprocess.Popen([gst_launch, "-v", *self.args], stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                                     errors="replace", env=env)
        self.inicio = time.monotonic()
        threading.Thread(target=self._ler, daemon=True).start()

    def _ler(self):
        for linha in self.proc.stdout:
            agora = time.monotonic() - self.inicio
            if m := RE_FPS.search(linha):
                with self.trava:
                    self.amostras.append((agora, int(m[1]), int(m[2])))
                self.mensagens.append(f"{agora:7.2f}s {linha.split('last-message = ', 1)[1].strip()}")
            elif m := RE_LAT.search(linha):
                with self.trava:
                    self.latencias.append((agora, int(m[1]) / 1e6))
            elif "Setting pipeline to PLAYING" in linha and self.t_playing is None:
                self.t_playing = agora
                self.mensagens.append(f"{agora:7.2f}s {linha.strip()}")
            elif RE_ERRO.match(linha.strip()):
                self.mensagens.append(f"{agora:7.2f}s {linha.strip()}")

    def parar(self):
        if self.proc and self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(5)
            except subprocess.TimeoutExpired:
                self.proc.kill()

    def primeiro_quadro(self) -> float | None:
        """Instante (desde o inicio do processo) da 1a contagem com quadros exibidos.
        Resolucao: fps-update-interval (250 ms)."""
        with self.trava:
            return next((t for t, exib, _ in self.amostras if exib > 0), None)

    def espera_video(self) -> float | None:
        """Tempo entre a pipeline ir para PLAYING e o 1o quadro exibido."""
        t = self.primeiro_quadro()
        if t is None:
            return None
        return t - (self.t_playing if self.t_playing is not None else 0.0)

    def fps_entre(self, t0: float, t1: float) -> tuple[float | None, int]:
        """FPS efetivo (variacao de quadros exibidos / tempo) e descartes no intervalo."""
        with self.trava:
            janela = [a for a in self.amostras if t0 <= a[0] <= t1]
        if len(janela) < 2 or janela[-1][0] - janela[0][0] < 0.5:
            return None, 0
        (ta, ea, da), (tb, eb, db) = janela[0], janela[-1]
        return (eb - ea) / (tb - ta), db - da

    def latencia_media(self, t0: float, t1: float) -> float | None:
        with self.trava:
            valores = [ms for t, ms in self.latencias if t0 <= t <= t1]
        return sum(valores) / len(valores) if valores else None


class MedidorCpu:
    def __init__(self, processo: Processo):
        self.p = processo
        self.c0 = tempo_cpu(processo.proc)
        self.t0 = time.monotonic()

    def percentual(self) -> float | None:
        c1 = tempo_cpu(self.p.proc)
        if self.c0 is None or c1 is None:
            return None
        return 100.0 * (c1 - self.c0) / (time.monotonic() - self.t0) / (os.cpu_count() or 1)


# ---------------------------------------------------------------- execucao

def fmt(valor, casas=1, sufixo=""):
    return "indisponivel" if valor is None else f"{valor:.{casas}f}{sufixo}"


def salvar_log(nome: str, *processos: Processo):
    pasta = SAIDA / "logs"
    pasta.mkdir(parents=True, exist_ok=True)
    arquivo = pasta / (re.sub(r"[^\w]+", "_", nome).strip("_").lower() + ".txt")  # *.log e ignorado no git
    with arquivo.open("w", encoding="utf-8") as f:
        for p in processos:
            f.write(f"## {p.rotulo}\ngst-launch-1.0 {' '.join(p.args)}\n")
            f.write("\n".join(p.mensagens[-60:]) + "\n\n")


def rodar_local(exp: Experimento, gst: str, aquecimento: float, janela: float) -> dict:
    p = Processo("local", shlex.split(exp.pipeline))
    p.iniciar(gst)
    time.sleep(aquecimento)
    cpu = MedidorCpu(p)
    t0 = time.monotonic() - p.inicio
    time.sleep(janela)
    t1 = time.monotonic() - p.inicio
    uso = cpu.percentual()
    p.parar()
    fps, descartados = p.fps_entre(t0, t1)
    salvar_log(f"{exp.grupo}_{exp.nome}_{exp.variavel}", p)
    return dict(fps=fps, descartados=descartados, cpu=uso, cpu_tx=None, cpu_rx=None,
                latencia=p.latencia_media(t0, t1), latencia_rx=None, primeiro=None)


def rodar_udp(exp: Experimento, gst: str, atraso: float, janela: float) -> dict:
    tx = Processo("transmissor", shlex.split(exp.pipeline))
    tx.iniciar(gst)
    time.sleep(atraso)  # o receptor so abre depois: um cliente que entra no meio da transmissao
    rx = Processo("receptor", shlex.split(exp.receptor))
    rx.iniciar(gst)
    cpu_tx, cpu_rx = MedidorCpu(tx), MedidorCpu(rx)
    time.sleep(janela)
    t_fim = time.monotonic() - rx.inicio
    uso_tx, uso_rx = cpu_tx.percentual(), cpu_rx.percentual()
    rx.parar()
    tx.parar()

    primeiro = rx.primeiro_quadro()
    # FPS em regime: do 1o quadro + 1 s ate o fim (o periodo sem video aparece no "1o quadro").
    fps, descartados = (rx.fps_entre(primeiro + 1.0, t_fim) if primeiro is not None else (0.0, 0))
    t_tx = time.monotonic() - tx.inicio
    salvar_log(f"{exp.grupo}_{exp.nome}_{exp.variavel}", tx, rx)
    soma = None if uso_tx is None or uso_rx is None else uso_tx + uso_rx
    return dict(fps=fps, descartados=descartados, cpu=soma, cpu_tx=uso_tx, cpu_rx=uso_rx,
                latencia=tx.latencia_media(1.0, t_tx), latencia_rx=rx.latencia_media(0, t_fim),
                primeiro=rx.espera_video())


def rodar_receptor(porta: int, gst: str, janela: float) -> dict:
    rx = Processo("receptor", shlex.split(RECEPTOR.format(porta=porta, latencia=200)))
    rx.iniciar(gst)
    cpu = MedidorCpu(rx)
    time.sleep(janela)
    t_fim = time.monotonic() - rx.inicio
    uso = cpu.percentual()
    rx.parar()
    primeiro = rx.primeiro_quadro()
    fps, descartados = rx.fps_entre(primeiro + 1.0, t_fim) if primeiro is not None else (0.0, 0)
    salvar_log(f"receptor_{porta}", rx)
    return dict(fps=fps, descartados=descartados, cpu=uso, cpu_tx=None, cpu_rx=uso,
                latencia=None, latencia_rx=rx.latencia_media(0, t_fim), primeiro=rx.espera_video())


def localizar_gst_launch() -> str:
    candidatos = [shutil.which("gst-launch-1.0")]
    raiz = os.environ.get("GSTREAMER_1_0_ROOT_MINGW_X86_64") or os.environ.get("GSTREAMER_1_0_ROOT_MSVC_X86_64")
    if raiz:
        candidatos.append(str(Path(raiz) / "bin" / "gst-launch-1.0.exe"))
    for c in candidatos:
        if c and Path(c).exists():
            os.environ["PATH"] = str(Path(c).parent) + os.pathsep + os.environ["PATH"]
            return c
    sys.exit("gst-launch-1.0 nao encontrado (instale o GStreamer ou ajuste o PATH).")


def nome_cpu() -> str:
    if os.name == "nt":
        try:
            import winreg
            chave = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"HARDWARE\DESCRIPTION\System\CentralProcessor\0")
            return winreg.QueryValueEx(chave, "ProcessorNameString")[0].strip()
        except OSError:
            pass
    return platform.processor() or "desconhecida"


COLUNAS = ["grupo", "experimento", "variavel", "fps_efetivo", "quadros_descartados", "cpu_total_pct",
           "cpu_tx_pct", "cpu_rx_pct", "latencia_pipeline_ms", "latencia_receptor_ms", "primeiro_quadro_s"]


def linha_resultado(exp: Experimento, r: dict) -> dict:
    return {
        "grupo": exp.grupo, "experimento": exp.nome, "variavel": exp.variavel,
        "fps_efetivo": fmt(r["fps"]), "quadros_descartados": r["descartados"],
        "cpu_total_pct": fmt(r["cpu"]), "cpu_tx_pct": fmt(r["cpu_tx"]) if r["cpu_tx"] is not None else "",
        "cpu_rx_pct": fmt(r["cpu_rx"]) if r["cpu_rx"] is not None else "",
        "latencia_pipeline_ms": fmt(r["latencia"]) if r["latencia"] is not None else "",
        "latencia_receptor_ms": fmt(r["latencia_rx"]) if r["latencia_rx"] is not None else "",
        "primeiro_quadro_s": ("sem video" if r["primeiro"] is None and exp.receptor else
                              fmt(r["primeiro"], 2) if r["primeiro"] is not None else ""),
    }


def escrever(linhas: list[dict], cabecalho: str, sufixo: str):
    SAIDA.mkdir(parents=True, exist_ok=True)
    with (SAIDA / f"resultados{sufixo}.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, COLUNAS)
        w.writeheader()
        w.writerows(linhas)
    with (SAIDA / f"resultados{sufixo}.md").open("w", encoding="utf-8") as f:
        f.write(cabecalho + "\n\n")
        f.write("| Grupo | Experimento | Variavel | FPS efetivo | Descartes | CPU total % | CPU TX % | CPU RX % "
                "| Latencia pipeline (ms) | Latencia receptor (ms) | 1o quadro (s) |\n")
        f.write("|" + "---|" * 11 + "\n")
        for l in linhas:
            f.write("| " + " | ".join(str(l[c]) for c in COLUNAS) + " |\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--grupo", choices=["1.1", "1.2", "1.3"], help="roda so um grupo")
    ap.add_argument("--aquecimento", type=float, default=2.0, help="segundos ignorados no inicio (local)")
    ap.add_argument("--janela", type=float, default=6.0, help="segundos de medicao (local)")
    ap.add_argument("--atraso-receptor", type=float, default=3.0, help="receptor entra N s depois do transmissor")
    ap.add_argument("--janela-udp", type=float, default=14.0, help="segundos de recepcao nos testes UDP")
    ap.add_argument("--porta", type=int, default=5000)
    ap.add_argument("--receptor", type=int, metavar="PORTA", help="mede so o receptor (teste entre dispositivos)")
    ap.add_argument("--rotulo", default="UDP entre dispositivos", help="nome do experimento com --receptor")
    a = ap.parse_args()

    gst = localizar_gst_launch()
    saida = subprocess.run([gst, "--version"], capture_output=True, text=True).stdout.splitlines()
    versao = next((l for l in saida if l.startswith("GStreamer")), "GStreamer ?")
    cabecalho = (f"Medido em {dt.datetime.now():%Y-%m-%d %H:%M} | {nome_cpu()} | {os.cpu_count()} nucleos logicos | "
                 f"{platform.system()} {platform.release()} | {versao}\n\n"
                 "CPU = tempo de CPU do processo / tempo real / nucleos (escala do Gerenciador de Tarefas). "
                 "FPS efetivo = variacao de quadros exibidos pelo fpsdisplaysink / tempo. "
                 "Descartes = quadros descartados pelo sink (nao sao perdas de pacote). "
                 "Latencia = tracer latency do GStreamer, da fonte ate o sink dentro do mesmo processo "
                 "(nos testes UDP: transmissor = captura ate o udpsink; receptor = udpsrc ate a tela). "
                 "1o quadro = tempo entre o receptor (aberto depois do transmissor) entrar em PLAYING e exibir o 1o quadro, "
                 "com resolucao de 250 ms.")

    if a.receptor:
        print(f"Medindo o receptor na porta {a.receptor} por {a.janela_udp:.0f} s. Inicie o transmissor no outro computador.")
        r = rodar_receptor(a.receptor, gst, a.janela_udp)
        exp = Experimento("1.3", a.rotulo, f"porta {a.receptor}", "(transmissor em outro computador)", "")
        linha = linha_resultado(exp, r)
        print(linha)
        escrever([linha], cabecalho, "_" + re.sub(r"\W+", "_", a.rotulo.lower()))
        return

    lista = [e for e in experimentos(a.porta) if not a.grupo or e.grupo == a.grupo]
    linhas = []
    for i, exp in enumerate(lista, 1):
        print(f"[{i}/{len(lista)}] {exp.grupo} {exp.nome} - {exp.variavel} ...", flush=True)
        if exp.receptor:
            r = rodar_udp(exp, gst, a.atraso_receptor, a.janela_udp)
        else:
            r = rodar_local(exp, gst, a.aquecimento, a.janela)
        linha = linha_resultado(exp, r)
        linhas.append(linha)
        print("    " + ", ".join(f"{k}={v}" for k, v in linha.items() if k not in ("grupo", "experimento", "variavel") and v != ""), flush=True)
        time.sleep(1.0)  # libera a porta e a janela antes do proximo
    escrever(linhas, cabecalho, "" if not a.grupo else "_" + a.grupo.replace(".", "_"))
    print(f"\nResultados em {SAIDA}")


if __name__ == "__main__":
    main()
