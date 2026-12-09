# phase52-optional-size independent FAST measurements

Base: `c4157bf0154dc5c7127f8c545b0ce560dc309e4f`.

| Candidate | HW3 Flash B | HW3 RAM B | HW5 Flash B | HW5 RAM B | HW3 guard | HW5 guard | Status |
| --- | ---: | ---: | ---: | ---: | --- | --- | --- |
| p52-flash-id-common | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-flash-menu-file | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-flash-menu-blank | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-flash-menu-elapsed | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-flash-id-read8 | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-flash-erase-poll | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-flash-word-blank | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-flash-word-verify | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-flash-word-read | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-gbs-read-bank | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-gbs-verify-bank | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-gbs-blank-bank | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-sfm-map-program | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-nesmaker-unlock | 0 | 0 | 0 | 0 | ok | ok | ok |
| p52-n64-accessory-verify-file | 2 | 0 | 4 | 0 | ok | ok | ok |

## Independent optional-feature measurements

| Candidate | Profile | Board | Flash B | RAM B | Guard |
| --- | --- | --- | ---: | ---: | --- |
| p52-flash-id-common | extra-FLASH16-FLASH8-GBX | HW3 | -116 | 0 | ok |
| p52-flash-id-common | extra-FLASH16-FLASH8-GBX | HW5 | -110 | 0 | ok |
| p52-flash-id-common | extra-FLASH8-GBX | HW3 | 30 | 0 | ok |
| p52-flash-id-common | extra-FLASH8-GBX | HW5 | 40 | 0 | ok |
| p52-flash-menu-file | extra-FLASH16-FLASH8-GBX | HW3 | -70 | 0 | ok |
| p52-flash-menu-file | extra-FLASH16-FLASH8-GBX | HW5 | -70 | 0 | ok |
| p52-flash-menu-file | extra-FLASH8-GBX | HW3 | 4 | 0 | ok |
| p52-flash-menu-file | extra-FLASH8-GBX | HW5 | 4 | 0 | ok |
| p52-flash-menu-blank | extra-FLASH16-FLASH8-GBX | HW3 | -62 | 0 | ok |
| p52-flash-menu-blank | extra-FLASH16-FLASH8-GBX | HW5 | -62 | 0 | ok |
| p52-flash-menu-blank | extra-FLASH8-GBX | HW3 | 4 | 0 | ok |
| p52-flash-menu-blank | extra-FLASH8-GBX | HW5 | 4 | 0 | ok |
| p52-flash-menu-elapsed | extra-FLASH16-FLASH8-GBX | HW3 | -182 | 0 | ok |
| p52-flash-menu-elapsed | extra-FLASH16-FLASH8-GBX | HW5 | -222 | 0 | ok |
| p52-flash-menu-elapsed | extra-FLASH8-GBX | HW3 | 4 | 0 | ok |
| p52-flash-menu-elapsed | extra-FLASH8-GBX | HW5 | 4 | 0 | ok |
| p52-flash-id-read8 | extra-FLASH8-GBX | HW3 | -56 | 0 | ok |
| p52-flash-id-read8 | extra-FLASH8-GBX | HW5 | -54 | 0 | ok |
| p52-flash-erase-poll | extra-FLASH-FLASH8-GBX-SNES | HW3 | -26 | 0 | ok |
| p52-flash-erase-poll | extra-FLASH-FLASH8-GBX-SNES | HW5 | -26 | 0 | ok |
| p52-flash-erase-poll | extra-FLASH8-GBX | HW3 | -26 | 0 | ok |
| p52-flash-erase-poll | extra-FLASH8-GBX | HW5 | -26 | 0 | ok |
| p52-flash-word-blank | extra-FLASH16-FLASH8-GBX | HW3 | -24 | 0 | ok |
| p52-flash-word-blank | extra-FLASH16-FLASH8-GBX | HW5 | -24 | 0 | ok |
| p52-flash-word-verify | extra-FLASH16-FLASH8-GBX | HW3 | -130 | 0 | ok |
| p52-flash-word-verify | extra-FLASH16-FLASH8-GBX | HW5 | -132 | 0 | ok |
| p52-flash-word-read | extra-FLASH16-FLASH8-GBX | HW3 | 4 | 0 | ok |
| p52-flash-word-read | extra-FLASH16-FLASH8-GBX | HW5 | -14 | 0 | ok |
| p52-gbs-read-bank | extra-FLASH-GBX | HW3 | -18 | 0 | ok |
| p52-gbs-read-bank | extra-FLASH-GBX | HW5 | -18 | 0 | ok |
| p52-gbs-verify-bank | extra-FLASH-GBX | HW3 | 68 | 0 | ok |
| p52-gbs-verify-bank | extra-FLASH-GBX | HW5 | 68 | 0 | ok |
| p52-gbs-blank-bank | extra-FLASH-GBX | HW3 | 60 | 0 | ok |
| p52-gbs-blank-bank | extra-FLASH-GBX | HW5 | 60 | 0 | ok |
| p52-sfm-map-program | extra-FLASH-GBX-SFM-SNES | HW3 | -52 | 0 | ok |
| p52-sfm-map-program | extra-FLASH-GBX-SFM-SNES | HW5 | -48 | 0 | ok |
| p52-nesmaker-unlock | extra-FLASH-GBX-NES | HW3 | -24 | 0 | ok |
| p52-nesmaker-unlock | extra-FLASH-GBX-NES | HW5 | -24 | 0 | ok |
| p52-n64-accessory-verify-file | extra-FLASH-GBX-N64 | HW3 | -8 | 0 | ok |
| p52-n64-accessory-verify-file | extra-FLASH-GBX-N64 | HW5 | -8 | 0 | ok |
