# 第104回 ファームウェア軽量化

基準は `0b022b521ad9b2a6556906ad5c8b8ecb0e6fd048`。HW3 / FLASH OFF、Portable V15.5、AVR GCC 15.2.0。基準のFlashは199,540 B、静的RAMは6,059 B。

[独立8候補の計測と台帳登録](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46331571358) は成功。静的RAMは全件6,059 B。

| 候補 | 独立Flash差分 | 判定 | 採用コミット |
| --- | ---: | --- | --- |
| size-strings-shared | −140 B | 採用 | 35a2c65 |
| menu-labels-shared | −96 B | 採用 | b04017e |
| standalone-mode-names | −82 B | 採用 | 17b3541 |
| select-rom-size-shared | −80 B | 採用 | 92c201f |
| standalone-titles-shared | −54 B | 採用 | f8ce536 |
| size-labels-shared | −44 B | 採用 | 3bc5dcd |
| md-eeprom-reset-merge | 0 B | 不採用 | |
| pc-menu-list-print | +44 B | 不採用 | |

合成ファーム確定コミットは `3bc5dcd8332feefda28e97a89b3ad05eae3edd17`。ローカル合成ビルドの実測はFlash **199,038 B（−502 B）**、静的RAM **6,059 B（±0 B）**。累積の各中間段階は未計測。

N64.inoとSharedFlashText.hの適用競合は、両候補の変更を維持して解消した。変更対象13ファイルは実機書き込み版とSHA-256一致。公開Config.hは基準と同一。

HW3実機で文字化けなし、GBA吸い出し成功とユーザーが確認。CRC32・DB照合の詳細、他機種の吸い出し、全メニューの表示は未確認。書き込み後の読み戻しベリファイは省略した。
