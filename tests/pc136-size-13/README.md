# PC136 HW3 size round 13

Use experiment/pc136-size-13-integrated at 7ad2fe0150b89c5be8eba27608f6c1509cebb370 as the next firmware baseline. The documentation commit has the same firmware tree. Round 11 was 2e51adca3a4a4f4420d80e9fedf9895ee2926caa. The rejected round 12 bundle was excluded.

[Final measurements and trace tests](https://github.com/fakkuyuu/cartreaderPC/actions/runs/49772042518) · [CI](https://github.com/fakkuyuu/cartreaderPC/actions/runs/49772042538) · [Machine-readable results](results.json)

| HW3 profile | ENABLE_FLASH | Flash before | Flash after | Delta | Static RAM before | Static RAM after | Delta |
|---|---|---:|---:|---:|---:|---:|---:|
| standard6 | off | 190636 | 189152 | -1484 | 4874 | 4846 | -28 |
| standard6 | on | 218834 | 217476 | -1358 | 5164 | 5042 | -122 |
| fast14 | off | 221472 | 219894 | -1578 | 5069 | 5023 | -46 |
| fast14 | on | 255326 | 253766 | -1560 | 5372 | 5218 | -154 |

Sizes are bytes from linked AVR ELFs. The old fast14/on image exceeded the Mega IDE limit. The new image fits by 186 B. Its link map ends at 0x3DF46 exclusive, above the local HW3 conservative reference 0x3C000. No hardware upload or timing test was performed. Do not infer USB bootloader compatibility from an IDE pass.

## Selection and scope

- [GB Memory only](https://github.com/fakkuyuu/cartreaderPC/actions/runs/49769588668) at a6f11da9 saved 18 B with ENABLE_FLASH in both profiles. Both disabled images matched round 11 byte for byte.
- [Independent matrix](https://github.com/fakkuyuu/cartreaderPC/actions/runs/49770710745) on top of a6f11da9 measured 255308 B baseline, 255112 B for shared SD directory dispatch alone, 254018 B for compact formatting alone and 253814 B combined on fast14/on. The builds completed. The initial trace harness lacked the new N64 dependency. The MD harness needed the existing hex helper too. Both were corrected for the final run.
- The integrated firmware also shares folder length checks and rejects overlong selected paths. It skips truncated GB save candidates. The formatter covers the fixed formats used here, including padded numbers and embedded NULs for WS. Other modules can still pull in libc formatting.
- General changes intentionally affect both feature states. Each final profile must shrink without static RAM growth, pass the IDE limit and match the protected instructions. In fast14 the on-minus-off feature cost rose by 18 B, even though the full enabled image shrank by 1560 B.
- All historical traces through round 11, 256 GB Memory unlock commands, 2048 page traces, 394566 formatter comparisons plus an in-place append and 33792 SD path calls passed. The linked check compares 24 PC functions, one prefetch helper and 12 or 18 SD kernels per profile. It resolves reviewed code and data references against ELF symbols, including romRetry2M callbacks. No differences remained in the protected set.
- HW3, verbose profile off, PC136 Portable AVR GCC 15.2 with external SPI. fast14 adds NGP, MSX, PCE, SFM, SV, ST, VBOY and WS. FLASH8 and FLASH16 remain off. The published Config.h and companion PC136 tool are unchanged.
