#!/usr/bin/env python3
"""Gera tres cargas deterministicas de 20 jobs validos para a ISA RISC de 16 bits."""

from __future__ import annotations

import argparse
import random
from pathlib import Path


SEED = 20261125
LOGICAL_WORDS = 256


def load(register: int, address: int) -> int:
    return 0x1000 | (register << 8) | address


def store(register: int, address: int) -> int:
    return 0x3000 | (register << 8) | address


def alu(opcode: int, destination: int, source_a: int, source_b: int) -> int:
    return (opcode << 12) | (destination << 8) | (source_a << 4) | source_b


def render_job(name: str, priority: int, burst: int, code: list[int], data: dict[int, int]) -> str:
    if len(code) > LOGICAL_WORDS or any(address >= LOGICAL_WORDS for address in data):
        raise ValueError(f"{name} excedeu o espaco logico de {LOGICAL_WORDS} palavras")
    lines = [f"// Carga gerada deterministicamente: {name}", f".priority {priority}", f".burst {burst}"]
    lines.extend(f"{word:04X}" for word in code)
    lines.append(".data")
    lines.extend(f"{address:02X} {value & 0xFFFF:04X}" for address, value in sorted(data.items()))
    return "\n".join(lines) + "\n"


def make_cpu_job(rng: random.Random, job_id: int) -> str:
    priority = rng.randint(0, 10)
    operation_count = rng.randint(12, 50)
    code = [load(0, 0xF0), load(1, 0xF1), load(2, 0xF2)]
    operations = (0x2, 0x4, 0x5, 0x6)  # ADD, SUB, AND, OR
    for _ in range(operation_count):
        code.append(alu(rng.choice(operations), rng.randrange(8), rng.randrange(8), rng.randrange(8)))
    code.extend([store(2, 0xF3), 0xF000])
    job_name = f"cpu_bound/job_{job_id:02d}.txt"
    return render_job(job_name, priority, len(code), code,
                     {0xF0: rng.randrange(1, 100), 0xF1: rng.randrange(1, 100),
                      0xF2: rng.randrange(1, 100), 0xF3: 0})


def make_memory_job(rng: random.Random, job_id: int) -> str:
    priority = rng.randint(0, 10)
    access_pairs = rng.randint(12, 55)
    addresses = list(range(0xD0, 0xD8))
    code = [load(0, addresses[0]), load(1, addresses[1])]
    for index in range(access_pairs):
        address = addresses[index % len(addresses)]
        register = index % 8
        code.append(load(register, address))
        code.append(store(register, addresses[(index + 1) % len(addresses)]))
    code.append(0xF000)
    data = {address: rng.randrange(0, 0x1000) for address in addresses}
    job_name = f"memory_bound/job_{job_id:02d}.txt"
    return render_job(job_name, priority, len(code), code, data)


def make_mixed_job(rng: random.Random, job_id: int) -> str:
    priority = rng.randint(0, 10)
    iterations = rng.randint(1, 12)
    # 0..9: inicializacao, BEQ, calculo, acesso a dado e retorno do laco.
    code = [
        load(0, 0xF0),       # zero
        load(1, 0xF1),       # um
        load(2, 0xF2),       # contador
        load(3, 0xF3),       # acumulador
        0x7209,              # BEQ R2, R0, 9
        alu(0x2, 3, 3, 1),   # ADD R3, R3, R1
        store(3, 0xF3),
        alu(0x4, 2, 2, 1),   # SUB R2, R2, R1
        0x8004,              # JUMP 4
        0xF000,              # HALT
    ]
    estimated_cycles = 10 + 6 * iterations
    job_name = f"mixed/job_{job_id:02d}.txt"
    return render_job(job_name, priority, estimated_cycles, code,
                     {0xF0: 0, 0xF1: 1, 0xF2: iterations, 0xF3: rng.randrange(1, 100)})


def generate(output: Path, seed: int, count: int) -> None:
    rng = random.Random(seed)
    factories = {
        "cpu_bound": make_cpu_job,
        "memory_bound": make_memory_job,
        "mixed": make_mixed_job,
    }
    for profile, factory in factories.items():
        target = output / profile
        target.mkdir(parents=True, exist_ok=True)
        for job_id in range(1, count + 1):
            path = target / f"job_{job_id:02d}.txt"
            path.write_text(factory(rng, job_id), encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parent)
    parser.add_argument("--seed", type=int, default=SEED)
    parser.add_argument("--count", type=int, default=20)
    args = parser.parse_args()
    if args.count < 1:
        parser.error("--count precisa ser positivo")
    generate(args.output, args.seed, args.count)
    print(f"Workloads gravados em {args.output.resolve()} (seed={args.seed}, jobs por perfil={args.count})")


if __name__ == "__main__":
    main()
