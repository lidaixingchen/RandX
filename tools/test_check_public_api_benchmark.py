"""验证两个语言标准的公共接口测量覆盖。"""

from __future__ import annotations

import json
import os
from pathlib import Path
import tempfile
import unittest

from check_public_api_benchmark import check_observations
from compare_benchmark import BenchmarkDataError


class PublicApiBenchmarkTests(unittest.TestCase):
    def setUp(self) -> None:
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.names = ("BM_StreamSequenceNext/ordinary_batch", "BM_RandWeighted/weights:32")
        self.repetitions = 2
        for standard in ("cpp17", "cpp23"):
            self.write_observations(standard, self.names)

    def write_observations(self, standard: str, names: tuple[str, ...]) -> None:
        (self.root / f"{standard}.txt").write_text("\n".join(names), encoding="utf-8")
        rows = []
        for name in names:
            result = {"name": name, "run_name": name, "cpu_time": 2.0, "time_unit": "ns"}
            for index in range(self.repetitions):
                rows.append({**result, "run_type": "iteration", "repetition_index": index})
            rows.append({**result, "run_type": "aggregate", "aggregate_name": "median"})
        (self.root / f"{standard}.json").write_text(json.dumps({"benchmarks": rows}), encoding="utf-8")

    def test_matching_observations(self) -> None:
        self.assertEqual(check_observations(self.root, self.repetitions), len(self.names))

    @unittest.skipUnless(os.name == "nt", "Windows 本机编码")
    def test_windows_host_name_preserves_raw_measurements(self) -> None:
        path = self.root / "cpp17.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        data["context"] = {"host_name": "测量机"}
        raw = json.dumps(data, ensure_ascii=False).encode("mbcs")
        path.write_bytes(raw)
        self.assertEqual(check_observations(self.root, self.repetitions), len(self.names))
        self.assertEqual(path.read_bytes(), raw)

    def test_empty_results(self) -> None:
        (self.root / "cpp17.json").write_text('{"benchmarks":[]}', encoding="utf-8")
        with self.assertRaises(BenchmarkDataError):
            check_observations(self.root, self.repetitions)

    def test_mismatched_registrations(self) -> None:
        self.write_observations("cpp23", self.names[:1])
        with self.assertRaises(BenchmarkDataError):
            check_observations(self.root, self.repetitions)

    def test_missing_or_failed_measurement(self) -> None:
        path = self.root / "cpp23.json"
        original = path.read_text(encoding="utf-8")
        for issue in ("error", "missing", "duplicate"):
            with self.subTest(issue=issue):
                data = json.loads(original)
                rows = data["benchmarks"]
                if issue == "error":
                    rows[0]["error_occurred"] = True
                elif issue == "missing":
                    rows.pop(0)
                else:
                    rows[1]["repetition_index"] = rows[0]["repetition_index"]
                path.write_text(json.dumps(data), encoding="utf-8")
                with self.assertRaises(BenchmarkDataError):
                    check_observations(self.root, self.repetitions)
