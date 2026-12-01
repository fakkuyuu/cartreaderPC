# Round 117 RAM tradeoff remeasurement

Baseline 0ccbad5de983ff2cf5c286db6275bb3f27b2d9d9. HW3 FLASH OFF: Flash 193982 B, static RAM 5327 B.

Three changes from run 46569563446/1 increased Flash and reduced static RAM. Remeasure their unchanged diffs on the accepted round 117 baseline as independent candidates. Automatic integration is disabled.

| Candidate | Original commit | Retest commit |
|---|---|---|
| r117-md-sonic-existing-prefix | 2bd61d88c5585a072199e21d8ffc4af550e81497 | dd4ecd997323b54d1c60be617bda27a5b7269dff |
| r117-auto-name-table | a958ad92f0f2181fba0a9e506a68ad8aab6240be | 0dfbf9524051c368863b1b385263f703a75d749f |
| r117-browser-empty-fixed-copy | 02a4100703aa77d8d3419c5db89a89a7476f70a4 | c99126a3ae997b7c246c8226023a593d90485b9b |

## Manual adoption after retest

The user approved the MD Sonic lock-on identification and the empty-folder label after the independent remeasurements in [Actions run 46575225518](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46575225518). The standalone target-name table remains measured only.

| Adopted candidate | Independent Flash delta | Independent static RAM delta | Commit |
|---|---:|---:|---|
| MD Sonic lock-on identification | +20 B | -44 B | 5605221dcf6f9b71b6b3d7593067dddde04cc8ae |
| Empty-folder label | +4 B | -14 B | c536bbac54b3bc09bf14a9c7639816689d5ab935 |

Combined HW3 FLASH OFF build (Portable V15.5, AVR GCC 15.2.0): 194002 B Flash (+20 B), 5271 B static RAM (-56 B). Hardware validation pending.
