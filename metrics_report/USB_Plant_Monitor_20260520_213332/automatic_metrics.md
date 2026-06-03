# Automatic Metrics Report

This report compares the single-agent baseline and the multi-agent IoT Orchestrator using automatically measurable metrics.

## Summary Table

| System | Success | Completeness | Present / Expected | Missing Fields | Iterations | Response Time | Estimated Output Tokens |
|---|---:|---:|---:|---|---:|---:|---:|
| single_agent | Yes | 100.0% | 5/5 | - | 1 | 26.70 | 2511 |
| multi_agent | Yes | 75.0% | 3/4 | final_decision | 0 | 122.32 | 1929 |

## Quick Comparison

- Highest completeness: single_agent (1.0)
- Lowest estimated output tokens: multi_agent (1929)
- Lowest response time: single_agent (26.6995)

## System Details

### single_agent

- Source: `workspace\Projects\single_agent_output.json`
- Success: Yes
- Failure reason: Not measured
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: 26.70
- Estimated output tokens: 2511
- Stdout file: `metrics_report\USB_Plant_Monitor_20260520_213332\terminal\single_agent_stdout.txt`
- Stderr file: `metrics_report\USB_Plant_Monitor_20260520_213332\terminal\single_agent_stderr.txt`

### multi_agent

- Source: `projects\USB_Plant_Monitor`
- Success: Yes
- Failure reason: Not measured
- Completeness: 75.0%
- Missing fields: final_decision
- Iteration count: 0
- Response time: 122.32
- Estimated output tokens: 1929
- Measurement warnings: final_decision is not saved by the current multi-agent pipeline; use --run-multi or save final_state.json to measure it directly
- Stdout file: `metrics_report\USB_Plant_Monitor_20260520_213332\terminal\multi_agent_stdout.txt`
- Stderr file: `metrics_report\USB_Plant_Monitor_20260520_213332\terminal\multi_agent_stderr.txt`

## Terminal Output

### single_agent

#### stdout

Full log: `metrics_report\USB_Plant_Monitor_20260520_213332\terminal\single_agent_stdout.txt`

```text
Running Single-Agent Baseline...
Calling LLM...
Saving JSON output to workspace\Projects\single_agent_output.json...
Saving readable Markdown output to workspace\Projects\single_agent_output.md...
Done!
```

#### stderr

Full log: `metrics_report\USB_Plant_Monitor_20260520_213332\terminal\single_agent_stderr.txt`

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

Full log: `metrics_report\USB_Plant_Monitor_20260520_213332\terminal\multi_agent_stdout.txt`

```text
e ADC\n    // Set ADC reference to AVCC with external capacitor at AREF pin\n    // (See ATmega328P datasheet, REFS0 bit for AVCC with external cap at AREF)\n    ADMUX = (1 << REFS0); \n\n    // Enable ADC (ADEN), Set Prescaler to 128 (ADPS2, ADPS1, ADPS0 for 16MHz/128 = 125kHz)\n    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);\n}\n\nuint16_t readADC(uint8_t channel) {\n    // Select ADC channel (MUX bits in ADMUX register)\n    // Clear lower 4 bits (MUX3:0), then set channel\n    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F);\n\n    // Start single conversion\n    ADCSRA |= (1 << ADSC);\n\n    // Wait for conversion to complete\n    while (ADCSRA & (1 << ADSC));\n\n    // Read ADC value (ADCL must be read first, then ADCH, or use ADCW for 16-bit access)\n    return ADCW; // ADCW is a 16-bit register that combines ADCL and ADCH\n}\n",
    "security_status": "PASS"
  },
  "iteration_count": 0,
  "assigned_to": "system"
}
Failed to get valid state from agent. Exiting.
```

#### stderr

Full log: `metrics_report\USB_Plant_Monitor_20260520_213332\terminal\multi_agent_stderr.txt`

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
