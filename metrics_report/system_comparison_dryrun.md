# Original vs Improved System Comparison

## Summary Table

| System | Accuracy | Consistency | Latency (s) | Cost Tokens | Failure Rate | User Satisfaction Proxy | Success |
|---|---:|---:|---:|---:|---:|---:|---:|
| Original System | 100.0% | 100.0% | N/A | 4450 | 0.0% | 100.0% | Yes |
| Improved System | 0.0% | 0.0% | N/A | 0 | 100.0% | 0.0% | No |

## Supporting Metrics

| System | Completeness | Completed | Security PASS | Verifier PASS | LLM Calls | Verifier Runs | Feedback Loops | Missing Fields |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| Original System | 100.0% | Yes | Yes | Yes | N/A | N/A | N/A | - |
| Improved System | 0.0% | No | No | No | N/A | N/A | N/A | bom_and_pinmap, final_state, source_code, technical_goals |

## Graphs

### Accuracy

- Original System: `########################` 100.0%
- Improved System: `------------------------` 0.0%

### Consistency

- Original System: `########################` 100.0%
- Improved System: `------------------------` 0.0%

### Failure Rate

- Original System: `########################` 0.0%
- Improved System: `------------------------` 100.0%

### User Satisfaction Proxy

- Original System: `########################` 100.0%
- Improved System: `------------------------` 0.0%

### Estimated Cost Tokens

- Original System: `########################` 4450
- Improved System: `------------------------` 0

## Interpretation

- Accuracy is a proxy based on artifact completeness, deterministic verifier result, and security status.
- Consistency measures whether the system reached a coherent final state, preserved required artifacts, passed security, and passed deterministic checks.
- Cost is estimated from prompt and response tokens when improved metrics exist; otherwise it uses observable output tokens.
- User satisfaction is a proxy because no real user survey is collected; it combines accuracy, consistency, and failure rate.

### Improved System Verifier Issues

- `MISSING_TECHNICAL_GOALS` (ERROR): technical_goals is empty.
- `MISSING_BOM_PINMAP` (ERROR): bom_and_pinmap is empty.
- `MISSING_SOURCE_CODE` (ERROR): source_code is empty.
- `INVALID_SECURITY_STATUS` (ERROR): security_status must be exactly PASS or FAIL.
