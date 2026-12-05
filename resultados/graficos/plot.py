#!/usr/bin/env python3
"""
Gera os gráficos do benchmark a partir de resultados/benchmark.csv.

Produz, em resultados/graficos/:
  - visitados.png : esquinas visitadas x V, um painel por taxa de alagamento
  - tempo.png     : tempo por consulta x V, um painel por taxa de alagamento
  - destaques.png : rota longa da DFS (esquerda) e paciente isolado (direita)

Uso: python resultados/graficos/plot.py   (rode da raiz do projeto)
Precisa de Python 3 com matplotlib.
"""
import csv
import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

AQUI = os.path.dirname(os.path.abspath(__file__))
CSV = os.path.join(AQUI, "..", "benchmark.csv")
OUT = AQUI

COR = {"dfs": "#2a78d6", "bfs": "#eb6834", "bidirecional": "#1baf7a"}
ROTULO = {"dfs": "DFS", "bfs": "BFS", "bidirecional": "BFS bidirecional"}
ALGS = ["dfs", "bfs", "bidirecional"]
PCTS = [0, 10, 20, 30]
GRID = "#e6e5e2"


def ler():
    with open(CSV, newline="") as f:
        return list(csv.DictReader(f))


DADOS = ler()


def serie(caso, pct, alg, campo):
    pts = []
    for r in DADOS:
        if r["caso"] == caso and int(r["alagamento"]) == pct and r["algoritmo"] == alg:
            pts.append((int(r["V"]), float(r[campo])))
    pts.sort()
    return [p[0] for p in pts], [p[1] for p in pts]


def estilo(ax, xlabel, ylabel, logy=True):
    ax.set_xscale("log")
    if logy:
        ax.set_yscale("log")
    ax.grid(True, which="both", color=GRID, lw=0.7)
    ax.set_axisbelow(True)
    for s in ("top", "right"):
        ax.spines[s].set_visible(False)
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)


def paineis(campo, titulo, ylabel, arquivo):
    fig, axs = plt.subplots(2, 2, figsize=(10, 7.5))
    for ax, pct in zip(axs.flat, PCTS):
        tem = False
        for alg in ALGS:
            x, y = serie("conectado", pct, alg, campo)
            if x:
                ax.plot(x, y, "-o", color=COR[alg], label=ROTULO[alg], ms=5, lw=1.8)
                tem = True
        estilo(ax, "V (esquinas)", ylabel)
        ax.set_title(f"alagamento {pct}%", fontsize=11)
        if tem and pct == 0:
            ax.legend(frameon=False, fontsize=9)
    fig.suptitle(titulo, fontsize=14, fontweight="bold")
    fig.tight_layout(rect=(0, 0, 1, 0.96))
    fig.savefig(os.path.join(OUT, arquivo), dpi=150, facecolor="white")
    plt.close(fig)


def destaques():
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.6))

    # esquerda: tamanho da rota (0% alagamento) — a DFS dispara
    for alg in ALGS:
        x, y = serie("conectado", 0, alg, "rota_med")
        if x:
            ax1.plot(x, y, "-o", color=COR[alg], label=ROTULO[alg], ms=5, lw=1.8)
    estilo(ax1, "V (esquinas)", "esquinas na rota")
    ax1.set_title("Tamanho da rota (0% alagamento)\nDFS acha rota, mas longa", fontsize=11)
    ax1.legend(frameon=False, fontsize=9)

    # direita: paciente isolado — bidirecional para quase na hora
    pct_iso = next((p for p in (30, 20, 10) if serie("isolado", p, "bfs", "visitados_med")[0]), None)
    if pct_iso is not None:
        for alg in ALGS:
            x, y = serie("isolado", pct_iso, alg, "visitados_med")
            if x:
                ax2.plot(x, y, "-o", color=COR[alg], label=ROTULO[alg], ms=5, lw=1.8)
        estilo(ax2, "V (esquinas)", "esquinas visitadas")
        ax2.set_title(f"Paciente isolado ({pct_iso}% alagamento)\n"
                      "bidirecional para quase na hora", fontsize=11)
        ax2.legend(frameon=False, fontsize=9)

    fig.tight_layout()
    fig.savefig(os.path.join(OUT, "destaques.png"), dpi=150, facecolor="white")
    plt.close(fig)


if __name__ == "__main__":
    paineis("visitados_med", "Esquinas visitadas x tamanho da cidade", "esquinas visitadas", "visitados.png")
    paineis("tempo_ms_med", "Tempo por consulta x tamanho da cidade", "tempo (ms)", "tempo.png")
    destaques()
    print("Graficos gerados em", OUT)
