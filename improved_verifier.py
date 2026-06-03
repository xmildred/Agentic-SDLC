import json
import re
from typing import Any


REQUIRED_BLACKBOARD_KEYS = (
    "technical_goals",
    "bom_and_pinmap",
    "source_code",
    "security_status",
)


def _has_value(value: Any) -> bool:
    if value is None:
        return False
    if isinstance(value, str):
        return bool(value.strip())
    if isinstance(value, (dict, list)):
        return bool(value)
    return True


def _as_text(value: Any) -> str:
    if isinstance(value, str):
        return value
    return json.dumps(value, indent=2, ensure_ascii=False)


def _collect_pin_tokens(text: str) -> set[str]:
    tokens = set()
    patterns = [
        r"\b(?:GPIO|IO|D|A|P[A-Z]|ADC)\s*[-_]?\s*\d+\b",
        r"\bP[A-Z]\d+\b",
        r"\bADC\d+\b",
    ]
    for pattern in patterns:
        for match in re.findall(pattern, text, flags=re.IGNORECASE):
            tokens.add(re.sub(r"\s+", "", match).upper())
    return tokens


def _issue(issue_type: str, target_agent: str, message: str, severity: str = "ERROR") -> dict[str, str]:
    return {
        "type": issue_type,
        "severity": severity,
        "target_agent": target_agent,
        "message": message,
    }


def verify_state(state: dict[str, Any], stage: str = "pre_master") -> dict[str, Any]:
    blackboard = state.get("shared_blackboard") or {}
    issues: list[dict[str, str]] = []

    for key in REQUIRED_BLACKBOARD_KEYS:
        if key not in blackboard:
            issues.append(_issue("MISSING_BLACKBOARD_KEY", "requirements_strategist", f"Missing shared_blackboard.{key}."))

    if stage in {"after_requirements", "pre_master"} and not _has_value(blackboard.get("technical_goals")):
        issues.append(_issue("MISSING_TECHNICAL_GOALS", "requirements_strategist", "technical_goals is empty."))

    if stage in {"after_hardware", "after_firmware", "after_security", "pre_master"}:
        bom = blackboard.get("bom_and_pinmap")
        if not _has_value(bom):
            issues.append(_issue("MISSING_BOM_PINMAP", "hardware_architect", "bom_and_pinmap is empty."))
        else:
            bom_text = _as_text(bom).lower()
            if "pin" not in bom_text and "gpio" not in bom_text and "adc" not in bom_text:
                issues.append(_issue("PINMAP_NOT_EXPLICIT", "hardware_architect", "bom_and_pinmap does not contain an explicit pin map."))
            if not any(word in bom_text for word in ("mcu", "microcontroller", "esp", "atmega", "stm32", "rp2040")):
                issues.append(_issue("MCU_NOT_EXPLICIT", "hardware_architect", "bom_and_pinmap does not clearly identify a microcontroller."))

    if stage in {"after_firmware", "after_security", "pre_master"}:
        code = blackboard.get("source_code")
        if not _has_value(code):
            issues.append(_issue("MISSING_SOURCE_CODE", "firmware_engineer", "source_code is empty."))
        else:
            code_text = _as_text(code)
            if len(code_text.strip()) < 200:
                issues.append(_issue("SOURCE_CODE_TOO_SHORT", "firmware_engineer", "source_code is too short to represent a complete firmware implementation."))
            if not any(marker in code_text for marker in ("setup(", "loop(", "main(", "app_main(")):
                issues.append(_issue("NO_FIRMWARE_ENTRYPOINT", "firmware_engineer", "source_code does not contain a recognizable firmware entry point."))

            bom_tokens = _collect_pin_tokens(_as_text(blackboard.get("bom_and_pinmap", "")))
            code_tokens = _collect_pin_tokens(code_text)
            suspicious_code_tokens = code_tokens - bom_tokens
            if bom_tokens and suspicious_code_tokens:
                sample = ", ".join(sorted(suspicious_code_tokens)[:8])
                issues.append(_issue(
                    "POSSIBLE_PIN_MISMATCH",
                    "firmware_engineer",
                    f"Firmware references pins not found in the pin map: {sample}.",
                    severity="WARNING",
                ))

    if stage in {"after_security", "pre_master"}:
        security_status = blackboard.get("security_status")
        if security_status not in {"PASS", "FAIL"}:
            issues.append(_issue("INVALID_SECURITY_STATUS", "security_auditor", "security_status must be exactly PASS or FAIL."))
        elif security_status == "FAIL":
            issues.append(_issue("SECURITY_FAILED", "firmware_engineer", "security_auditor marked the design as FAIL."))

    blocking = [item for item in issues if item["severity"] == "ERROR"]
    status = "PASS" if not blocking else "FAIL"
    target_agent = None
    if blocking:
        target_agent = blocking[0]["target_agent"]

    return {
        "verification_status": status,
        "stage": stage,
        "target_agent": target_agent,
        "issues": issues,
    }
