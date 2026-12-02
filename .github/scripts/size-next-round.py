"""Generate a source-linked investigation brief from an existing HW3 measurement."""
import argparse
import json
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path
from tempfile import TemporaryDirectory
from textwrap import shorten


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], encoding="utf-8").strip()


def history_index(entries, integration):
    current = {row["head"]: row for row in integration["candidates"]}
    index = defaultdict(list)
    for e in entries:
        outcome = current.get(e.get("head_sha")) if str(e.get("run_id")) == str(integration["run_id"]) and str(e.get("run_attempt")) == str(integration["run_attempt"]) else None
        if outcome:
            e = dict(e, integration_decision=outcome["decision"], integration_flash_delta=outcome["incremental_delta"], integration_ram_delta=outcome["incremental_ram_delta"])
        for path in e.get("files") or []:
            for fn in e.get("functions") or []:
                index[path, fn].append(e)
    return index


def delta(value):
    return "未計測" if value is None else f"{value:+d}"


# Explanatory analogues are shown only if they exist in the time-filtered ledger.
# Selection and scoring have no access to these IDs, outcomes or future patches.
ANALOGUES = {
    "ループ内の静的状態": "r120-nes-local-header-crcs", "反復分岐": "r119-nes-indexed-digit-editor",
    "整数の幅・単位": "r120-pce-capacity-in-sixteens", "4バイト演算": "r117-pc-wire-word-unroll",
    "通信ヘッダーとCRC": "r117-pc-frame-header",
    "既存関数の再利用": "r120-save-verify-error-count", "レジスタ退避": "r116-ngp-status-suffix",
    "定数テーブル": "r119-md-packed-size-fix-groups", "一時文字列の除去": "r115-ngp-chip-id-fields",
    "文字列末尾の共有": "r116-ngp-status-suffix",
}


def recent_outcomes(repo, result):
    trials = result.get("candidates") or []
    if not trials or not result.get("id"):
        return []
    measured = [c for c in trials if c.get("independent_delta") is not None]
    rows = ["## 直前の計測から", "",
            f"採用 {sum(c.get('decision') == 'adopted' for c in trials)}/{len(trials)}。"
            f"単独でFlash増 {sum(c['independent_delta'] > 0 for c in measured)}件、"
            f"Flash・RAM同値 {sum(c['independent_delta'] == c.get('independent_ram_delta') == 0 for c in measured)}件、"
            f"単独差分を確定できなかった候補 {len(trials)-len(measured)}件。", ""]
    # Some archives/standalone checkouts do not include the independent reports.
    # Never substitute symbol data from another run, attempt, candidate or firmware.
    run, attempt, ident = (str(result[k]) for k in ("run_id", "run_attempt", "id"))
    rel = f"size-measurements/{ident}-{run}-{attempt}.json"
    report = {}
    for ref in ("refs/remotes/origin/experiment/size-measurement-results", "FETCH_HEAD"):
        p = subprocess.run(["git", "-C", str(repo), "show", f"{ref}:{rel}"],
                           capture_output=True, encoding="utf-8")
        if p.returncode == 0:
            data = json.loads(p.stdout)
            if (str(data.get("run_id")), str(data.get("run_attempt")), data.get("workflow_commit")) == (run, attempt, result.get("start")):
                report = {c["request"]["head"]: c for c in data.get("candidates", []) if c.get("request", {}).get("head")}
                break
    accepted = [c for c in measured if c.get("decision") == "adopted"]
    if accepted:
        c = min(accepted, key=lambda v: v["incremental_delta"])
        rows.append(f"- 最大の採用差分 `{c['id']}`。Flashは単独 {delta(c['independent_delta'])} B、累積時 {delta(c['incremental_delta'])} B。")
    failures = sorted((c for c in measured if c.get("decision") == "rejected" and c["independent_delta"] > 0),
                      key=lambda c: -c["independent_delta"])
    for c in failures[:3]:
        summary = f"- `{c['id']}` 単独Flash {delta(c['independent_delta'])} B。"
        matches = [b for b in report.get(c["head"], {}).get("results", []) if b.get("commit") == c["head"] and b.get("status") == "ok"]
        if matches:
            elf = matches[0].get("elf_analysis") or {}
            new = [s for s in elf.get("largest_increases", []) if s["before"] == 0 and s["kind"] in ("t", "T", "w", "W")]
            shrunk = elf.get("largest_decreases") or []
            if new:
                summary += " 新しく出現したコードシンボル " + "、".join(f"`{s['name']}` {s['after']} B" for s in new[:3]) + "。"
            if shrunk:
                s = shrunk[0]
                summary += f" 縮小側の最大シンボル `{s['name']}` {s['delta']} B。"
        rows.append(summary)
    rows += ["", "リンクの重なりや特殊化があるため、シンボル差は関数別の手掛かりとして読む。[高成績回との比較と再検証](README-next-round.md)。", ""]
    return rows


def render(repo, artifact, prefix, ledger, integration):
    # Older instructions copy this entry point alone and pass the full checkout as --repo.
    if not Path(__file__).with_name("size_opportunities.py").is_file():
        sys.path.append(str(repo.resolve() / ".github/scripts"))
    from size_opportunities import discover, shortlist

    is_base = prefix == "auto-base"
    sha = integration["base" if is_base else "firmware_commit"]
    tree = git(repo, "rev-parse", f"{sha}:Cart_Reader")
    if tree != git(repo, "rev-parse", "HEAD:Cart_Reader") or git(repo, "status", "--porcelain", "--", "Cart_Reader"):
        raise ValueError("Selected source and measured firmware tree differ")
    if integration.get("status") != "measured":
        raise ValueError("Expected measured integration result")
    analysis = read_json(artifact / f"{prefix}-elf-analysis.json")
    duplicates = read_json(artifact / f"{prefix}-duplicates.json")
    candidates = discover(repo, artifact, prefix)
    leads = shortlist(candidates)
    entries = ledger["entries"]
    # Historical replays may use a modern ledger. Keep only earlier runs when replaying the baseline.
    key = (int(integration["run_id"]), int(integration["run_attempt"]))
    def run_key(entry):
        return int(entry.get("run_id") or 0), int(entry.get("run_attempt") or 0)

    prior = [e for e in entries if run_key(e) < key or (not is_base and run_key(e) == key)]
    history = history_index(prior, integration)
    by_id = {e.get("candidate_id"): e for e in prior}
    url = "https://github.com/fakkuyuu/cartreaderPC"
    measured = integration["baseline" if is_base else "final"]
    rows = ["# 次回のファーム容量調査", "",
            f"対象は `hw3-flash-off`。実測は Flash **{measured['flash']:,} B**、静的RAM **{measured['ram']:,} B**。[計測Run]({url}/actions/runs/{key[0]}/attempts/{key[1]})",
            f"測定した[ソース]({url}/tree/{sha}/Cart_Reader) の `Cart_Reader` ツリーは `{tree}`。次回の共通親には作業ブランチの統合確定コミットを確認して使う。", "",
            "## チャットに渡す依頼", "",
            "> CartReaderPCの次回を担当してください。開始前に作業ブランチ experiment/size-reduction-phase2 の先端、現在の依頼とActionsを確認し、先約があればそのRunを報告してください。この資料と候補台帳を出発点に、HW3で実行される箇所をレビューし、16案を同じ確定版から各1ブランチ・1ソースコミットで実装してください。旧案との差と機能維持の根拠を記録し、台帳照合後、完全SHAと実測基準を登録してpush・Actions投入まで1回でお願いします。プロファイルは hw3-flash-off、auto_integrate は true、dry_run は false。Flash・静的RAMがともに増えず一方が減れば採用。Flash増が1〜32 BでRAM減がその2倍以上でも採用。エラー・CRC・ファイル名・SD/PC保存・単体操作・2M転送・GPIO順序・NOPを維持し、機種やビルド設定は変えません。累積Flashは3桁削減を目標にし、実測と区別してください。master反映・実機書込は行わず、計測Runのリンクを返してください。", "",
            *(recent_outcomes(repo, integration) if not is_base else []),
            "## 実装を検討する候補", "",
            f"検出{len(candidates)}件から{len(leads)}件を表示。数値モデルは命令・データの一部を対象とした仮計算で、採用には独立・累積ビルドの両方が必要。ソース行は各プロファイルの条件分岐を確認する。", ""]
    for n, lead in enumerate(leads, 1):
        rows.extend([f"### {n}. {lead.kind} — {lead.title}", "",
                     f"- 根拠　{lead.evidence}", f"- 変更案　{lead.change}",
                     f"- 容量の見込み　{lead.estimate}", f"- 確認事項　{lead.guard}"])
        sites = list(dict.fromkeys(lead.sites))
        display_sites = sites[:4]
        for site in display_sites:
            excerpt = site.excerpt.replace("`", "'")
            rows.append(f"- [`{site.path}:{site.line}`]({url}/blob/{sha}/{site.path}#L{site.line}) `{site.name}`　`{excerpt[:140]}`")
        analog_id = ANALOGUES.get(lead.kind)
        if "XOR分解" in lead.title and lead.sites[0].name == "crc_32_tab" and "r91-crc32-nibble-table-clean" in by_id:
            analog_id = "r91-crc32-nibble-table-clean"
            rows.append("- 旧4ビットCRC案との差　今回の2表は同じ入力添字を分解する。バイトごとのCRC状態遷移は1回。")
        analog = by_id.get(analog_id)
        if analog and analog.get("head_sha"):
            ind = delta(analog.get("independent_flash_delta"))
            cumulative = delta(analog.get("integration_flash_delta"))
            rows.append(f"- 類似の過去差分 [`{analog_id}`]({url}/commit/{analog['head_sha']})。Flash実測は単独 {ind} B、累積時 {cumulative} B。この候補の予測値には加算しない。")
        related = {}
        for site in sites:
            for e in history.get((site.path, site.name), []):
                related[e.get("head_sha") or e["candidate_id"]] = e
        recent = sorted(related.values(), key=run_key, reverse=True)
        if recent:
            for e in recent[:2]:
                df, dr = [delta(e.get(k)) for k in ("independent_flash_delta", "independent_ram_delta")]
                cf, cr = [delta(e.get(k)) for k in ("integration_flash_delta", "integration_ram_delta")]
                description = shorten(e.get("description") or e.get("subject") or "", width=210, placeholder="…")
                rows.append(f"- 過去案 `{e['candidate_id']}`（{e.get('integration_decision') or e.get('independent_decision') or '履歴のみ'}）。単独 {df}/{dr} B、累積時 {cf}/{cr} B（Flash/RAM）。{description}".rstrip())
        else:
            rows.append("- 表示した箇所に対応するファイル・関数名の台帳一致は0件。")
        rows.append("")
    rows.extend(["## ELFで調べる箇所", "", "静的RAM上位のシンボル（サイズは実測、削減可能量は未評価）。", ""])
    for sym in analysis["top_ram_symbols"][:8]:
        rows.append(f"- `{sym['name']}` {sym['bytes']} B（`{sym['kind']}`）")
    rows.extend(["", "Flash側の大きいシンボル。リンク済みコードと定数を含む。", ""])
    for sym in analysis["top_flash_symbols"][:8]:
        rows.append(f"- `{sym['name']}` {sym['bytes']} B（`{sym['kind']}`）")
    rows.extend(["", f"完全一致の機械語列は{len(duplicates)}件。呼出しの仮定を置いた推定上位を示す。", ""])
    for item in duplicates[:5]:
        sites = "、".join(f"`{s['function']}` @ {s['address']}" for s in item["sites"][:3])
        rows.append(f"- 推定 {item['estimated_bytes_saved']} B、{item['bytes_per_site']} B × {len(item['sites'])}か所。{sites}")
    rows.extend(["", f"照合した台帳は{len(prior):,}件。候補の完全差分IDが未確定の履歴は{sum(e.get('identity_status') != 'complete' for e in prior)}件。投入時に現行台帳で正式な事前照合を行う。", ""])
    return "\n".join(rows)


def current_report(repo):
    """Find the latest persisted integration for the checked-out firmware."""
    reports = []
    for path in (repo / "size-auto-results").glob("*.json"):
        if not re.fullmatch(r".+-[0-9]+-[0-9]+\.json", path.name):
            continue
        result = read_json(path)
        if result.get("status") == "measured" and result.get("dry_run") is False and result.get("firmware_commit"):
            reports.append(result)
    if not reports:
        raise ValueError("No published integration report in this checkout")
    return max(reports, key=lambda r: (int(r["run_id"]), int(r["run_attempt"])))


def from_github(repo, out):
    # Operate on the user's checkout. Do not switch branches or touch tracked files.
    result = current_report(repo)
    run, attempt = str(result["run_id"]), str(result["run_attempt"])
    if not run.isdecimal() or not attempt.isdecimal():
        raise ValueError("Invalid GitHub run or attempt")
    with TemporaryDirectory() as temp:
        root = Path(temp)
        subprocess.run(["gh", "run", "download", run, "--repo", "fakkuyuu/cartreaderPC",
                        "--name", f"auto-integration-{attempt}", "--dir", str(root)], check=True)
        measured = read_json(root / "integration.json")
        if measured != result:
            raise ValueError("Downloaded run and committed integration record differ")
        results_ref = "refs/heads/experiment/size-measurement-results"
        git(repo, "fetch", "--no-tags", "origin", results_ref)
        ledger = json.loads(git(repo, "show", "FETCH_HEAD:size-measurements/candidate-ledger.json"))
        out.write_text(render(repo, root, "auto-final", ledger, measured), encoding="utf-8")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--repo", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--from-github", action="store_true", help="Download the last published run using gh")
    p.add_argument("--artifact", type=Path)
    p.add_argument("--ledger", type=Path)
    p.add_argument("--prefix", choices=("auto-base", "auto-final"), default="auto-final")
    a = p.parse_args()
    if a.from_github:
        if a.artifact or a.ledger or a.prefix != "auto-final":
            p.error("--from-github takes --repo and --out")
        from_github(a.repo, a.out)
        return
    if not a.artifact or not a.ledger:
        p.error("Supply both --artifact and --ledger, or use --from-github")
    text = render(a.repo, a.artifact, a.prefix, read_json(a.ledger), read_json(a.artifact / "integration.json"))
    a.out.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
