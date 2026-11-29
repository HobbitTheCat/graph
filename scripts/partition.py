import json
import subprocess


def run_partition(
    partition_bin: str,
    graph_file: str,
    algo: str,
    seed: int,
    max_passes: int = 10,
    balance_factor: float = 0.03,
    min_coarse: int = 100,
    quiet: bool = True,
    output_csv: str | None = None,
) -> dict:
    cmd = [
        str(partition_bin), str(graph_file),
        "-a", str(algo),        "-r", str(seed),
        "-m", str(max_passes),  "-b", str(balance_factor),
        "-v", str(min_coarse),  "--json",
    ]
    if quiet:
        cmd.append("-q")
    if output_csv:
        cmd.extend(["-o", str(output_csv)])

    res = subprocess.run(cmd, check=False, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(
            f"Error running partition ({algo}, seed={seed}) on {graph_file}:\n{res.stderr}"
        )

    try:
        data = json.loads(res.stdout)
        if isinstance(data, list):
            return data[0]
        return data
    except json.JSONDecodeError as e:
        raise RuntimeError(f"Failed to parse JSON output: {res.stdout}\nError: {e}")

def run_suite(
    partition_bin: str,
    graph_files: list[str],
    algorithms: list[str],
    seeds: list[int],
    output_csv: str | None = None,
    max_passes: int = 10,
    balance_factor: float = 0.03,
    min_coarse: int = 100
) -> list[dict]:
    records = []
    # total_tasks = len(graph_files) * len(algorithms) * len(seeds)
    task_idx = 0

    for g_file in graph_files:
        for algo in algorithms:
            for seed in seeds:
                task_idx += 1
                # prefix = f"[{task_idx:03d}/{total_tasks:03d}]"
                rec = run_partition(
                    partition_bin=partition_bin,
                    graph_file=g_file,
                    algo=algo,
                    seed=seed,
                    output_csv=output_csv,
                    max_passes=max_passes,
                    balance_factor=balance_factor,
                    min_coarse=min_coarse,
                    quiet=True
                )
                records.append(rec)
    return records