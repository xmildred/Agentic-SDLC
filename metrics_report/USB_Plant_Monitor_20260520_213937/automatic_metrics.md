# Automatic Metrics Report

This report compares the single-agent baseline and the multi-agent IoT Orchestrator using automatically measurable metrics.

## Summary Table

| System | Success | Completeness | Present / Expected | Missing Fields | Iterations | Response Time | Estimated Output Tokens |
|---|---:|---:|---:|---|---:|---:|---:|
| single_agent | Yes | 100.0% | 5/5 | - | 1 | Not measured | 2511 |
| multi_agent | No | 100.0% | 4/4 | - | 1 | 114.62 | 4279 |

## Quick Comparison

- Highest completeness: single_agent (1.0)
- Lowest estimated output tokens: single_agent (2511)
- Lowest response time: multi_agent (114.6164)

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
- Success: No
- Failure reason: C:\Users\korku\Downloads\agentic_sdlc2 (2)\agentic_sdlc2\agentic_sdlc2\agentic_sdlc\core\llm.py:4: FutureWarning: 

All support for the `google.generativeai` package has ended. It will no longer be receiving 
updates or bug fixes. Please switch to the `google.genai` package as soon as possible.
See README for more details:

https://github.com/google-gemini/deprecated-generative-ai-python/blob/main/README.md

  import google.generativeai as genai
Traceback (most recent call last):
  File "C:\Users\korku\Downloads\agentic_sdlc2 (2)\agentic_sdlc2\agentic_sdlc2\agentic_sdlc\main.py", line 132, in <module>
    main()
    ~~~~^^
  File "C:\Users\korku\Downloads\agentic_sdlc2 (2)\agentic_sdlc2\agentic_sdlc2\agentic_sdlc\main.py", line 101, in main
    print(f"\n\u2705 PIPELINE COMPLETED SUCCESSFULLY! Files saved to projects/{project_name}/")
    ~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
  File "C:\Users\korku\AppData\Local\Python\pythoncore-3.14-64\Lib\encodings\cp1254.py", line 19, in encode
    return codecs.charmap_encode(input,self.errors,encoding_table)[0]
           ~~~~~~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
UnicodeEncodeError: 'charmap' codec can't encode character '\u2705' in position 2: character maps to <undefined>
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: 114.62
- Estimated output tokens: 4279
- Security status: PASS
- Stdout file: `metrics_report\USB_Plant_Monitor_20260520_213937\terminal\multi_agent_stdout.txt`
- Stderr file: `metrics_report\USB_Plant_Monitor_20260520_213937\terminal\multi_agent_stderr.txt`

## Terminal Output

### single_agent

#### stdout

Not captured.

#### stderr

Not captured.

### multi_agent

#### stdout

Full log: `metrics_report\USB_Plant_Monitor_20260520_213937\terminal\multi_agent_stdout.txt`

```text
**Bugs:** The `source_code` is simple, direct, and implements the specified logic correctly. Pin assignments, ADC initialization, ADC reading, and LED control logic (`if-else` with bitwise operations) are standard and correctly applied for the ATtiny85. The `_delay_ms` function implements the required measurement interval. No logical bugs or programming errors were detected within the scope of the project's functionality.
*   **Conclusion:** No logical violations (security gaps or bugs) detected.

**3. Failure Handling (Graceful Exit) Check:**
*   The `iteration_count` is 0, which is well below the threshold of 3. Therefore, no 'Engineering Deadlock Report' is required at this stage.

**4. Final Approval:**
*   All physical constraints (memory, pins, power) are balanced.
*   All logical constraints (security, bugs) are balanced, with `security_status` being "PASS".

All conditions for final approval have been met. FINAL_APPROVAL.
Next assigned to: system

--- Iteration 1 completed ---
```

#### stderr

Full log: `metrics_report\USB_Plant_Monitor_20260520_213937\terminal\multi_agent_stderr.txt`

```text
ee README for more details:

https://github.com/google-gemini/deprecated-generative-ai-python/blob/main/README.md

  import google.generativeai as genai
Traceback (most recent call last):
  File "C:\Users\korku\Downloads\agentic_sdlc2 (2)\agentic_sdlc2\agentic_sdlc2\agentic_sdlc\main.py", line 132, in <module>
    main()
    ~~~~^^
  File "C:\Users\korku\Downloads\agentic_sdlc2 (2)\agentic_sdlc2\agentic_sdlc2\agentic_sdlc\main.py", line 101, in main
    print(f"\n\u2705 PIPELINE COMPLETED SUCCESSFULLY! Files saved to projects/{project_name}/")
    ~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
  File "C:\Users\korku\AppData\Local\Python\pythoncore-3.14-64\Lib\encodings\cp1254.py", line 19, in encode
    return codecs.charmap_encode(input,self.errors,encoding_table)[0]
           ~~~~~~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
UnicodeEncodeError: 'charmap' codec can't encode character '\u2705' in position 2: character maps to <undefined>
```

## Notes

- `Completeness` is computed from required output fields/files that are present and non-empty.
- `Estimated output tokens` uses a simple approximation: character count divided by 4.
- `Response time` is only available when the evaluator is run with `--run-single` and/or `--run-multi`.
- The current multi-agent pipeline does not persist the final master auditor state by default, so `final_decision` may appear as a missing measurement unless `final_state.json` is saved or the pipeline is run through the evaluator.
