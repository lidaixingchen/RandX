"""核对双标准公共接口观测的注册清单与真实测量轮次。"""

from __future__ import annotations

import argparse
from collections import Counter
from pathlib import Path

from compare_benchmark import BenchmarkDataError, benchmark_name, parse_results, read_benchmark_data


def check_observations(directory: Path, repetitions: int) -> int:
    names: set[str] = set()
    for standard in ("cpp17", "cpp23"):
        listing = (directory / f"{standard}.txt").read_text(encoding="utf-8").splitlines()
        registered = set(listing)
        if not registered or len(registered) != len(listing) or (names and names != registered):
            raise BenchmarkDataError(f"{standard} 基准注册为空、重复或与另一标准不一致")
        names = registered
        path = directory / f"{standard}.json"
        data = read_benchmark_data(path)
        medians = parse_results(data, str(path))
        if repetitions > 1 and medians.keys() != names:
            raise BenchmarkDataError(f"{standard} 中位数记录与注册清单不一致")

        expected = Counter((name, index) for name in names for index in range(repetitions))
        measured = Counter(
            (benchmark_name(row), row["repetition_index"])
            for row in data["benchmarks"] if row.get("run_type") == "iteration"
        )
        if not measured or measured != expected:
            raise BenchmarkDataError(f"{standard} 实测场景或重复轮次与注册清单不一致")
    return len(names)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--repetitions", type=int, required=True)
    args = parser.parse_args()
    try:
        count = check_observations(args.directory, args.repetitions)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"公共接口观测核对失败，{error}")
        return 1
    print(f"C++17 与 C++23 各 {count} 项公共接口观测，每项 {args.repetitions} 轮")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
