# Automatic Metrics Report

This report compares the single-agent baseline and the multi-agent IoT Orchestrator using automatically measurable metrics.

## Summary Table

| System | Success | Completeness | Present / Expected | Missing Fields | Iterations | Response Time | Estimated Output Tokens |
|---|---:|---:|---:|---|---:|---:|---:|
| single_agent | Yes | 100.0% | 5/5 | - | 1 | Not measured | 1385 |
| multi_agent | Yes | 75.0% | 3/4 | final_decision | Not measured | Not measured | 2732 |

## Quick Comparison

- Highest completeness: single_agent (1.0)
- Lowest estimated output tokens: single_agent (1385)
- Lowest response time: Not enough data

## System Details

### single_agent

- Source: `workspace\Projects\single_agent_output.json`
- Success: Yes
- Failure reason: Not measured
- Completeness: 100.0%
- Missing fields: -
- Iteration count: 1
- Response time: Not measured
- Estimated output tokens: 1385

### multi_agent

- Source: `projects\Basic_Wall_Thermometer`
- Success: Yes
- Failure reason: Not measured
- Completeness: 75.0%
- Missing fields: final_decision
- Iteration count: Not measured
- Response time: Not measured
- Estimated output tokens: 2732
- Measurement warnings: final_decision is not saved by the current multi-agent pipeline; use --run-multi or save final_state.json to measure it directly

## Terminal Output

### single_agent

#### stdout

Not captured.

#### stderr

Not captured.

### multi_agent

#### stdout

Not captured.

#### stderr

Not captured.

## Notes

- `Completeness` is computed from required output fields/files that are present and non-empty.
- `Estimated output tokens` uses a simple approximation: character count divided by 4.
- `Response time` is only available when the evaluator is run with `--run-single` and/or `--run-multi`.
- The current multi-agent pipeline does not persist the final master auditor state by default, so `final_decision` may appear as a missing measurement unless `final_state.json` is saved or the pipeline is run through the evaluator.
