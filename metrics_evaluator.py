import argparse
import csv
import json
import re
import subprocess
import sys
import time
from pathlib import Path
from typing import Any


SINGLE_EXPECTED_FIELDS = [
    "technical_goals",
    "bom_and_pinmap",
    "source_code",
    "security_assessment",
    "cross_validation_notes",
]

MULTI_EXPECTED_FILES = {
    "technical_goals": "technical_goals.txt",
    "bom_and_pinmap": "hardware.json",
    "source_code": "firmware.cpp",
}


def is_valid_value(value: Any) -> bool:
    if value is None:
        return False
    if isinstance(value, str):
        return bool(value.strip())
    if isinstance(value, (list, dict)):
        return bool(value)
    return True


def estimate_tokens(text: str) -> int:
    return int(round(len(text) / 4))


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def load_json(path: Path) -> tuple[dict[str, Any] | None, str | None]:
    try:
        return json.loads(read_text(path)), None
    except FileNotFoundError:
        return None, f"missing file: {path}"
    except json.JSONDecodeError as exc:
        return None, f"invalid JSON: {exc}"


def completeness_score(present: int, expected: int) -> float:
    if expected == 0:
        return 0.0
    return round(present / expected, 4)


def evaluate_single_output(path: Path) -> dict[str, Any]:
    data, error = load_json(path)
    result: dict[str, Any] = {
        "system": "single_agent",
        "source": str(path),
        "success": False,
        "failure_reason": None,
        "completeness": 0.0,
        "present_fields": 0,
        "expected_fields": len(SINGLE_EXPECTED_FIELDS),
        "missing_fields": [],
        "iteration_count": 1,
        "response_time_seconds": None,
        "estimated_output_tokens": 0,
        "estimated_total_tokens": None,
    }

    if error:
        result["failure_reason"] = error
        return result

    assert data is not None
    missing = [field for field in SINGLE_EXPECTED_FIELDS if not is_valid_value(data.get(field))]
    present = len(SINGLE_EXPECTED_FIELDS) - len(missing)
    raw_output = read_text(path)

    result.update(
        {
            "success": len(missing) == 0 and "error" not in data,
            "failure_reason": "; ".join(missing) if missing else data.get("error"),
            "completeness": completeness_score(present, len(SINGLE_EXPECTED_FIELDS)),
            "present_fields": present,
            "missing_fields": missing,
            "estimated_output_tokens": estimate_tokens(raw_output),
        }
    )
    return result


def evaluate_multi_output(project_dir: Path) -> dict[str, Any]:
    result: dict[str, Any] = {
        "system": "multi_agent",
        "source": str(project_dir),
        "success": False,
        "failure_reason": None,
        "measurement_warnings": [],
        "completeness": 0.0,
        "present_fields": 0,
        "expected_fields": len(MULTI_EXPECTED_FILES) + 1,
        "missing_fields": [],
        "iteration_count": None,
        "response_time_seconds": None,
        "estimated_output_tokens": 0,
        "estimated_total_tokens": None,
    }

    missing: list[str] = []
    combined_output = []

    for field, filename in MULTI_EXPECTED_FILES.items():
        path = project_dir / filename
        if not path.exists() or not is_valid_value(read_text(path)):
            missing.append(field)
            continue

        if filename.endswith(".json"):
            data, error = load_json(path)
            if error or not is_valid_value(data):
                missing.append(field)
        combined_output.append(read_text(path))

    hardware_path = project_dir / "hardware.json"
    security_status = None
    hardware_data, _ = load_json(hardware_path)
    if isinstance(hardware_data, dict):
        security_status = hardware_data.get("security_status")

    # The current multi-agent implementation saves the shared blackboard split into
    # files, but not the final master auditor state. Treat security as present if a
    # final_state-style file exists or the project files contain a known status.
    final_state_path = project_dir / "final_state.json"
    if final_state_path.exists():
        final_state, error = load_json(final_state_path)
        if error:
            missing.append("final_decision")
        else:
            combined_output.append(read_text(final_state_path))
            security_status = (
                final_state.get("shared_blackboard", {}).get("security_status")
                if isinstance(final_state, dict)
                else security_status
            )
            result["iteration_count"] = final_state.get("iteration_count")
    else:
        missing.append("final_decision")

    present = result["expected_fields"] - len(missing)
    critical_missing = [m for m in missing if m != "final_decision"]
    measurement_warnings = []
    if "final_decision" in missing:
        measurement_warnings.append(
            "final_decision is not saved by the current multi-agent pipeline; "
            "use --run-multi or save final_state.json to measure it directly"
        )

    result.update(
        {
            "success": len(critical_missing) == 0,
            "failure_reason": "; ".join(critical_missing) if critical_missing else None,
            "measurement_warnings": measurement_warnings,
            "completeness": completeness_score(present, result["expected_fields"]),
            "present_fields": present,
            "missing_fields": missing,
            "estimated_output_tokens": estimate_tokens("\n".join(combined_output)),
            "security_status": security_status,
        }
    )
    return result


def parse_multi_stdout(stdout: str) -> dict[str, Any]:
    iteration_matches = re.findall(r"--- Iteration (\d+) completed ---", stdout)
    completed = "PIPELINE COMPLETED SUCCESSFULLY" in stdout
    deadlock = "ENGINEERING DEADLOCK" in stdout
    return {
        "iteration_count": int(iteration_matches[-1]) if iteration_matches else 0,
        "pipeline_completed": completed,
        "pipeline_deadlock": deadlock,
    }


def run_single(prompt: str) -> dict[str, Any]:
    started = time.perf_counter()
    code = (
        "from single_agent_baseline import run_single_agent; "
        f"run_single_agent({prompt!r})"
    )
    completed = subprocess.run(
        [sys.executable, "-c", code],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    elapsed = round(time.perf_counter() - started, 4)
    output_path = Path("workspace") / "Projects" / "single_agent_output.json"
    metrics = evaluate_single_output(output_path)
    metrics.update(
        {
            "response_time_seconds": elapsed,
            "process_returncode": completed.returncode,
            "stdout_tail": completed.stdout[-1000:],
            "stderr_tail": completed.stderr[-1000:],
        }
    )
    if completed.returncode != 0:
        metrics["success"] = False
        metrics["failure_reason"] = completed.stderr.strip() or "single-agent process failed"
    return metrics


def run_multi(project_name: str, customer_wish: str) -> dict[str, Any]:
    input_path = Path("input.txt")
    original_input = read_text(input_path) if input_path.exists() else None
    input_path.write_text(
        f"project_name: {project_name}\ncustomer_wish: {customer_wish}\n",
        encoding="utf-8",
    )

    started = time.perf_counter()
    try:
        completed = subprocess.run(
            [sys.executable, "main.py"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
    finally:
        if original_input is None:
            input_path.unlink(missing_ok=True)
        else:
            input_path.write_text(original_input, encoding="utf-8")

    elapsed = round(time.perf_counter() - started, 4)
    project_dir = Path("projects") / project_name
    metrics = evaluate_multi_output(project_dir)
    parsed_stdout = parse_multi_stdout(completed.stdout)
    metrics.update(
        {
            "response_time_seconds": elapsed,
            "iteration_count": parsed_stdout["iteration_count"],
            "pipeline_completed": parsed_stdout["pipeline_completed"],
            "pipeline_deadlock": parsed_stdout["pipeline_deadlock"],
            "process_returncode": completed.returncode,
            "stdout_tail": completed.stdout[-1000:],
            "stderr_tail": completed.stderr[-1000:],
        }
    )
    if completed.returncode != 0 or parsed_stdout["pipeline_deadlock"]:
        metrics["success"] = False
        metrics["failure_reason"] = completed.stderr.strip() or "multi-agent process failed or deadlocked"
    return metrics


def write_report(results: list[dict[str, Any]], output_path: Path) -> None:
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(json.dumps(results, indent=2), encoding="utf-8")

    csv_path = output_path.with_suffix(".csv")
    fieldnames = [
        "system",
        "source",
        "success",
        "failure_reason",
        "completeness",
        "present_fields",
        "expected_fields",
        "missing_fields",
        "iteration_count",
        "response_time_seconds",
        "estimated_output_tokens",
        "estimated_total_tokens",
    ]
    with csv_path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames, extrasaction="ignore")
        writer.writeheader()
        for row in results:
            normalized = dict(row)
            normalized["missing_fields"] = ",".join(row.get("missing_fields", []))
            writer.writerow(normalized)

    markdown_path = output_path.with_suffix(".md")
    markdown_path.write_text(render_markdown_report(results), encoding="utf-8")


def format_value(value: Any) -> str:
    if value is None or value == "":
        return "Not measured"
    if isinstance(value, bool):
        return "Yes" if value else "No"
    if isinstance(value, float):
        return f"{value:.2f}"
    if isinstance(value, list):
        return ", ".join(str(item) for item in value) if value else "-"
    return str(value)


def format_percent(value: Any) -> str:
    if not isinstance(value, (int, float)):
        return "Not measured"
    return f"{value * 100:.1f}%"


def best_by(results: list[dict[str, Any]], key: str, lower_is_better: bool = False) -> str:
    measured = [row for row in results if isinstance(row.get(key), (int, float))]
    if not measured:
        return "Not enough data"
    best = min(measured, key=lambda row: row[key]) if lower_is_better else max(measured, key=lambda row: row[key])
    return f"{best['system']} ({best[key]})"


def render_markdown_report(results: list[dict[str, Any]]) -> str:
    lines = [
        "# Automatic Metrics Report",
        "",
        "This report compares the single-agent baseline and the multi-agent IoT Orchestrator using automatically measurable metrics.",
        "",
        "## Summary Table",
        "",
        "| System | Success | Completeness | Present / Expected | Missing Fields | Iterations | Response Time | Estimated Output Tokens |",
        "|---|---:|---:|---:|---|---:|---:|---:|",
    ]

    for row in results:
        lines.append(
            "| {system} | {success} | {completeness} | {present}/{expected} | {missing} | {iterations} | {time} | {tokens} |".format(
                system=row["system"],
                success=format_value(row.get("success")),
                completeness=format_percent(row.get("completeness")),
                present=format_value(row.get("present_fields")),
                expected=format_value(row.get("expected_fields")),
                missing=format_value(row.get("missing_fields")),
                iterations=format_value(row.get("iteration_count")),
                time=format_value(row.get("response_time_seconds")),
                tokens=format_value(row.get("estimated_output_tokens")),
            )
        )

    lines.extend(
        [
            "",
            "## Quick Comparison",
            "",
            f"- Highest completeness: {best_by(results, 'completeness')}",
            f"- Lowest estimated output tokens: {best_by(results, 'estimated_output_tokens', lower_is_better=True)}",
            f"- Lowest response time: {best_by(results, 'response_time_seconds', lower_is_better=True)}",
            "",
            "## System Details",
            "",
        ]
    )

    for row in results:
        lines.extend(
            [
                f"### {row['system']}",
                "",
                f"- Source: `{row['source']}`",
                f"- Success: {format_value(row.get('success'))}",
                f"- Failure reason: {format_value(row.get('failure_reason'))}",
                f"- Completeness: {format_percent(row.get('completeness'))}",
                f"- Missing fields: {format_value(row.get('missing_fields'))}",
                f"- Iteration count: {format_value(row.get('iteration_count'))}",
                f"- Response time: {format_value(row.get('response_time_seconds'))}",
                f"- Estimated output tokens: {format_value(row.get('estimated_output_tokens'))}",
            ]
        )
        if row.get("security_status") is not None:
            lines.append(f"- Security status: {format_value(row.get('security_status'))}")
        if row.get("measurement_warnings"):
            lines.append(f"- Measurement warnings: {format_value(row.get('measurement_warnings'))}")
        lines.append("")

    lines.extend(
        [
            "## Notes",
            "",
            "- `Completeness` is computed from required output fields/files that are present and non-empty.",
            "- `Estimated output tokens` uses a simple approximation: character count divided by 4.",
            "- `Response time` is only available when the evaluator is run with `--run-single` and/or `--run-multi`.",
            "- The current multi-agent pipeline does not persist the final master auditor state by default, so `final_decision` may appear as a missing measurement unless `final_state.json` is saved or the pipeline is run through the evaluator.",
            "",
        ]
    )

    return "\n".join(lines)


def print_summary(results: list[dict[str, Any]]) -> None:
    print("\nAutomatic Metrics Summary")
    print("=" * 80)
    for row in results:
        print(f"System: {row['system']}")
        print(f"Source: {row['source']}")
        print(f"Success: {row['success']}")
        print(f"Completeness: {row['completeness']:.2%}")
        print(f"Missing fields: {row.get('missing_fields') or '-'}")
        print(f"Iteration count: {row.get('iteration_count')}")
        print(f"Response time: {row.get('response_time_seconds')}")
        print(f"Estimated output tokens: {row.get('estimated_output_tokens')}")
        print(f"Failure reason: {row.get('failure_reason') or '-'}")
        print(f"Measurement warnings: {row.get('measurement_warnings') or '-'}")
        print("-" * 80)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Evaluate automatic metrics for the IoT Orchestrator and single-agent baseline."
    )
    parser.add_argument(
        "--single-output",
        default="workspace/Projects/single_agent_output.json",
        help="Path to the single-agent JSON output.",
    )
    parser.add_argument(
        "--multi-project",
        default="projects/Door_Chime",
        help="Path to the multi-agent project output directory.",
    )
    parser.add_argument(
        "--output",
        default="metrics_report/automatic_metrics.json",
        help="Where to write JSON and CSV metric reports.",
    )
    parser.add_argument("--run-single", action="store_true", help="Run the single-agent baseline before evaluating.")
    parser.add_argument("--run-multi", action="store_true", help="Run the multi-agent orchestrator before evaluating.")
    parser.add_argument("--project-name", default="Door_Chime", help="Project name used with --run-multi.")
    parser.add_argument(
        "--customer-wish",
        default="A simple device with a magnetic door sensor and a buzzer. When the door opens, the buzzer sounds for 5 seconds.",
        help="Customer wish used when running either system.",
    )
    return parser


def main() -> int:
    args = build_parser().parse_args()
    results: list[dict[str, Any]] = []

    if args.run_single:
        single_prompt = f"project_name: {args.project_name} and customer_wish: {args.customer_wish}"
        results.append(run_single(single_prompt))
    else:
        results.append(evaluate_single_output(Path(args.single_output)))

    if args.run_multi:
        results.append(run_multi(args.project_name, args.customer_wish))
    else:
        results.append(evaluate_multi_output(Path(args.multi_project)))

    output_path = Path(args.output)
    write_report(results, output_path)
    print_summary(results)
    print(f"Reports written to {output_path} and {output_path.with_suffix('.csv')}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
