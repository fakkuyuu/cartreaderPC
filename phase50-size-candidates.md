# 第50段階の保護付きFAST候補

共通親は `89d2abe06e6a388d2bc88eebfcd5bc57e4ce3aa7`。第49段階の最終ELFはHW3が234,758 B / 5,144 B、HW5が220,402 B / 5,156 B。PCツールは第45段階のEXEを使用する。

| 候補 | 変更 | 独立コミット |
|---|---|---|
| p50-folder-counter-commit | ダンプ番号の加算とEEPROM書き戻しを共通化 | [`54d6a275dd1650154116ab003933f8841d8353a1`](https://github.com/fakkuyuu/cartreaderPC/commit/54d6a275dd1650154116ab003933f8841d8353a1) |
| p50-save-verification-dispatch | セーブ照合の成功・不一致件数の表示を共通化 | [`8ef793c8b59d9c524c5df3d6a730a957b99cbbea`](https://github.com/fakkuyuu/cartreaderPC/commit/8ef793c8b59d9c524c5df3d6a730a957b99cbbea) |
| p50-msx-size-announcement | MSXのROM/RAMサイズ選択通知を1か所に集約 | [`17113f78f2bf5165a0c6c6de7089f8c5394fc14b`](https://github.com/fakkuyuu/cartreaderPC/commit/17113f78f2bf5165a0c6c6de7089f8c5394fc14b) |
| p50-pak-address-crc-bits | N64パックのアドレスCRCを有効ビットだけで計算 | [`c05e87c302953639dfacbda88354aa23243cdab1`](https://github.com/fakkuyuu/cartreaderPC/commit/c05e87c302953639dfacbda88354aa23243cdab1) |
| p50-pak-block-error-total | N64パックの照合エラーを32バイト単位で合算 | [`826768f51bda16c3a831c328e1db02c17c41a74f`](https://github.com/fakkuyuu/cartreaderPC/commit/826768f51bda16c3a831c328e1db02c17c41a74f) |
| p50-snes-addon-checksum-hex | SFM・SVのヘッダーチェックサムを既存の固定桁HEXで表示 | [`3d9e2ef7917406bf1efb28b331d20690a1013234`](https://github.com/fakkuyuu/cartreaderPC/commit/3d9e2ef7917406bf1efb28b331d20690a1013234) |
| p50-sfm-single-game-code | SFM単体ゲームコードの連続4読み出しをループ化 | [`71a8f08e362ef9464d6a2bd8106cf9a78d135d27`](https://github.com/fakkuyuu/cartreaderPC/commit/71a8f08e362ef9464d6a2bd8106cf9a78d135d27) |
| p50-sfm-switch-settle | SFMゲーム切替後の200 ms待機を共通化 | [`23a269304a224fc001e157be57112b5994044b17`](https://github.com/fakkuyuu/cartreaderPC/commit/23a269304a224fc001e157be57112b5994044b17) |
| p50-vb-probe-address-units | Virtual Boyの容量探索を8ビットの単位数で管理 | [`f19d23643a32abd2bd56de0f2c43328284bb7453`](https://github.com/fakkuyuu/cartreaderPC/commit/f19d23643a32abd2bd56de0f2c43328284bb7453) |
| p50-ngp-capacity-menu-units | NGPの手動容量選択を共通メニューと8ビット単位数に変更 | [`ea583067078cf672b782b94b73306f9e5f23902e`](https://github.com/fakkuyuu/cartreaderPC/commit/ea583067078cf672b782b94b73306f9e5f23902e) |
| p50-gb-mapper-label-windows | GBのマッパー表示名を範囲走査から直接参照に変更 | [`5c234295169a4ac479a54ad9686252f9ea7ea13e`](https://github.com/fakkuyuu/cartreaderPC/commit/5c234295169a4ac479a54ad9686252f9ea7ea13e) |
| p50-gbm-numbered-rom-name | GB Memoryの番号付きROM名と拡張子を1回で生成 | [`712bdeebeaf20e8c71d9d2d511fa165c37c71716`](https://github.com/fakkuyuu/cartreaderPC/commit/712bdeebeaf20e8c71d9d2d511fa165c37c71716) |
| p50-fixed-clock-pll-pair | Si5351の固定PLL A/B設定を共通化 | [`5d26fcc82c0e630848c9d68e27b63dfb3f9dabed`](https://github.com/fakkuyuu/cartreaderPC/commit/5d26fcc82c0e630848c9d68e27b63dfb3f9dabed) |
| p50-standalone-root-answer | 単体自動モードのルートメニューで探す項目名を1回だけ決定 | [`dc78186c3ca393229fae5c2e1f85b248ca327f62`](https://github.com/fakkuyuu/cartreaderPC/commit/dc78186c3ca393229fae5c2e1f85b248ca327f62) |
| p50-md-header-dword-reader | MDのROM・ロックオン・SRAMヘッダーに共通の32ビット読み出しを使用 | [`0caaa80c9680739f571d56420f9175f345d7f0a9`](https://github.com/fakkuyuu/cartreaderPC/commit/0caaa80c9680739f571d56420f9175f345d7f0a9) |
| p50-sms-manual-size-units | SMS・SG-1000の手動容量を8 KiB単位で計算 | [`88961779b2cacb0738ac96b54e23ed97a4f5a71b`](https://github.com/fakkuyuu/cartreaderPC/commit/88961779b2cacb0738ac96b54e23ed97a4f5a71b) |

第49段階の最終ELF・逆アセンブルと候補台帳1,215件を参照。台帳に差分情報のない過去記録が1件ある。既知の第50段階の作業ブランチも照合し、MSX入力桁読み取り案は今回の候補から外した。

全16差分を重ねた状態で、PCテスト334件の結果は基準版と同一。GBマッパー表示は全65,536 ID、N64パックのアドレスCRCは全65,536入力、VBの容量検出は7つの読み出しアドレスで一致した。

独立計測と累積計測でFlash・静的RAMの増加を認めない。採用にはHW3の少なくとも一方の減少と、HW3・HW5の保護命令列検査が必要。最終値・PC回帰・採用数はActionsの結果を参照する。実機速度は未測定。

[第49段階の計測](https://github.com/fakkuyuu/cartreaderPC/actions/runs/48038214009)
