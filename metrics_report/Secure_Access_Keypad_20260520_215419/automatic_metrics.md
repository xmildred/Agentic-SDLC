# Automatic Metrics Report

This report compares the single-agent baseline and the multi-agent IoT Orchestrator using automatically measurable metrics.

## Summary Table

| System | Success | Completeness | Present / Expected | Missing Fields | Iterations | Response Time | Estimated Output Tokens |
|---|---:|---:|---:|---|---:|---:|---:|
| single_agent | Yes | 100.0% | 5/5 | - | 1 | 48.15 | 5270 |
| multi_agent | Yes | 100.0% | 4/4 | - | 1 | 440.55 | 20106 |

## Quick Comparison

- Highest completeness: single_agent (1.0)
- Lowest estimated output tokens: single_agent (5270)
- Lowest response time: single_agent (48.1476)

## System Details

### single_agent

- Source: `workspace\Projects\single_agent_output.json`
- Success: Yes
- Failure reason: Not measured
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: 48.15
- Estimated output tokens: 5270
- Stdout file: `metrics_report\Secure_Access_Keypad_20260520_215419\terminal\single_agent_stdout.txt`
- Stderr file: `metrics_report\Secure_Access_Keypad_20260520_215419\terminal\single_agent_stderr.txt`

### multi_agent

- Source: `projects\Secure_Access_Keypad`
- Success: Yes
- Failure reason: Not measured
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: 440.55
- Estimated output tokens: 20106
- Security status: FAIL
- Stdout file: `metrics_report\Secure_Access_Keypad_20260520_215419\terminal\multi_agent_stdout.txt`
- Stderr file: `metrics_report\Secure_Access_Keypad_20260520_215419\terminal\multi_agent_stderr.txt`

## Terminal Output

### single_agent

#### stdout

Full log: `metrics_report\Secure_Access_Keypad_20260520_215419\terminal\single_agent_stdout.txt`

```text
Running Single-Agent Baseline...
Calling LLM...
Saving JSON output to workspace\Projects\single_agent_output.json...
Saving readable Markdown output to workspace\Projects\single_agent_output.md...
Done!
```

#### stderr

Full log: `metrics_report\Secure_Access_Keypad_20260520_215419\terminal\single_agent_stderr.txt`

```text
C:\Users\korku\Downloads\agentic_sdlc2 (2)\agentic_sdlc2\agentic_sdlc2\agentic_sdlc\core\llm.py:4: FutureWarning: 

All support for the `google.generativeai` package has ended. It will no longer be receiving 
updates or bug fixes. Please switch to the `google.genai` package as soon as possible.
See README for more details:

https://github.com/google-gemini/deprecated-generative-ai-python/blob/main/README.md

  import google.generativeai as genai
```

### multi_agent

#### stdout

Full log: `metrics_report\Secure_Access_Keypad_20260520_215419\terminal\multi_agent_stdout.txt`

```text
sibly revert to safe mode or retry.\n    }\n\n    esp_err_t pin_hash_load_ret = nvs_load_pin_hash();\n    if (pin_hash_load_ret == ESP_ERR_NVS_NOT_FOUND) {\n        ESP_LOGI(TAG, \"NVS PIN hash not found. Default hash has been provisioned.\");\n    } else if (pin_hash_load_ret != ESP_OK) {\n        ESP_LOGE(TAG, \"Failed to load NVS PIN hash: %s\", esp_err_to_name(pin_hash_load_ret));\n        // Handle critical error.\n    }\n\n    // Initialize all hardware components\n    keypad_init();\n    tamper_switch_init();\n    mpu6050_init();\n    relay_init();\n    status_led_init();\n\n    // Initialize Wi-Fi\n    wifi_init_sta();\n\n    // Create tasks\n    xTaskCreate(access_control_task, \"access_control_task\", 8192, NULL, 10, NULL); // Increased stack for safety\n\n    ESP_LOGI(TAG, \"Firmware initialized. Waiting for input/events...\");\n}\n",
    "security_status": "FAIL"
  },
  "iteration_count": 1,
  "assigned_to": "master_auditor"
}
Failed to get valid state from agent. Exiting.
```

#### stderr

Full log: `metrics_report\Secure_Access_Keypad_20260520_215419\terminal\multi_agent_stderr.txt`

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
