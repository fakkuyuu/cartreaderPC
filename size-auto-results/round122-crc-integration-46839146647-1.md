# round122-crc-integration automatic integration

Run: 46839146647/1. Dry run: False. Hardware validation pending.

Baseline: 192882 B / RAM 5098 B. Final: 191788 B / RAM 5098 B. Flash delta: -1094 B. RAM delta: 0 B.

| Candidate | Independent Flash delta | Independent RAM delta | Cumulative Flash delta | Cumulative RAM delta | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| r122-integrate-crc16 | -750 | 0 | -750 | 0 | adopted | Neither resource increased and at least one decreased |
| r122-integrate-crc32 | -348 | 0 | -344 | 0 | adopted | Neither resource increased and at least one decreased |

Pending conflicts: 0. Not rejected; resolve against the final accepted firmware and submit as new reviewed independent candidates.
