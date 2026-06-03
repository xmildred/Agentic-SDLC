import json
import os
import re
from pathlib import Path
from typing import Any

from core.blackboard import Blackboard
from core.llm import call_llm
from core.utils import clean_json_response
from improved_verifier import verify_state


print("=== Improved Antigravity IoT Engineering Orchestrator ===")

OUTPUT_ROOT = Path(os.getenv("IMPROVED_PROJECT_PATH", "projects_improved"))
MAX_VERIFIER_RETRIES = int(os.getenv("MAX_VERIFIER_RETRIES", "3"))


AGENT_CONTEXT_KEYS = {
    "requirements_strategist": ("technical_goals", "security_status"),
    "hardware_architect": ("technical_goals", "bom_and_pinmap", "security_status"),
    "firmware_engineer": ("technical_goals", "bom_and_pinmap", "source_code", "security_status"),
    "security_auditor": ("technical_goals", "bom_and_pinmap", "source_code", "security_status"),
    "master_auditor": ("technical_goals", "bom_and_pinmap", "source_code", "security_status"),
}


VERIFY_AFTER_AGENT = {
    "requirements_strategist": "after_requirements",
    "hardware_architect": "after_hardware",
    "firmware_engineer": "after_firmware",
    "security_auditor": "after_security",
}


def estimate_tokens(text: str) -> int:
    return int(round(len(text) / 4))


def sanitize_project_name(project_name: str) -> str:
    project_name = project_name.strip()
    while project_name.lower().startswith("project_name:"):
        project_name = project_name.split(":", 1)[1].strip()
    project_name = re.sub(r'[<>:"/\\|?*]+', "_", project_name)
    project_name = re.sub(r"\s+", "_", project_name).strip("._ ")
    return project_name or "Default_Project"


def read_input_file(path: str = "input.txt") -> tuple[str, str]:
    project_name = "Default_Project"
    user_input = "Battery powered smart security camera"

    if not os.path.exists(path):
        return project_name, user_input

    with open(path, "r", encoding="utf-8") as f:
        lines = f.readlines()

    wish_parts = []
    for line in lines:
        if line.startswith("project_name:"):
            project_name = sanitize_project_name(line.split("project_name:", 1)[1].strip())
        elif line.startswith("customer_wish:"):
            wish_parts.append(line.split("customer_wish:", 1)[1].strip())
        elif wish_parts:
            wish_parts.append(line.strip())

    if wish_parts:
        user_input = "\n".join(wish_parts).strip()

    return sanitize_project_name(project_name), user_input


def build_agent_state(agent_name: str, full_state: dict[str, Any]) -> dict[str, Any]:
    blackboard = full_state.get("shared_blackboard", {})
    allowed_keys = AGENT_CONTEXT_KEYS.get(agent_name, tuple(blackboard.keys()))
    filtered_blackboard = {key: blackboard.get(key) for key in allowed_keys}

    state = {
        "current_agent": full_state.get("current_agent"),
        "content": full_state.get("content"),
        "shared_blackboard": filtered_blackboard,
        "iteration_count": full_state.get("iteration_count", 0),
        "assigned_to": agent_name,
    }

    if full_state.get("verification_feedback"):
        state["verification_feedback"] = full_state["verification_feedback"]

    return state


def merge_agent_state(previous_state: dict[str, Any], agent_state: dict[str, Any]) -> dict[str, Any]:
    merged_blackboard = dict(previous_state.get("shared_blackboard", {}))
    merged_blackboard.update(agent_state.get("shared_blackboard", {}) or {})

    merged_state = dict(previous_state)
    merged_state.update(agent_state)
    merged_state["shared_blackboard"] = merged_blackboard
    return merged_state


def run_agent(agent_name: str, full_state: dict[str, Any], metrics: dict[str, Any]) -> dict[str, Any] | None:
    print(f"\n--- Running Improved Agent: {agent_name} ---")

    try:
        with open(f"prompts/{agent_name}.txt", "r", encoding="utf-8") as f:
            template = f.read()
    except FileNotFoundError:
        print(f"Error: Prompt for {agent_name} not found.")
        return None

    agent_state = build_agent_state(agent_name, full_state)
    state_text = json.dumps(agent_state, indent=2)
    prompt = template.replace("{state}", state_text)

    metrics["llm_calls"] += 1
    metrics["estimated_prompt_tokens"] += estimate_tokens(prompt)
    metrics["agent_prompt_tokens"][agent_name] = metrics["agent_prompt_tokens"].get(agent_name, 0) + estimate_tokens(prompt)

    result = call_llm(prompt)
    metrics["estimated_response_tokens"] += estimate_tokens(result)

    try:
        parsed_json = clean_json_response(result)
    except Exception as exc:
        print(f"Error parsing JSON from {agent_name}: {exc}")
        print(f"Raw output: {result}")
        return None

    return merge_agent_state(full_state, parsed_json)


def save_project_files(project_name: str, state: dict[str, Any], metrics: dict[str, Any]) -> None:
    project_dir = OUTPUT_ROOT / project_name
    project_dir.mkdir(parents=True, exist_ok=True)

    blackboard = state.get("shared_blackboard", {})

    goals = blackboard.get("technical_goals")
    if goals:
        (project_dir / "technical_goals.txt").write_text(str(goals), encoding="utf-8")

    bom = blackboard.get("bom_and_pinmap")
    if bom:
        hardware_path = project_dir / "hardware.json"
        if isinstance(bom, (dict, list)):
            hardware_path.write_text(json.dumps(bom, indent=2), encoding="utf-8")
        else:
            hardware_path.write_text(str(bom), encoding="utf-8")

    code = blackboard.get("source_code")
    if code:
        (project_dir / "firmware.cpp").write_text(str(code), encoding="utf-8")

    (project_dir / "final_state.json").write_text(json.dumps(state, indent=2), encoding="utf-8")
    (project_dir / "improvement_metrics.json").write_text(json.dumps(metrics, indent=2), encoding="utf-8")

    if state.get("verification_feedback"):
        (project_dir / "verification_report.json").write_text(
            json.dumps(state["verification_feedback"], indent=2),
            encoding="utf-8",
        )


def apply_verifier_feedback(state: dict[str, Any], stage: str) -> tuple[dict[str, Any], str | None]:
    verification = verify_state(state, stage)
    state["verification_feedback"] = verification

    if verification["verification_status"] == "PASS":
        return state, None

    target_agent = verification["target_agent"]
    if not target_agent:
        return state, None

    issue_summary = "; ".join(issue["message"] for issue in verification["issues"] if issue["severity"] == "ERROR")
    state["content"] = f"Deterministic verifier failed at {stage}: {issue_summary}"
    state["assigned_to"] = target_agent
    return state, target_agent


def main() -> int:
    bb = Blackboard()
    project_name, user_input = read_input_file()

    metrics = {
        "system": "improved_multi_agent",
        "llm_calls": 0,
        "estimated_prompt_tokens": 0,
        "estimated_response_tokens": 0,
        "agent_prompt_tokens": {},
        "verifier_runs": 0,
        "feedback_loops": 0,
        "selective_context": True,
        "output_root": str(OUTPUT_ROOT),
    }

    print(f"Project Name: {project_name}")
    print(f"Initial User Input:\n{user_input}\n")
    print(f"Improved outputs will be saved to {OUTPUT_ROOT / project_name}\n")

    current_state = {
        "current_agent": "system",
        "content": user_input,
        "shared_blackboard": bb.dump(),
        "iteration_count": 0,
        "assigned_to": "requirements_strategist",
        "verification_feedback": None,
    }

    current_agent = "requirements_strategist"
    verifier_retry_count = 0

    while True:
        if current_agent in {"user", "system"}:
            current_state["assigned_to"] = current_agent
            save_project_files(project_name, current_state, metrics)
            if current_agent == "system":
                print(f"\nIMPROVED PIPELINE COMPLETED SUCCESSFULLY! Files saved to {OUTPUT_ROOT / project_name}/")
                print("Final Approval Content:", current_state.get("content"))
            else:
                print(f"\nIMPROVED PIPELINE REQUIRES USER INTERVENTION. Partial files saved to {OUTPUT_ROOT / project_name}/")
                print("Report:", current_state.get("content"))
            return 0

        new_state = run_agent(current_agent, current_state, metrics)
        if not new_state:
            current_state["assigned_to"] = "user"
            current_state["content"] = f"Agent {current_agent} failed to produce valid JSON."
            save_project_files(project_name, current_state, metrics)
            return 1

        current_state = new_state
        bb.update_from_json(current_state.get("shared_blackboard", {}))
        current_state["shared_blackboard"] = bb.dump()

        stage = VERIFY_AFTER_AGENT.get(current_state.get("current_agent"))
        if stage:
            metrics["verifier_runs"] += 1
            current_state, verifier_target = apply_verifier_feedback(current_state, stage)
            if verifier_target:
                metrics["feedback_loops"] += 1
                verifier_retry_count += 1
                print(f"[verifier] {stage} failed. Routing feedback to: {verifier_target}")
                save_project_files(project_name, current_state, metrics)
                if verifier_retry_count >= MAX_VERIFIER_RETRIES:
                    current_state["assigned_to"] = "user"
                    current_state["content"] = "Verifier retry limit reached. Human review required."
                    current_agent = "user"
                    continue
                current_agent = verifier_target
                continue
            verifier_retry_count = 0

        if current_state.get("current_agent") == "security_auditor":
            metrics["verifier_runs"] += 1
            current_state, verifier_target = apply_verifier_feedback(current_state, "pre_master")
            if verifier_target:
                metrics["feedback_loops"] += 1
                verifier_retry_count += 1
                print(f"[verifier] pre_master failed. Routing feedback to: {verifier_target}")
                save_project_files(project_name, current_state, metrics)
                if verifier_retry_count >= MAX_VERIFIER_RETRIES:
                    current_state["assigned_to"] = "user"
                    current_state["content"] = "Verifier retry limit reached. Human review required."
                    current_agent = "user"
                    continue
                current_agent = verifier_target
                continue
            verifier_retry_count = 0

        current_agent = current_state.get("assigned_to")
        current_state["assigned_to"] = current_agent

        if current_state.get("current_agent") == "master_auditor":
            current_state["iteration_count"] = current_state.get("iteration_count", 0) + 1
            print(f"\n--- Improved Iteration {current_state['iteration_count']} completed ---")

        save_project_files(project_name, current_state, metrics)
        print(f"[{current_state.get('current_agent')}] {current_state.get('content')}")
        print(f"Next assigned to: {current_agent}")


if __name__ == "__main__":
    raise SystemExit(main())
