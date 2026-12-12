# round101-rebased-cumulative-integration-3 automatic integration

Run: 46276090646/1. Dry run: False. Hardware validation pending.

Baseline: 199822 B / RAM 6059 B. Final: 199720 B / RAM 6059 B. Flash delta: -102 B. RAM delta: 0 B.

| Candidate | Independent Flash delta | Independent RAM delta | Cumulative Flash delta | Cumulative RAM delta | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| r101-core-rgb-channel-table-rebased2 | -46 | 0 | -46 | 0 | adopted | Neither resource increased and at least one decreased |
| r101-gb-write-bus-prefix-rebased2 | -2 | 0 | -2 | 0 | adopted | Neither resource increased and at least one decreased |
| r101-core-pc-led-name-table-fix-rebased2 | -54 | 0 | -54 | 0 | adopted | Neither resource increased and at least one decreased |

Pending conflicts: 0. Not rejected; resolve against the final accepted firmware and submit as new reviewed independent candidates.
