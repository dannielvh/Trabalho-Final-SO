#!/usr/bin/env python3
"""Gera figuras em PNG e PDF a partir do CSV consolidado do simulador."""

from __future__ import annotations

import argparse
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


ROOT = Path(__file__).resolve().parents[1]
COLORS = {"cpu_bound": "#2563EB", "memory_bound": "#D97706", "mixed": "#059669"}
POLICY_LABELS = {"FCFS": "FCFS", "SJN": "SJN", "RR": "Round Robin", "Prioridade": "Prioridade"}


def load_rows(path: Path) -> list[dict[str, str]]:
    if not path.exists():
        raise SystemExit(f"CSV nao encontrado: {path}")
    with path.open(newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream))


def completed(rows: list[dict[str, str]], experiment: str) -> list[dict[str, str]]:
    return [row for row in rows if row.get("experiment") == experiment and row.get("status") == "completed"]


def number(row: dict[str, str], key: str) -> float | None:
    value = row.get(key, "")
    try:
        return float(value) if value else None
    except ValueError:
        return None


def save_figure(fig: plt.Figure, output: Path, name: str) -> None:
    output.mkdir(parents=True, exist_ok=True)
    fig.tight_layout()
    fig.savefig(output / f"{name}.png", dpi=220, bbox_inches="tight")
    fig.savefig(output / f"{name}.pdf", bbox_inches="tight")
    plt.close(fig)


def plot_scalability(rows: list[dict[str, str]], output: Path) -> None:
    data = completed(rows, "E5") or completed(rows, "E1")
    fig, ax = plt.subplots(figsize=(8.2, 5.0))
    if not data:
        ax.text(0.5, 0.5, "Sem resultados E1/E5", ha="center", va="center", transform=ax.transAxes)
    else:
        for workload in sorted({row["workload"] for row in data}):
            points: dict[int, list[float]] = defaultdict(list)
            for row in data:
                if row["workload"] != workload:
                    continue
                cores = int(row["cores"])
                speedup = number(row, "speedup_vs_baseline")
                if speedup is not None:
                    points[cores].append(speedup)
            xs = sorted(points)
            ys = [sum(points[x]) / len(points[x]) for x in xs]
            ax.plot(xs, ys, marker="o", linewidth=2.2, color=COLORS.get(workload), label=workload.replace("_", " "))
        max_cores = max(int(row["cores"]) for row in data)
        ax.plot([1, max_cores], [1, max_cores], linestyle="--", color="#64748B", label="ideal")
        ax.set_xticks(sorted({int(row["cores"]) for row in data}))
        ax.legend(frameon=False)
    ax.set_title("Speedup em funcao do numero de nucleos")
    ax.set_xlabel("Nucleos")
    ax.set_ylabel("Speedup vs. baseline")
    ax.grid(axis="y", alpha=0.25)
    save_figure(fig, output, "escalabilidade")


def plot_scheduling(rows: list[dict[str, str]], output: Path) -> None:
    data = completed(rows, "E2")
    groups: dict[tuple[str, bool], list[float]] = defaultdict(list)
    for row in data:
        value = number(row, "avg_turnaround_cycles")
        if value is not None:
            groups[(row["scheduler"], row["preemptive"].lower() == "true")].append(value)
    policies = sorted({key[0] for key in groups})
    fig, ax = plt.subplots(figsize=(9.0, 5.0))
    x = list(range(len(policies)))
    width = 0.36
    for index, (mode, label, color) in enumerate(((False, "Nao-preemptivo", "#2563EB"),
                                                  (True, "Preemptivo", "#D97706"))):
        values = [sum(groups[(policy, mode)]) / len(groups[(policy, mode)])
                  if groups[(policy, mode)] else 0 for policy in policies]
        ax.bar([value + (index - 0.5) * width for value in x], values, width=width,
               color=color, label=label)
    ax.set_xticks(x, [POLICY_LABELS.get(policy, policy) for policy in policies])
    ax.set_title("Tempo de retorno medio por politica e modo")
    ax.set_ylabel("Ciclos")
    ax.legend(frameon=False)
    ax.grid(axis="y", alpha=0.25)
    save_figure(fig, output, "escalonamento")


def plot_quantum(rows: list[dict[str, str]], output: Path) -> None:
    data = completed(rows, "E3")
    fig, axes = plt.subplots(1, 2, figsize=(10.0, 4.8), sharey=True)
    for ax, cores in zip(axes, (1, 2)):
        subset = [row for row in data if int(row["cores"]) == cores]
        for workload in sorted({row["workload"] for row in subset}):
            points: dict[int, list[float]] = defaultdict(list)
            for row in subset:
                if row["workload"] == workload:
                    value = number(row, "total_cycles")
                    if value is not None:
                        points[int(row["quantum"])].append(value)
            xs = sorted(points)
            ys = [sum(points[x]) / len(points[x]) for x in xs]
            ax.plot(xs, ys, marker="o", linewidth=2, color=COLORS.get(workload), label=workload.replace("_", " "))
        ax.set_title(f"{cores} nucleo{'s' if cores > 1 else ''}")
        ax.set_xlabel("Quantum (ciclos)")
        ax.set_xticks((1, 2, 4, 8, 16))
        ax.grid(alpha=0.25)
    axes[0].set_ylabel("Duracao total (ciclos)")
    if data:
        axes[1].legend(frameon=False, loc="best")
    fig.suptitle("Impacto do quantum no escalonamento Round Robin")
    save_figure(fig, output, "quantum")


def plot_context_cost(rows: list[dict[str, str]], output: Path) -> None:
    data = completed(rows, "E3")
    fig, ax = plt.subplots(figsize=(8.2, 5.0))
    for cores, color in ((1, "#2563EB"), (2, "#D97706")):
        points: dict[int, list[float]] = defaultdict(list)
        for row in data:
            if int(row["cores"]) == cores:
                value = number(row, "context_switch_cycles")
                if value is not None:
                    points[int(row["quantum"])].append(value)
        xs = sorted(points)
        ys = [sum(points[x]) / len(points[x]) for x in xs]
        if xs:
            ax.plot(xs, ys, marker="s", linewidth=2, color=color, label=f"{cores} core(s)")
    ax.set_title("Ciclos gastos em troca de contexto")
    ax.set_xlabel("Quantum (ciclos)")
    ax.set_ylabel("Ciclos de troca")
    ax.legend(frameon=False)
    ax.grid(alpha=0.25)
    save_figure(fig, output, "troca_contexto")


def plot_memory(rows: list[dict[str, str]], output: Path) -> None:
    data = completed(rows, "E4")
    fig, ax = plt.subplots(figsize=(8.2, 5.0))
    if data:
        groups: dict[tuple[int, str], list[float]] = defaultdict(list)
        for row in data:
            value = number(row, "total_cycles")
            if value is not None:
                groups[(int(row["frames"]), row["replacement"].upper())].append(value)
        frames = sorted({frame for frame, _ in groups})
        width = 0.36
        for index, policy in enumerate(("FIFO", "LRU")):
            values = [sum(groups[(frame, policy)]) / len(groups[(frame, policy)])
                      if groups[(frame, policy)] else 0 for frame in frames]
            ax.bar([frame + (index - 0.5) * width for frame in frames], values,
                   width=width, label=policy, color=("#2563EB" if policy == "FIFO" else "#D97706"))
        ax.set_xlabel("Quadros fisicos")
        ax.set_ylabel("Duracao total media (ciclos)")
        ax.legend(frameon=False)
        ax.set_title("Efeito dos quadros e da substituicao de paginas")
    else:
        pending = sum(1 for row in rows if row.get("experiment") == "E4"
                      and row.get("status") == "pending_memory_backend")
        ax.axis("off")
        ax.text(0.5, 0.58, "E4 pendente", ha="center", va="center", fontsize=20, weight="bold")
        ax.text(0.5, 0.43,
                f"{pending} combinacoes aguardam a integracao da MMU, dos quadros fisicos e das politicas FIFO/LRU.",
                ha="center", va="center", wrap=True, fontsize=11)
        ax.set_title("Experimento de memoria")
    save_figure(fig, output, "memoria")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=ROOT / "results.csv")
    parser.add_argument("--output", type=Path, default=ROOT / "figs")
    args = parser.parse_args()
    input_path = args.input if args.input.is_absolute() else ROOT / args.input
    output_path = args.output if args.output.is_absolute() else ROOT / args.output
    rows = load_rows(input_path)
    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10,
                         "axes.spines.top": False, "axes.spines.right": False})
    plot_scalability(rows, output_path)
    plot_scheduling(rows, output_path)
    plot_quantum(rows, output_path)
    plot_context_cost(rows, output_path)
    plot_memory(rows, output_path)
    print(f"Figuras PDF/PNG gravadas em {output_path.resolve()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
