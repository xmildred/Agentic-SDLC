# Automatic Metrics Report

This report compares the single-agent baseline and the multi-agent IoT Orchestrator using automatically measurable metrics.

## Summary Table

| System | Success | Completeness | Present / Expected | Missing Fields | Iterations | Response Time | Estimated Output Tokens |
|---|---:|---:|---:|---|---:|---:|---:|
| single_agent | Yes | 100.0% | 5/5 | - | 1 | Not measured | 2511 |
| multi_agent | Yes | 100.0% | 4/4 | - | 1 | 115.11 | 4856 |

## Quick Comparison

- Highest completeness: single_agent (1.0)
- Lowest estimated output tokens: single_agent (2511)
- Lowest response time: multi_agent (115.1078)

## System Details

### single_agent

- Source: `workspace\Projects\single_agent_output.json`
- Success: Yes
- Failure reason: Not measured
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: Not measured
- Estimated output tokens: 2511

### multi_agent

- Source: `projects\USB_Plant_Monitor`
- Success: Yes
- Failure reason: Not measured
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: 115.11
- Estimated output tokens: 4856
- Security status: PASS
- Stdout file: `metrics_report\USB_Plant_Monitor_20260520_214150\terminal\multi_agent_stdout.txt`
- Stderr file: `metrics_report\USB_Plant_Monitor_20260520_214150\terminal\multi_agent_stderr.txt`

## Terminal Output

### single_agent

#### stdout

Not captured.

#### stderr

Not captured.

### multi_agent

#### stdout

Full log: `metrics_report\USB_Plant_Monitor_20260520_214150\terminal\multi_agent_stdout.txt`

```text
 for the inherent security due to simplicity and lack of external interfaces. This finding is confirmed.
- **Bugs:** The `source_code` has been reviewed for logical errors and adherence to `technical_goals`. The ADC initialization and reading process is correctly implemented, LED control logic precisely follows the threshold comparison, and the delay mechanism meets the desired measurement frequency. The direct register manipulation is accurate and consistent with AVR microcontroller programming best practices. No logical bugs or implementation flaws were identified.
All logical constraints balance, and the firmware is functionally sound.

**Failure Handling Check:**
- The `iteration_count` is 0, therefore, the 'Engineering Deadlock Report' condition is not met.

**Final Conclusion:**
All physical and logical constraints are balanced, and the security posture is confirmed as 'PASS'. The system is fully compliant with all specified requirements and ready for deployment.

FINAL_APPROVAL
```

#### stderr

Full log: `metrics_report\USB_Plant_Monitor_20260520_214150\terminal\multi_agent_stderr.txt`

```text
C:\Users\korku\Downloads\agentic_sdlc2 (2)\agentic_sdlc2\agentic_sdlc2\agentic_sdlc\core\llm.py:4: FutureWarning: 

All support for the `google.generativeai` package has ended. It will no longer be receiving 
updates or bug fixes. Please switch to the `google.genai` package as soon as possible.
See README for more details:

https://github.com/google-gemini/deprecated-generative-ai-python/blob/main/README.md

  import google.generativeai as genai
```

## Notes

- `Completeness` is computed from required output fields/files that are present and non-empty.
- `Estimated output tokens` uses a simple approximation: character count divided by 4.
- `Response time` is only available when the evaluator is run with `--run-single` and/or `--run-multi`.
- The current multi-agent pipeline does not persist the final master auditor state by default, so `final_decision` may appear as a missing measurement unless `final_state.json` is saved or the pipeline is run through the evaluator.
