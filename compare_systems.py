import argparse
import csv
import json
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

from improved_verifier import verify_state


EXPECTED_FILES = {
    "technical_goals": "technical_goals.txt",
    "bom_and_pinmap": "hardware.json",
    "source_code": "firmware.cpp",
    "final_state": "final_state.json",
}


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def load_json(path: Path) -> tuple[dict[str, Any] | None, str | None]:
    try:
        return json.loads(read_text(path)), None
    except FileNotFoundError:
        return None, f"missing file: {path}"
    except json.JSONDecodeError as exc:
        return None, f"invalid JSON: {exc}"


def estimate_tokens(text: str) -> int:
    return int(round(len(text) / 4))


def has_value(value: Any) -> bool:
    if value is None:
        return False
    if isinstance(value, str):
        return bool(value.strip())
    if isinstance(value, (dict, list)):
        return bool(value)
    return True


def pct(value: float | None) -> str:
    if value is None:
        return "N/A"
    return f"{value * 100:.1f}%"


def num(value: Any) -> str:
    if value is None:
        return "N/A"
    if isinstance(value, float):
        return f"{value:.2f}"
    return str(value)


def bar(value: float | None, width: int = 24, higher_is_better: bool = True) -> str:
    if value is None:
        return "N/A"
    bounded = max(0.0, min(1.0, value))
    fill = int(round(bounded * width))
    if not higher_is_better:
        fill = width - fill
    return "#" * fill + "-" * (width - fill)


def completeness(project_dir: Path) -> tuple[float, list[str], str]:
    missing = []
    combined = []

    for field, filename in EXPECTED_FILES.items():
        path = project_dir / filename
        if not path.exists() or not has_value(read_text(path)):
            missing.append(field)
            continue
        combined.append(read_text(path))

        if filename.endswith(".json"):
            data, error = load_json(path)
            if error or not has_value(data):
                missing.append(field)

    present = len(EXPECTED_FILES) - len(set(missing))
    return round(present / len(EXPECTED_FILES), 4), sorted(set(missing)), "\n".join(combined)


def build_state_from_project(project_dir: Path) -> dict[str, Any]:
    final_state, error = load_json(project_dir / "final_state.json")
    if final_state and not error:
        return final_state

    hardware, _ = load_json(project_dir / "hardware.json")
    return {
        "current_agent": "unknown",
        "content": "",
        "shared_blackboard": {
            "technical_goals": read_text(project_dir / "technical_goals.txt") if (project_dir / "technical_goals.txt").exists() else None,
            "bom_and_pinmap": hardware,
            "source_code": read_text(project_dir / "firmware.cpp") if (project_dir / "firmware.cpp").exists() else None,
            "security_status": None,
        },
        "iteration_count": None,
        "assigned_to": "unknown",
    }


def evaluate_project(system_name: str, project_dir: Path, runtime_seconds: float | None = None) -> dict[str, Any]:
    score, missing, combined_output = completeness(project_dir)
    state = build_state_from_project(project_dir)
    verification = verify_state(state, "pre_master")
    blackboard = state.get("shared_blackboard", {})

    final_agent = state.get("assigned_to") or state.get("current_agent")
    completed = final_agent == "system" or state.get("current_agent") == "master_auditor" and "FINAL_APPROVAL" in str(state.get("content", ""))
    security_pass = blackboard.get("security_status") == "PASS"
    verifier_pass = verification["verification_status"] == "PASS"
    success = score == 1.0 and completed and security_pass and verifier_pass

    improvement_metrics, _ = load_json(project_dir / "improvement_metrics.json")
    prompt_tokens = None
    response_tokens = None
    feedback_loops = None
    verifier_runs = None
    llm_calls = None

    if improvement_metrics:
        prompt_tokens = improvement_metrics.get("estimated_prompt_tokens")
        response_tokens = improvement_metrics.get("estimated_response_tokens")
        feedback_loops = improvement_metrics.get("feedback_loops")
        verifier_runs = improvement_metrics.get("verifier_runs")
        llm_calls = improvement_metrics.get("llm_calls")

    output_tokens = estimate_tokens(combined_output)
    estimated_cost_tokens = (prompt_tokens or 0) + (response_tokens or 0)
    if estimated_cost_tokens == 0:
        estimated_cost_tokens = output_tokens

    consistency_score = 0.0
    consistency_score += 0.35 if score == 1.0 else 0.35 * score
    consistency_score += 0.25 if completed else 0.0
    consistency_score += 0.20 if security_pass else 0.0
    consistency_score += 0.20 if verifier_pass else 0.0
    consistency_score = round(consistency_score, 4)

    accuracy_score = round((score * 0.55) + (0.30 if verifier_pass else 0.0) + (0.15 if security_pass else 0.0), 4)
    failure_rate = 0.0 if success else 1.0

    user_satisfaction = round(
        (accuracy_score * 0.45)
        + (consistency_score * 0.35)
        + ((1.0 - failure_rate) * 0.20),
        4,
    )

    return {
        "system": system_name,
        "source": str(project_dir),
        "accuracy": accuracy_score,
        "consistency": consistency_score,
        "latency_seconds": runtime_seconds,
        "estimated_cost_tokens": estimated_cost_tokens,
        "output_tokens": output_tokens,
        "prompt_tokens": prompt_tokens,
        "response_tokens": response_tokens,
        "failure_rate": failure_rate,
        "user_satisfaction_proxy": user_satisfaction,
        "success": success,
        "completeness": score,
        "missing_fields": missing,
        "completed": completed,
        "security_pass": security_pass,
        "verifier_pass": verifier_pass,
        "verifier_issues": verification["issues"],
        "feedback_loops": feedback_loops,
        "verifier_runs": verifier_runs,
        "llm_calls": llm_calls,
    }


def run_pipeline(command: list[str]) -> tuple[float, int]:
    started = time.perf_counter()
    completed = subprocess.run(
        command,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    elapsed = round(time.perf_counter() - started, 4)
    if completed.stdout:
        print(completed.stdout[-1500:])
    if completed.stderr:
        print(completed.stderr[-1500:], file=sys.stderr)
    return elapsed, completed.returncode


def render_markdown(rows: list[dict[str, Any]]) -> str:
    lines = [
        "# Original vs Improved System Comparison",
        "",
        "## Summary Table",
        "",
        "| System | Accuracy | Consistency | Latency (s) | Cost Tokens | Failure Rate | User Satisfaction Proxy | Success |",
        "|---|---:|---:|---:|---:|---:|---:|---:|",
    ]

    for row in rows:
        lines.append(
            "| {system} | {accuracy} | {consistency} | {latency} | {tokens} | {failure} | {satisfaction} | {success} |".format(
                system=row["system"],
                accuracy=pct(row["accuracy"]),
                consistency=pct(row["consistency"]),
                latency=num(row["latency_seconds"]),
                tokens=num(row["estimated_cost_tokens"]),
                failure=pct(row["failure_rate"]),
                satisfaction=pct(row["user_satisfaction_proxy"]),
                success="Yes" if row["success"] else "No",
            )
        )

    lines.extend(
        [
            "",
            "## Supporting Metrics",
            "",
            "| System | Completeness | Completed | Security PASS | Verifier PASS | LLM Calls | Verifier Runs | Feedback Loops | Missing Fields |",
            "|---|---:|---:|---:|---:|---:|---:|---:|---|",
        ]
    )

    for row in rows:
        lines.append(
            "| {system} | {complete} | {completed} | {security} | {verifier} | {llm_calls} | {verifier_runs} | {feedback} | {missing} |".format(
                system=row["system"],
                complete=pct(row["completeness"]),
                completed="Yes" if row["completed"] else "No",
                security="Yes" if row["security_pass"] else "No",
                verifier="Yes" if row["verifier_pass"] else "No",
                llm_calls=num(row["llm_calls"]),
                verifier_runs=num(row["verifier_runs"]),
                feedback=num(row["feedback_loops"]),
                missing=", ".join(row["missing_fields"]) if row["missing_fields"] else "-",
            )
        )

    lines.extend(["", "## Graphs", ""])
    for metric, title, better in [
        ("accuracy", "Accuracy", True),
        ("consistency", "Consistency", True),
        ("failure_rate", "Failure Rate", False),
        ("user_satisfaction_proxy", "User Satisfaction Proxy", True),
    ]:
        lines.append(f"### {title}")
        lines.append("")
        for row in rows:
            lines.append(f"- {row['system']}: `{bar(row[metric], higher_is_better=better)}` {pct(row[metric])}")
        lines.append("")

    max_tokens = max((row["estimated_cost_tokens"] for row in rows if row["estimated_cost_tokens"] is not None), default=0)
    if max_tokens:
        lines.append("### Estimated Cost Tokens")
        lines.append("")
        for row in rows:
            normalized = row["estimated_cost_tokens"] / max_tokens if max_tokens else None
            lines.append(f"- {row['system']}: `{bar(normalized)}` {num(row['estimated_cost_tokens'])}")
        lines.append("")

    max_latency = max((row["latency_seconds"] for row in rows if row["latency_seconds"] is not None), default=None)
    if max_latency:
        lines.append("### Latency")
        lines.append("")
        for row in rows:
            normalized = row["latency_seconds"] / max_latency if row["latency_seconds"] is not None else None
            lines.append(f"- {row['system']}: `{bar(normalized)}` {num(row['latency_seconds'])}s")
        lines.append("")

    lines.extend(
        [
            "## Interpretation",
            "",
            "- Accuracy is a proxy based on artifact completeness, deterministic verifier result, and security status.",
            "- Consistency measures whether the system reached a coherent final state, preserved required artifacts, passed security, and passed deterministic checks.",
            "- Cost is estimated from prompt and response tokens when improved metrics exist; otherwise it uses observable output tokens.",
            "- User satisfaction is a proxy because no real user survey is collected; it combines accuracy, consistency, and failure rate.",
            "",
        ]
    )

    for row in rows:
        if row["verifier_issues"]:
            lines.append(f"### {row['system']} Verifier Issues")
            lines.append("")
            for issue in row["verifier_issues"]:
                lines.append(f"- `{issue['type']}` ({issue['severity']}): {issue['message']}")
            lines.append("")

    return "\n".join(lines)


def write_outputs(rows: list[dict[str, Any]], output: Path) -> None:
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(rows, indent=2), encoding="utf-8")

    csv_path = output.with_suffix(".csv")
    with csv_path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(
            f,
            fieldnames=[
                "system",
                "source",
                "accuracy",
                "consistency",
                "latency_seconds",
                "estimated_cost_tokens",
                "failure_rate",
                "user_satisfaction_proxy",
                "success",
                "completeness",
                "completed",
                "security_pass",
                "verifier_pass",
                "llm_calls",
                "verifier_runs",
                "feedback_loops",
            ],
        )
        writer.writeheader()
        for row in rows:
            writer.writerow({key: row.get(key) for key in writer.fieldnames})

    output.with_suffix(".md").write_text(render_markdown(rows), encoding="utf-8")


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Compare original and improved multi-agent systems.")
    parser.add_argument("--original-project", default="projects/Basic_Wall_Thermometer")
    parser.add_argument("--improved-project", default="projects_improved/Basic_Wall_Thermometer")
    parser.add_argument("--output", default="metrics_report/system_comparison.json")
    parser.add_argument("--run-original", action="store_true", help="Run python main.py before evaluating original output.")
    parser.add_argument("--run-improved", action="store_true", help="Run python improved_main.py before evaluating improved output.")
    return parser


def main() -> int:
    args = build_parser().parse_args()

    original_runtime = None
    improved_runtime = None

    if args.run_original:
        original_runtime, original_code = run_pipeline([sys.executable, "main.py"])
        if original_code != 0:
            print(f"Original system exited with code {original_code}", file=sys.stderr)

    if args.run_improved:
        improved_runtime, improved_code = run_pipeline([sys.executable, "improved_main.py"])
        if improved_code != 0:
            print(f"Improved system exited with code {improved_code}", file=sys.stderr)

    rows = [
        evaluate_project("Original System", Path(args.original_project), original_runtime),
        evaluate_project("Improved System", Path(args.improved_project), improved_runtime),
    ]

    output = Path(args.output)
    write_outputs(rows, output)
    print(render_markdown(rows))
    print(f"Reports written to {output}, {output.with_suffix('.csv')}, and {output.with_suffix('.md')}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
