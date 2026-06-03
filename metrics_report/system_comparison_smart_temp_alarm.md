# Original vs Improved System Comparison

## Summary Table

| System | Accuracy | Consistency | Latency (s) | Cost Tokens | Failure Rate | User Satisfaction Proxy | Success |
|---|---:|---:|---:|---:|---:|---:|---:|
| Original System | 100.0% | 100.0% | N/A | 4470 | 0.0% | 100.0% | Yes |
| Improved System | 100.0% | 100.0% | N/A | 18922 | 0.0% | 100.0% | Yes |

## Supporting Metrics

| System | Completeness | Completed | Security PASS | Verifier PASS | LLM Calls | Verifier Runs | Feedback Loops | Missing Fields |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| Original System | 100.0% | Yes | Yes | Yes | N/A | N/A | N/A | - |
| Improved System | 100.0% | Yes | Yes | Yes | 5 | 5 | 0 | - |

## Graphs

### Accuracy

- Original System: `########################` 100.0%
- Improved System: `########################` 100.0%

### Consistency

- Original System: `########################` 100.0%
- Improved System: `########################` 100.0%

### Failure Rate

- Original System: `########################` 0.0%
- Improved System: `########################` 0.0%

### User Satisfaction Proxy

- Original System: `########################` 100.0%
- Improved System: `########################` 100.0%

### Estimated Cost Tokens

- Original System: `######------------------` 4470
- Improved System: `########################` 18922

## Interpretation

- Accuracy is a proxy based on artifact completeness, deterministic verifier result, and security status.
- Consistency measures whether the system reached a coherent final state, preserved required artifacts, passed security, and passed deterministic checks.
- Cost is estimated from prompt and response tokens when improved metrics exist; otherwise it uses observable output tokens.
- User satisfaction is a proxy because no real user survey is collected; it combines accuracy, consistency, and failure rate.
