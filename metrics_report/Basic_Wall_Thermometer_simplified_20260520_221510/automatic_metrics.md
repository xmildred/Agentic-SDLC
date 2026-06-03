# Automatic Metrics Report

This report compares the single-agent baseline and the multi-agent IoT Orchestrator using automatically measurable metrics.

## Summary Table

| System | Success | Completeness | Present / Expected | Missing Fields | Iterations | Response Time | Estimated Output Tokens |
|---|---:|---:|---:|---|---:|---:|---:|
| single_agent | Yes | 100.0% | 5/5 | - | 1 | 29.39 | 2447 |
| multi_agent_simplified | Yes | 100.0% | 4/4 | - | 1 | 65.01 | 4450 |

## Quick Comparison

- Highest completeness: single_agent (1.0)
- Lowest estimated output tokens: single_agent (2447)
- Lowest response time: single_agent (29.3858)

## System Details

### single_agent

- Source: `workspace\Projects\single_agent_output.json`
- Success: Yes
- Failure reason: Not measured
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: 29.39
- Estimated output tokens: 2447
- Stdout file: `metrics_report\Basic_Wall_Thermometer_simplified_20260520_221510\terminal\single_agent_stdout.txt`
- Stderr file: `metrics_report\Basic_Wall_Thermometer_simplified_20260520_221510\terminal\single_agent_stderr.txt`

### multi_agent_simplified

- Source: `projects\Basic_Wall_Thermometer`
- Success: Yes
- Failure reason: Not measured
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: 65.01
- Estimated output tokens: 4450
- Security status: PASS
- Pipeline variant: simplified
- Stdout file: `metrics_report\Basic_Wall_Thermometer_simplified_20260520_221510\terminal\multi_agent_simplified_stdout.txt`
- Stderr file: `metrics_report\Basic_Wall_Thermometer_simplified_20260520_221510\terminal\multi_agent_simplified_stderr.txt`

## Terminal Output

### single_agent

#### stdout

Full log: `metrics_report\Basic_Wall_Thermometer_simplified_20260520_221510\terminal\single_agent_stdout.txt`

```text
Running Single-Agent Baseline...
Calling LLM...
Saving JSON output to workspace\Projects\single_agent_output.json...
Saving readable Markdown output to workspace\Projects\single_agent_output.md...
Done!
```

#### stderr

Full log: `metrics_report\Basic_Wall_Thermometer_simplified_20260520_221510\terminal\single_agent_stderr.txt`

```text
C:\Users\korku\Downloads\agentic_sdlc2 (2)\agentic_sdlc2\agentic_sdlc2\agentic_sdlc\core\llm.py:4: FutureWarning: 

All support for the `google.generativeai` package has ended. It will no longer be receiving 
updates or bug fixes. Please switch to the `google.genai` package as soon as possible.
See README for more details:

https://github.com/google-gemini/deprecated-generative-ai-python/blob/main/README.md

  import google.generativeai as genai
```

### multi_agent_simplified

#### stdout

Full log: `metrics_report\Basic_Wall_Thermometer_simplified_20260520_221510\terminal\multi_agent_simplified_stdout.txt`

```text
lf is functionally correct based on a common address. This is not a firmware bug. 
   - **Status: No Critical Firmware Bugs Detected**

**6. Cross-component Consistency:**
   - **Technical Goals vs. Implementation:** All goals (AC power, temperature sensor, 60-second reading, LCD display, no power optimization, simplicity) are met and reflected in the `source_code` and `bom_and_pinmap`. 
   - **BOM/Pinmap vs. Source Code:** The components listed in the BOM (ESP32, DS18B20, LCD with I2C, pull-up resistor, power supply) are all utilized and configured correctly in the `source_code` according to the `pin_map`. GPIO 4 for DS18B20 and default I2C pins for LCD are consistent. 
   - **Component Interactions:** The libraries and logic correctly interface the ESP32 with the DS18B20 and I2C LCD. 
   - **Status: Consistent**

All aspects have been thoroughly reviewed and found to be balanced and consistent with the requirements. The system appears robust for its defined purpose. 

FINAL_APPROVAL
```

#### stderr

Full log: `metrics_report\Basic_Wall_Thermometer_simplified_20260520_221510\terminal\multi_agent_simplified_stderr.txt`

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
- The multi-agent pipeline persists `final_state.json`; if it is missing, the final decision could not be measured from saved files.
