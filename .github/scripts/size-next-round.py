"""Generate a source-linked investigation brief from an existing HW3 measurement."""
import argparse
import json
import re
import subprocess
from collections import Counter, defaultdict
from dataclasses import dataclass
from pathlib import Path
from tempfile import TemporaryDirectory
from textwrap import shorten


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], encoding="utf-8").strip()


def elf_functions(artifact, prefix):
    sizes = {}
    for line in (artifact / f"{prefix}-nm.txt").read_text().splitlines():
        fields = line.rsplit(None, 3)
        if len(fields) == 4 and fields[1] in ("t", "T", "W", "w") and fields[2].isdecimal() and fields[3].isdecimal():
            sizes[int(fields[2])] = max(int(fields[3]), sizes.get(int(fields[2]), 0))
    functions = defaultdict(dict)
    for line in (artifact / f"{prefix}-disassembly.txt").read_text(encoding="utf-8", errors="replace").splitlines():
        label = re.fullmatch(r"([0-9a-fA-F]+) <([^<(]+)\((.*?)\)(.*?)>:", line)
        if not label:
            continue
        addr, name, _, tail = label.groups()
        refs = functions[name]
        if tail.startswith("::"):
            refs["local"] = True
        elif (not tail or tail.startswith(" [clone ")) and int(addr, 16) in sizes:
            refs.setdefault("sizes", set()).add(sizes[int(addr, 16)])
    return functions


@dataclass(frozen=True)
class Site:
    path: str
    name: str
    line: int
    excerpt: str


SIGNATURE = re.compile(r"^(?:[\w:*&]+\s+)+(?:__attribute__\(\(\w+\)\)\s+)?([\w:]+)\([^;{}]*\)\s*(?:const\s*)?\{")
CALL = re.compile(r"^([\w.:>\-]+)\s*\(.*\)\s*;$")
SELECT = re.compile(r"^(?:\}\s*)?(?:else\s+)?if\s*\(\s*(\w+)\s*==\s*(\d+|0x[\da-fA-F]+)\s*\)")
BUS = re.compile(r"\b(?:PORT[A-L]|DDR[A-L]|PIN[A-L]|NOP|asm|delayMicroseconds|digitalWrite|digitalRead)\b")
COMMENTS = re.compile(r'''("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|//[^\n]*|/\*[\s\S]*?\*/''')


def bodies(root, linked):
    for path in sorted(root.iterdir()):
        if path.suffix not in {".ino", ".cpp", ".c"}:
            continue
        raw = path.read_text(encoding="utf-8-sig", errors="replace")
        source = COMMENTS.sub(lambda m: m[1] if m[1] else " " + "\n" * m[0].count("\n"), raw)
        name = None
        lines = []
        for n, line in enumerate(source.splitlines(), 1):
            match = SIGNATURE.match(line)
            if match:
                name = match[1]
                if name not in linked or line.rstrip().endswith("}"):
                    name = None
                lines = []
            elif name and line.startswith("}"):
                yield name, lines
                name = None
            elif name and line.strip():
                lines.append(Site("Cart_Reader/" + path.name, name, n, line.strip()))


def compact_sites(sites):
    """Keep disjoint call windows so two overlapping pairs cannot make a lead."""
    result = []
    for start, end in sites:
        if not result or (result[-1][1].path, result[-1][1].line) < (start.path, start.line):
            result.append((start, end))
    return result


def find_leads(root, linked):
    selectors = []
    pairs = defaultdict(list)
    for name, rows in bodies(root, linked):
        arms = defaultdict(lambda: defaultdict(list))
        last = None
        for row in rows:
            selector = SELECT.search(row.excerpt)
            if selector:
                arms[selector[1]][selector[2]].append(row)
            call = CALL.match(row.excerpt)
            if call and not BUS.search(row.excerpt):
                callee = call[1]
                if last and last[0] != callee:
                    pairs[last[0], callee].append((last[1], row))
                last = (callee, row)
            else:
                last = None
        for var, values in arms.items():
            repeated = [group for group in values.values() if len(group) >= 2]
            if len(repeated) >= 3:
                samples = sorted([row for group in repeated for row in group], key=lambda row: row.line)
                selectors.append((len(repeated) * min(map(len, repeated)), f"`{var}` の値別分岐が{len(repeated)}種類、それぞれ2回以上", samples))
    local_pairs, shared = [], []
    for (first, second), windows in pairs.items():
        windows = compact_sites(windows)
        if len(windows) < 2:
            continue
        samples = [Site(a.path, a.name, a.line, a.excerpt + " " + b.excerpt) for a, b in windows]
        groups = defaultdict(list)
        for s in samples:
            groups[s.path, s.name].append(s)
        for group in groups.values():
            if len(group) >= 3 and len({s.excerpt for s in group}) >= 3:
                local_pairs.append((len(group), f"同じ関数で引数を変えて `{first} → {second}` を反復", group))
        if len(groups) >= 2:
            one_per_function = [group[0] for group in groups.values()]
            shared.append((len(groups), f"{len(groups)}関数で `{first} → {second}` が連続", one_per_function))
    return [sorted(group, key=lambda x: (-x[0], x[1], x[2][0].path)) for group in (selectors, local_pairs, shared)]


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


def select_leads(groups, limit=15):
    selected, used, file_counts = [], set(), Counter()
    groups = [iter(group) for group in groups]
    while len(selected) < limit:
        before = len(selected)
        for group in groups:
            for _, reason, sites in group:
                first = sites[0]
                key = (first.path, first.name)
                if key in used or file_counts[first.path] >= 3:
                    continue
                selected.append((reason, sites))
                used.add(key)
                file_counts[first.path] += 1
                break
            if len(selected) == limit:
                break
        if len(selected) == before:
            break
    return selected


def delta(value):
    return "未計測" if value is None else f"{value:+d}"


def render(repo, artifact, prefix, ledger, integration):
    is_base = prefix == "auto-base"
    sha = integration["base" if is_base else "firmware_commit"]
    tree = git(repo, "rev-parse", f"{sha}:Cart_Reader")
    if tree != git(repo, "rev-parse", "HEAD:Cart_Reader") or git(repo, "status", "--porcelain", "--", "Cart_Reader"):
        raise ValueError("Selected source and measured firmware tree differ")
    if integration.get("status") != "measured":
        raise ValueError("Expected measured integration result")
    linked = elf_functions(artifact, prefix)
    analysis = read_json(artifact / f"{prefix}-elf-analysis.json")
    duplicates = read_json(artifact / f"{prefix}-duplicates.json")
    leads = select_leads(find_leads(repo / "Cart_Reader", linked))
    entries = ledger["entries"]
    # Historical replays may use a modern ledger. Keep only earlier runs when replaying the baseline.
    key = (int(integration["run_id"]), int(integration["run_attempt"]))
    def run_key(entry):
        return int(entry.get("run_id") or 0), int(entry.get("run_attempt") or 0)

    prior = [e for e in entries if run_key(e) < key or (not is_base and run_key(e) == key)]
    history = history_index(prior, integration)
    url = "https://github.com/fakkuyuu/cartreaderPC"
    measured = integration["baseline" if is_base else "final"]
    rows = ["# 次回のファーム容量調査", "",
            f"対象は `hw3-flash-off`。実測は Flash **{measured['flash']:,} B**、静的RAM **{measured['ram']:,} B**。[計測Run]({url}/actions/runs/{key[0]}/attempts/{key[1]})",
            f"測定した[ソース]({url}/tree/{sha}/Cart_Reader) の `Cart_Reader` ツリーは `{tree}`。次回の共通親には作業ブランチの統合確定コミットを確認して使う。", "",
            "## チャットに渡す依頼", "",
            "> CartReaderPCの次回を担当してください。開始前に作業ブランチ experiment/size-reduction-phase2 の先端、現在の依頼とActionsを確認し、先約があればそのRunを報告してください。この資料と候補台帳を出発点に、HW3で実行される箇所をレビューし、16案を同じ確定版から各1ブランチ・1ソースコミットで実装してください。旧案との差と機能維持の根拠を記録し、台帳照合後、完全SHAと実測基準を登録してpush・Actions投入まで1回でお願いします。プロファイルは hw3-flash-off、auto_integrate は true、dry_run は false。Flash・静的RAMがともに増えず一方が減れば採用。Flash増が1〜32 BでRAM減がその2倍以上でも採用。エラー・CRC・ファイル名・SD/PC保存・単体操作・2M転送・GPIO順序・NOPを維持し、機種やビルド設定は変えません。累積Flashは3桁削減を目標にし、実測と区別してください。master反映・実機書込は行わず、計測Runのリンクを返してください。", "",
            "## ソースで比較する箇所", "",
            "リンク先で引数・分岐・エラー処理・I/O順を比較する。関数がELFに現れていても個々の行はビルド条件を確認する。以下の回数はソース上の回数。削減バイト数は実装後の計測で決まる。", ""]
    for n, (reason, sites) in enumerate(leads, 1):
        rows.append(f"### {n}. {reason}")
        rows.append("")
        display_sites = [sites[i] for i in sorted({0, len(sites) // 2, len(sites) - 1})]
        for site in display_sites:
            size = linked[site.name].get("sizes", set())
            size_text = " / ".join(str(s) for s in sorted(size)) + " B" if size else "関数内シンボルあり、関数単体サイズ不明"
            excerpt = site.excerpt.replace("`", "'")
            rows.append(f"- [`{site.path}:{site.line}`]({url}/blob/{sha}/{site.path}#L{site.line}) `{site.name}`（{size_text}） `{excerpt[:150]}`")
        related = {}
        for site in display_sites:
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
