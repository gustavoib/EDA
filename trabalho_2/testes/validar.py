#!/usr/bin/env python3
"""Compara o executavel com os exemplos e com um multiconjunto de referencia."""

import argparse
import bisect
import pathlib
import random
import subprocess
import sys
import tempfile


def run_program(program, text, input_path=None):
    """Executa por stdin ou pelo caminho de um arquivo, com limite de tempo."""
    command = [str(program)]
    if input_path is not None:
        command.append(str(input_path))
    result = subprocess.run(
        command, input=text if input_path is None else None,
        capture_output=True, text=True, timeout=60, encoding="utf-8",
    )
    if result.returncode != 0 or result.stderr:
        raise AssertionError(f"Falha do programa ({result.returncode}): {result.stderr}")
    return result.stdout


def reference_output(operations):
    """Calcula a saida esperada usando lista ordenada e contadores independentes."""
    keys = []
    counts = {}
    output = []
    for line in operations:
        fields = line.split()
        operation = fields[0]
        if operation == "IMP":
            output.extend(["IMP", ", ".join(
                str(key) for key in keys for _ in range(counts[key])
            )])
            continue
        key = int(fields[1])
        if operation == "INC":
            if key not in counts:
                bisect.insort(keys, key)
                counts[key] = 0
            counts[key] += 1
        elif operation == "REM":
            if key in counts:
                counts[key] -= 1
                if counts[key] == 0:
                    del counts[key]
                    keys.pop(bisect.bisect_left(keys, key))
        elif operation == "SUC":
            index = bisect.bisect_right(keys, key)
            output.extend([line, str(keys[index]) if index < len(keys) else "inf"])
        else:
            index = bisect.bisect_left(keys, key)
            output.extend([line, str(keys[index - 1]) if index else "-inf"])
    return "\n".join(output) + ("\n" if output else "")


def compare(program, operations, label):
    """Compara toda a saida e informa a primeira linha divergente."""
    expected = reference_output(operations)
    actual = run_program(program, "\n".join(operations) + "\n")
    if actual != expected:
        actual_lines = actual.splitlines()
        expected_lines = expected.splitlines()
        for index in range(max(len(actual_lines), len(expected_lines))):
            got = actual_lines[index] if index < len(actual_lines) else "<ausente>"
            want = expected_lines[index] if index < len(expected_lines) else "<ausente>"
            if got != want:
                raise AssertionError(f"{label}, linha {index + 1}: {got!r} != {want!r}")


def random_operations(seed, steps):
    """Gera duplicatas, valores proximos e chaves que ocupam todos os 32 bits."""
    rng = random.Random(seed)
    boundaries = [0, 1, 2, 15, 16, 255, 256, 65535, 65536,
                  2147483647, 2147483648, 4294967294, 4294967295]
    operations = ["IMP", "PRE 0", "SUC 4294967295"]
    for step in range(steps):
        mode = rng.randrange(4)
        if mode == 0:
            key = rng.choice(boundaries)
        elif mode == 1:
            key = rng.randrange(512)
        elif mode == 2:
            key = (rng.randrange(8) << 16) | rng.randrange(64)
        else:
            key = rng.getrandbits(32)
        operation = rng.choices(["INC", "REM", "SUC", "PRE"], [34, 30, 18, 18])[0]
        operations.append(f"{operation} {key}")
        if step % 1000 == 0:
            operations.append("IMP")
    operations.append("IMP")
    return operations


def test_reorganizations(program):
    """Forca divisao, uniao, redistribuicao, reindexacao e recriacao de blocos."""
    rng = random.Random(42)
    for pattern in range(3):
        keys = list(range(1200))
        if pattern == 1:
            keys.reverse()
        elif pattern == 2:
            rng.shuffle(keys)
        operations = []
        for key in keys:
            operations.extend([f"INC {key}", f"INC {key}"])
            if key % 17 == 0:
                operations.extend([f"PRE {key}", f"SUC {key}", "IMP"])
        rng.shuffle(keys)
        for index, key in enumerate(keys):
            operations.extend([f"REM {key}", f"REM {key}", f"REM {key}",
                               f"PRE {key}", f"SUC {key}"])
            if index % 19 == 0:
                operations.append("IMP")
        operations.extend(["IMP", "INC 4294967295", "INC 0", "IMP",
                           "REM 0", "REM 4294967295", "IMP"])
        compare(program, operations, f"reorganizacoes {pattern}")


def test_invalid_input(program):
    """Garante falhas explicitas por stderr sem contaminar a saida normal."""
    for text in ["INC -1\n", "INC 4294967296\n", "INC 12x\n", "INC\n",
                 "IMP 1\n", "INC 1 2\n", "XYZ 1\n"]:
        result = subprocess.run([str(program)], input=text, text=True,
                                capture_output=True, timeout=10)
        if result.returncode == 0 or not result.stderr or result.stdout:
            raise AssertionError(f"Entrada invalida aceita: {text!r}")


def main():
    """Mostra OK/FALHOU por arquivo e, opcionalmente, executa os testes extras."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--program", default="./programa")
    parser.add_argument("--only-official", action="store_true",
                        help="executa somente os pares .in/.out da pasta testes")
    parser.add_argument("--seeds", type=int, default=12)
    parser.add_argument("--steps", type=int, default=10000)
    args = parser.parse_args()
    program = pathlib.Path(args.program).resolve()
    if not program.is_file() and program.with_suffix(".exe").is_file():
        program = program.with_suffix(".exe")
    directory = pathlib.Path(__file__).resolve().parent
    official = sorted(directory.glob("*.in"))
    if not official:
        raise AssertionError("Nenhum teste fornecido foi encontrado")
    failures = 0
    for input_path in official:
        try:
            actual = run_program(program, None, input_path)
            expected = input_path.with_suffix(".out").read_text(encoding="utf-8")
            passed = actual == expected
        except (AssertionError, OSError, subprocess.TimeoutExpired) as error:
            print(error, file=sys.stderr)
            passed = False
        if passed:
            print(f"OK     testes/{input_path.name}")
        else:
            print(f"FALHOU testes/{input_path.name}")
            failures += 1
    if failures:
        return 1
    if args.only_official:
        return 0
    print(f"OK: {len(official)} testes fornecidos (saida completa)")
    compare(program, ["IMP", "PRE 0", "SUC 4294967295", "INC 0", "INC 0",
                      "INC 4294967295", "PRE 4294967295", "SUC 0", "REM 0",
                      "IMP", "REM 0", "PRE 4294967295", "REM 4294967295", "IMP"],
            "fronteiras")
    test_reorganizations(program)
    print("OK: fronteiras, duplicatas e reorganizacoes de blocos")
    for seed in range(args.seeds):
        compare(program, random_operations(seed, args.steps), f"semente {seed}")
    print(f"OK: {args.seeds} sementes x {args.steps} operacoes aleatorias")
    # Caminhos com espacos e terminacao CRLF tambem devem funcionar.
    with tempfile.TemporaryDirectory(prefix="veb testes ") as temp:
        input_path = pathlib.Path(temp) / "entrada com espacos.in"
        input_path.write_bytes(b"INC 1\r\n\r\nIMP\r\nPRE 1\r\nSUC 0\r\n")
        if run_program(program, None, input_path) != "IMP\n1\nPRE 1\n-inf\nSUC 0\n1\n":
            raise AssertionError("Falha no arquivo com CRLF e caminho com espacos")
    test_invalid_input(program)
    print("OK: leitura de arquivos e validacao de entrada")


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (AssertionError, OSError, subprocess.TimeoutExpired) as error:
        print(f"FALHOU: {error}", file=sys.stderr)
        sys.exit(1)
