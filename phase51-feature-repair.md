# Phase 51 optional feature build compatibility repair

Base repair: `7b922ad61e7843c7d8960f110ce539a1b0824740`.

- Shared Flash CFI classifier, size state, Write label and file-opening helpers are available with ENABLE_FLASH or ENABLE_FLASH8; the standalone programmer remains gated by ENABLE_FLASH8.
- GB Smart uses the FASTCRC stream argument when configured and keeps its existing checksum path.
- The repaired normal HW3/HW5 baseline must reproduce both the existing size and HEX hash before measuring optional profiles.
- Additional profiles are compiled once in the baseline job; a baseline failure prevents spawning a dozen doomed jobs. Measured candidates reuse those validated profiles.
- All twelve previously inactive patches are replayed independently on the repaired base; their size effects exclude the compatibility repair.
- Actual hardware validation is not claimed.
