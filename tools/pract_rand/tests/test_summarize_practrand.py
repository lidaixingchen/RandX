"""PractRand 计划与运行报告汇总决策测试."""

from __future__ import annotations

import contextlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from typing import Any

PRACTRAND_DIR: Path = Path(__file__).resolve().parents[1]
if str(PRACTRAND_DIR) not in sys.path:
    sys.path.insert(0, str(PRACTRAND_DIR))

from summarize_practrand import summarize, aggregate_status, main, read_plan


class TestSummarizePractRand(unittest.TestCase):
    def test_confirmed_statistical_failure_keeps_priority_with_report_errors(self) -> None:
        self.assertEqual(
            aggregate_status([{"status": "statistical_failure"}], ["另一项目报告损坏"]),
            "statistical_failure",
        )
        self.assertEqual(
            aggregate_status(
                [{"status": "environment_error"}, {"status": "inconclusive"}], []
            ),
            "environment_error",
        )
        self.assertEqual(aggregate_status([{"status": "inconclusive"}], []), "inconclusive")

    def setUp(self) -> None:
        self.expected: dict[str, Any] = {
            "engine": "sfc64",
            "randx_commit": "same-randx-commit",
            "practrand_commit": "same-practrand-commit",
            "profile": "quick",
            "profile_acceptance_status": "initial_unverified",
            "input_width_bits": 64,
            "seed_strategy": "fixed",
            "seed_value": 11400714819323198485,
            "checkpoint_min_bytes": 1024 * 1024,
            "target_bytes": 4 * 1024 * 1024 * 1024,
            "timeout_seconds": 1800,
            "test_parameters": ["stdin64", "-tlmin", "1M", "-tlmax", "4G", "-te", "1"],
        }
        self.actual: dict[str, Any] = {
            **self.expected,
            "status": "pass",
            "phase": "final",
            "execution_status": "ok",
            "statistical_status": "pass",
            "reason": "complete",
            "reported_tested_bytes": self.expected["target_bytes"],
            "test_count": 126,
            "run_suspicious_count": 1,
            "suspicious_markers": [
                {
                    "test_name": "BCFN mildly suspicious",
                    "checkpoint_bytes": self.expected["target_bytes"],
                    "line_number": 4,
                    "log_file": "logs/sfc64.log",
                }
            ],
            "log_file": "logs/sfc64.log",
        }

    def _summarize(self, expected: dict[str, Any] | None = None, actual: dict[str, Any] | None = None,
                   matrix_result: str = "success", plan_result: str = "success") -> dict[str, Any]:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root: Path = Path(temporary_directory)
            results_dir: Path = root / "results"
            results_dir.mkdir()
            plan_path: Path = root / "plan.json"
            report_path: Path = results_dir / "sfc64.json"
            plan_data: dict[str, Any] = {
                "schema_version": "1.0",
                "profile": "quick",
                "profile_acceptance_status": "initial_unverified",
                "items": [expected or self.expected],
            }
            plan_path.write_text(json.dumps(plan_data), encoding="utf-8")
            if actual is not None:
                report_path.write_text(json.dumps([actual]), encoding="utf-8")
            return summarize(
                plan_path,
                results_dir,
                plan_result=plan_result,
                matrix_result=matrix_result,
            )

    def test_complete_matching_report_passes_and_keeps_run_wide_markers(self) -> None:
        result: dict[str, Any] = self._summarize(actual=self.actual)
        self.assertEqual(result["status"], "pass")
        self.assertEqual(result["projects"][0]["run_suspicious_count"], 1)
        self.assertEqual(result["projects"][0]["suspicious_markers"][0]["log_file"], "logs/sfc64.log")

    def test_execution_status_is_required_for_complete_pass(self) -> None:
        for status in (None, "unexpected"):
            actual: dict[str, Any] = dict(self.actual)
            if status is None:
                del actual["execution_status"]
            else:
                actual["execution_status"] = status
            with self.subTest(status=status):
                self.assertEqual(self._summarize(actual=actual)["status"], "environment_error")

    def test_identity_mismatches_fail_even_when_commits_still_match(self) -> None:
        mismatched_fields: tuple[tuple[str, Any], ...] = (
            ("seed_value", self.expected["seed_value"] + 1),
            ("input_width_bits", 32),
            ("checkpoint_min_bytes", self.expected["checkpoint_min_bytes"] * 2),
            ("target_bytes", self.expected["target_bytes"] * 2),
            ("test_parameters", ["stdin64", "-tlmin", "2M", "-tlmax", "4G", "-te", "1"]),
        )
        for field, value in mismatched_fields:
            with self.subTest(field=field):
                actual: dict[str, Any] = dict(self.actual)
                actual[field] = value
                result: dict[str, Any] = self._summarize(actual=actual)
                self.assertEqual(result["status"], "environment_error")
                self.assertIn(field, result["projects"][0]["reason"])

    def test_identity_mismatch_precedes_numeric_evidence_conversion(self) -> None:
        actual: dict[str, Any] = dict(self.actual)
        actual["randx_commit"] = "unexpected-commit"
        actual["test_count"] = {}

        result: dict[str, Any] = self._summarize(actual=actual)
        project: dict[str, Any] = result["projects"][0]

        self.assertEqual(project["status"], "environment_error")
        self.assertIn("randx_commit", project["reason"])
        self.assertNotIn("test_count", project["reason"])

    def test_required_identity_field_absence_is_data_mismatch(self) -> None:
        actual: dict[str, Any] = dict(self.actual)
        del actual["seed_value"]
        result: dict[str, Any] = self._summarize(actual=actual)
        self.assertEqual(result["status"], "environment_error")
        self.assertIn("seed_value", result["projects"][0]["reason"])

    def test_missing_cancelled_and_incomplete_projects_are_not_passes(self) -> None:
        missing: dict[str, Any] = self._summarize(actual=None, matrix_result="failure")
        self.assertEqual(missing["status"], "environment_error")
        self.assertTrue(missing["projects"][0]["missing_report"])

        cancelled: dict[str, Any] = self._summarize(actual=None, matrix_result="cancelled")
        self.assertEqual(cancelled["status"], "inconclusive")

        short_result: dict[str, Any] = dict(self.actual)
        short_result["reported_tested_bytes"] = self.expected["target_bytes"] // 2
        short: dict[str, Any] = self._summarize(actual=short_result)
        self.assertEqual(short["status"], "inconclusive")

        running_result: dict[str, Any] = dict(self.actual)
        running_result["phase"] = "running"
        running: dict[str, Any] = self._summarize(actual=running_result, matrix_result="cancelled")
        self.assertEqual(running["status"], "inconclusive")

    def test_statistical_failure_remains_distinct_from_execution_failure(self) -> None:
        failed_result: dict[str, Any] = dict(self.actual)
        failed_result["status"] = "statistical_failure"
        failed_result["statistical_status"] = "failure"
        failed: dict[str, Any] = self._summarize(actual=failed_result)
        self.assertEqual(failed["status"], "statistical_failure")

        environment_result: dict[str, Any] = dict(self.actual)
        environment_result["status"] = "environment_error"
        environment_result["execution_status"] = "failed"
        environment: dict[str, Any] = self._summarize(actual=environment_result)
        self.assertEqual(environment["status"], "environment_error")

    def test_empty_plan_corrupt_report_and_plan_failure_are_environment_errors(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root: Path = Path(temporary_directory)
            plan_path: Path = root / "empty-plan.json"
            results_dir: Path = root / "results"
            results_dir.mkdir()
            plan_path.write_text(json.dumps({"items": []}), encoding="utf-8")
            self.assertEqual(summarize(plan_path, results_dir)["status"], "environment_error")

            plan_path.write_text(json.dumps({"items": [self.expected]}), encoding="utf-8")
            (results_dir / "broken.json").write_text("{broken", encoding="utf-8")
            corrupted: dict[str, Any] = summarize(plan_path, results_dir)
            self.assertEqual(corrupted["status"], "environment_error")
            self.assertTrue(any("无法读取" in error for error in corrupted["errors"]))
            (results_dir / "broken.json").unlink()
            failed_plan: dict[str, Any] = summarize(plan_path, results_dir, plan_result="failure")
            self.assertEqual(failed_plan["status"], "environment_error")

    def test_non_utf8_report_records_error_and_preserves_other_reports(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root: Path = Path(temporary_directory)
            plan_path: Path = root / "plan.json"
            results_dir: Path = root / "results"
            results_dir.mkdir()
            plan_path.write_text(json.dumps({"items": [self.expected]}), encoding="utf-8")
            (results_dir / "sfc64.json").write_bytes(json.dumps([self.actual]).encode("utf-8"))
            (results_dir / "broken.json").write_bytes(b"\xff")

            result: dict[str, Any] = summarize(plan_path, results_dir)

        self.assertEqual(result["status"], "environment_error")
        self.assertEqual(result["actual_count"], 1)
        self.assertEqual(result["projects"][0]["status"], "pass")
        self.assertTrue(any("broken.json" in error and "无法读取" in error for error in result["errors"]))

    def test_cli_preserves_valid_projects_and_all_outputs_for_numeric_report_errors(self) -> None:
        numeric_fields: tuple[str, ...] = (
            "reported_tested_bytes",
            "test_count",
            "run_suspicious_count",
        )
        other_expected: dict[str, Any] = dict(self.expected)
        other_expected["engine"] = "xoshiro256"

        for field in numeric_fields:
            with self.subTest(field=field), tempfile.TemporaryDirectory() as temporary_directory:
                root: Path = Path(temporary_directory)
                results_dir: Path = root / "results"
                results_dir.mkdir()
                plan_path: Path = root / "plan.json"
                plan_path.write_text(
                    json.dumps({"items": [self.expected, other_expected]}), encoding="utf-8"
                )

                valid_report: dict[str, Any] = dict(self.actual)
                invalid_report: dict[str, Any] = dict(self.actual)
                invalid_report["engine"] = "xoshiro256"
                invalid_report["log_file"] = "logs/xoshiro256.log"
                invalid_report["suspicious_markers"] = [
                    {**marker, "log_file": "logs/xoshiro256.log"}
                    for marker in self.actual["suspicious_markers"]
                ]
                invalid_report[field] = "not-an-integer"
                (results_dir / "sfc64.json").write_text(json.dumps([valid_report]), encoding="utf-8")
                (results_dir / "xoshiro256.json").write_text(
                    json.dumps([invalid_report]), encoding="utf-8"
                )

                output_json: Path = root / "summary.json"
                github_summary: Path = root / "github-summary.md"
                github_output: Path = root / "github-output.txt"
                standard_output: io.StringIO = io.StringIO()
                with contextlib.redirect_stdout(standard_output):
                    exit_code: int = main(
                        [
                            "--plan",
                            str(plan_path),
                            "--results-dir",
                            str(results_dir),
                            "--output-json",
                            str(output_json),
                            "--github-summary",
                            str(github_summary),
                            "--github-output",
                            str(github_output),
                        ]
                    )

                self.assertEqual(exit_code, 2)
                self.assertTrue(output_json.is_file())
                self.assertTrue(github_summary.is_file())
                self.assertTrue(github_output.is_file())
                summary: dict[str, Any] = json.loads(output_json.read_text(encoding="utf-8"))
                self.assertEqual(summary["status"], "environment_error")
                self.assertEqual(summary["actual_count"], 2)
                self.assertEqual(summary["projects"][0]["status"], "pass")
                invalid_project: dict[str, Any] = summary["projects"][1]
                self.assertEqual(invalid_project["status"], "environment_error")
                self.assertIn(field, invalid_project["reason"])
                self.assertIn("logs/xoshiro256.log", invalid_project["evidence"])
                self.assertIn("xoshiro256.json", invalid_project["evidence"][-1])
                self.assertIn(field, github_summary.read_text(encoding="utf-8"))
                self.assertEqual(github_output.read_text(encoding="utf-8"), "status=environment_error\n")
                self.assertIn("总体状态：`environment_error`", standard_output.getvalue())

    def test_numeric_conversion_errors_identify_fields_and_handle_overflow(self) -> None:
        invalid_values: tuple[tuple[str, Any], ...] = (
            ("reported_tested_bytes", None),
            ("test_count", {}),
            ("run_suspicious_count", float("inf")),
        )
        for field, value in invalid_values:
            with self.subTest(field=field, value=value):
                actual: dict[str, Any] = dict(self.actual)
                actual[field] = value
                result: dict[str, Any] = self._summarize(actual=actual)
                project: dict[str, Any] = result["projects"][0]
                self.assertEqual(project["status"], "environment_error")
                self.assertIn(field, project["reason"])
                self.assertIn("logs/sfc64.log", project["evidence"])

    def test_numeric_report_error_does_not_mask_another_statistical_failure(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            root: Path = Path(temporary_directory)
            results_dir: Path = root / "results"
            results_dir.mkdir()
            plan_path: Path = root / "plan.json"
            other_expected: dict[str, Any] = dict(self.expected)
            other_expected["engine"] = "xoshiro256"
            plan_path.write_text(
                json.dumps({"items": [self.expected, other_expected]}), encoding="utf-8"
            )

            invalid_report: dict[str, Any] = dict(self.actual)
            invalid_report["test_count"] = None
            statistical_failure: dict[str, Any] = dict(self.actual)
            statistical_failure["engine"] = "xoshiro256"
            statistical_failure["status"] = "statistical_failure"
            statistical_failure["statistical_status"] = "failure"
            statistical_failure["run_suspicious_count"] = {}
            (results_dir / "sfc64.json").write_text(json.dumps([invalid_report]), encoding="utf-8")
            (results_dir / "xoshiro256.json").write_text(
                json.dumps([statistical_failure]), encoding="utf-8"
            )

            result: dict[str, Any] = summarize(plan_path, results_dir)

        self.assertEqual(result["status"], "statistical_failure")
        self.assertEqual(result["projects"][0]["status"], "environment_error")
        self.assertIn("test_count", result["projects"][0]["reason"])
        self.assertEqual(result["projects"][1]["status"], "statistical_failure")
        self.assertIn("run_suspicious_count", result["projects"][1]["reason"])

    def test_frozen_plan_rejects_engine_seed_strategy_mismatch(self) -> None:
        with tempfile.TemporaryDirectory() as temporary_directory:
            plan_path: Path = Path(temporary_directory) / "plan.json"
            invalid_expected: dict[str, Any] = dict(self.expected)
            invalid_expected["seed_strategy"] = "os_entropy"
            invalid_expected["seed_value"] = None
            plan_path.write_text(json.dumps({"items": [invalid_expected]}), encoding="utf-8")

            with self.assertRaisesRegex(ValueError, "只支持 seed_strategy=fixed"):
                read_plan(plan_path)


if __name__ == "__main__":
    unittest.main()
