#!/usr/bin/env python3
"""Executa E1-E5, consolida resultados e marca dependencias ausentes."""

from __future__ import annotations

import argparse
import csv
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CSV_FIELDS = [
    "run_id", "experiment", "workload", "cores", "scheduler", "preemptive",
    "quantum", "ctx_cost", "frames", "offset_bits", "replacement", "memory_backend",
    "jobs_total", "jobs_completed", "total_cycles", "cpu_cycles", "context_switch_cycles",
    "throughput_jobs_per_cycle", "avg_turnaround_cycles", "avg_waiting_cycles",
    "avg_response_cycles", "avg_core_utilization", "avg_core_efficiency", "baseline_cycles",
    "baseline_cpu_cycles", "baseline_context_switch_cycles", "baseline_throughput_jobs_per_cycle",
    "baseline_avg_turnaround_cycles", "baseline_avg_waiting_cycles", "baseline_avg_response_cycles",
    "baseline_avg_core_utilization", "baseline_avg_core_efficiency",
    "speedup_vs_baseline", "parallel_efficiency",
    "status", "notes",
]


def workload_files(profile: str) -> list[str]:
    return [path.relative_to(ROOT).as_posix()
            for path in sorted((ROOT / "workloads" / profile).glob("job_*.txt"))]


def append_pending_e4(rows_path: Path, profile: str, frames: int, replacement: str, job_count: int) -> None:
    row = {field: "" for field in CSV_FIELDS}
    row.update({
        "run_id": f"pending-E4-{profile}-{frames}-{replacement}",
        "experiment": "E4",
        "workload": profile,
        "cores": 1,
        "scheduler": "FCFS",
        "preemptive": "false",
        "quantum": 10,
        "ctx_cost": 0,
        "frames": frames,
        "offset_bits": 8,
        "replacement": replacement,
        "memory_backend": "per_process_logical",
        "jobs_total": job_count,
        "status": "pending_memory_backend",
        "notes": "E4 requer MMU, quadros fisicos e FIFO/LRU globais (Integrante B)",
    })
    with rows_path.open("a", newline="", encoding="utf-8") as stream:
        csv.DictWriter(stream, fieldnames=CSV_FIELDS).writerow(row)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, default=None,
                        help="Executavel; padrao: simulador no diretorio do projeto")
    parser.add_argument("--output", type=Path, default=ROOT / "results.csv")
    args = parser.parse_args()
    if args.binary is not None:
        binary = args.binary.resolve() if args.binary.is_absolute() else (ROOT / args.binary).resolve()
    else:
        candidates = [ROOT / "simulador", ROOT / "simulador.exe"]
        binary = next((candidate.resolve() for candidate in candidates if candidate.exists()),
                      candidates[-1].resolve())
    output = args.output if args.output.is_absolute() else (ROOT / args.output)
    output.parent.mkdir(parents=True, exist_ok=True)

    subprocess.run([sys.executable, str(ROOT / "workloads" / "generate_workloads.py"),
                    "--output", str(ROOT / "workloads")], check=True, cwd=ROOT)
    if not binary.exists():
        raise SystemExit(f"Executavel nao encontrado: {binary}. Compile o projeto com make primeiro.")

    capability = subprocess.run([str(binary), "--capabilities"], cwd=ROOT,
                                check=True, text=True, capture_output=True).stdout
    paging_available = "paging=1" in capability.splitlines()

    with output.open("w", newline="", encoding="utf-8") as stream:
        csv.DictWriter(stream, fieldnames=CSV_FIELDS).writeheader()

    run_count = 0

    def run(profile: str, experiment: str, cores: int, scheduler: str,
            preemptive: bool = False, quantum: int = 10, ctx_cost: int = 0,
            frames: int | None = None, replacement: str | None = None) -> None:
        nonlocal run_count
        files = workload_files(profile)
        if not files:
            raise RuntimeError(f"Nenhum job gerado em workloads/{profile}")
        command = [str(binary), "--cores", str(cores), "--sched", scheduler,
                   "--quantum", str(quantum), "--ctx-cost", str(ctx_cost),
                   "--preemptive" if preemptive else "--nonpreemptive",
                   "--workload", profile, "--experiment", experiment,
                   "--out", str(output), "--jobs", *files]
        if frames is not None:
            command.extend(["--frames", str(frames)])
        if replacement is not None:
            command.extend(["--repl", replacement])
        result = subprocess.run(command, cwd=ROOT, text=True, capture_output=True)
        if result.returncode != 0:
            raise RuntimeError("Falha ao executar " + " ".join(command) +
                               "\n" + result.stdout + "\n" + result.stderr)
        run_count += 1
        print(f"[{run_count:03d}] {experiment} | {profile} | cores={cores} "
              f"sched={scheduler} | preemptive={preemptive} | q={quantum}")

    profiles = ("cpu_bound", "memory_bound", "mixed")
    policies = ("fcfs", "sjn", "rr", "priority")
    for profile in profiles:
        for cores in (1, 2, 4):
            run(profile, "E1", cores, "fcfs")

    for profile in profiles:
        for cores in (1, 2):
            for policy in policies:
                for preemptive in (False, True):
                    run(profile, "E2", cores, policy, preemptive, quantum=4, ctx_cost=2)

    for profile in profiles:
        for cores in (1, 2):
            for quantum in (1, 2, 4, 8, 16):
                run(profile, "E3", cores, "rr", True, quantum=quantum, ctx_cost=2)

    for profile in profiles:
        if paging_available:
            for frames in (2, 4, 8, 16):
                for replacement in ("fifo", "lru"):
                    run(profile, "E4", 1, "fcfs", frames=frames, replacement=replacement)
        else:
            count = len(workload_files(profile))
            for frames in (2, 4, 8, 16):
                for replacement in ("fifo", "lru"):
                    append_pending_e4(output, profile, frames, replacement, count)

    for profile in profiles:
        for cores in (1, 2, 4, 8):
            run(profile, "E5", cores, "fcfs")

    print(f"Experimentos concluidos: {run_count}; resultados: {output.resolve()}")
    if not paging_available:
        print("E4 ficou marcado como pendente: o backend paginado/FIFO/LRU de B ainda nao esta no projeto.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
