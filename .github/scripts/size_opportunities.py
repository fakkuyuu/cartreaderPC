"""Candidate discovery from the measured image and its matching source (no compilation)."""
import math
import re
from collections import Counter, defaultdict
from dataclasses import dataclass
from itertools import chain, islice

from size_avr_patterns import load_elf, normalized_matches, saved_pairs

COMMENTS = re.compile(r'''("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|//[^\n]*|/\*[\s\S]*?\*/''')
STRINGS = re.compile(r'''"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*' ''', re.X)
ATTR = re.compile(r"__attribute__\s*\(\(\w+\)\)")
DEF = re.compile(r"(?m)^(?:[\w:*&]+[ \t*&]+)+?([\w:~]+)\s*\(([^;{}]*?)\)\s*(?:const\s*)?\{")
CALL = re.compile(r"^([\w.:>-]+)\s*\((.*)\)\s*;\s*$")
HARDWARE = re.compile(r"\b(?:asm|__asm__|NOP|PORT[A-L]|DDR[A-L]|PIN[A-L]|digitalWrite|digitalRead|delayMicroseconds)\b")
NUMBER = r"(?:0[xX][\da-fA-F]+|\d+)[uUlL]*"


def c_integer(token):
    value = token.rstrip("uUlL")
    if len(value) > 1 and value[0] == "0" and value[1] not in "xX":
        return int(value, 8)
    return int(value, 0)


@dataclass(frozen=True)
class Site:
    path: str
    name: str
    line: int
    excerpt: str


@dataclass
class Function:
    name: str
    params: str
    definition: Site
    rows: list
    emitted: list
    link: str


@dataclass
class Lead:
    kind: str
    title: str
    sites: list
    evidence: str
    change: str
    estimate: str
    guard: str
    priority: int


def source_functions(root, routines, locals_):
    texts, parsed = {}, []
    for path in sorted(root.iterdir()):
        if path.suffix not in (".cpp", ".ino", ".c", ".h", ".hpp"):
            continue
        key = "Cart_Reader/" + path.name
        raw = path.read_text(encoding="utf-8-sig", errors="replace")
        source = COMMENTS.sub(lambda m: m[1] if m[1] else " " + "\n" * m[0].count("\n"), raw)
        texts[key] = source
        masked = STRINGS.sub(lambda m: " " * len(m[0]), source)
        masked = ATTR.sub(lambda m: " " * len(m[0]), masked)
        lines = source.splitlines()
        end = 0
        for match in DEF.finditer(masked):
            if match.start() < end:
                continue
            # Braces in literals and comments have already been masked.
            depth = 1
            for brace in re.finditer("[{}]", masked[match.end():]):
                depth += 1 if brace[0] == "{" else -1
                if not depth:
                    end = match.end() + brace.start()
                    break
            if depth:
                continue
            name, params = match.groups()
            first = masked.count("\n", 0, match.start()) + 1
            start = masked.count("\n", 0, match.end()) + 1
            body = source[match.end():end]
            rows = [Site(key, name, start+i, s.strip()) for i, s in enumerate(body.splitlines()) if s.strip()]
            parsed.append(Function(name, params, Site(key, name, first, lines[first-1].strip()), rows, [], ""))
    full = defaultdict(list)
    for r in routines.values():
        full[r.name].append(r)
    aliases = defaultdict(set)
    for name in set(full) | locals_:
        aliases[name.rsplit("::", 1)[-1]].add(name)
    counts = Counter(f.name for f in parsed)
    for f in parsed:
        if counts[f.name] != 1:
            continue
        names = {f.name} if f.name in full or f.name in locals_ else aliases[f.name]
        if len(names) == 1:
            name = next(iter(names))
            f.emitted = full[name]
            f.link = "関数本体をELFで確認" if f.emitted else "関数内の定数のみELFで確認"
    # Keep inlined functions visible, but distinguish a source call from actual code attribution.
    called = set()
    for f in parsed:
        if f.emitted:
            for row in f.rows:
                called.update(re.findall(r"\b(\w+)\s*\(", row.excerpt))
    for f in parsed:
        if not f.link and counts[f.name] == 1 and f.name in called:
            f.link = "ELFにある呼出元のソースで参照（展開先要確認）"
    return texts, [f for f in parsed if f.link]


def rows_with(f, regex):
    return [row for row in f.rows if regex.search(row.excerpt)]


def source_leads(f, symbols):
    rows = f.rows
    body = "\n".join(r.excerpt for r in rows)
    # Repeated selector arms permit different digit limits and asymmetric editing.
    arms = defaultdict(lambda: defaultdict(list))
    for r in rows:
        m = re.match(r"(?:}\s*)?(?:else\s+)?if\s*\(\s*(\w+)\s*==\s*(\d+)\s*\)", r.excerpt)
        if m:
            arms[m[1]][m[2]].append(r)
    for var, values in arms.items():
        groups = [v for v in values.values() if len(v) >= 2]
        if len(groups) >= 3:
            sites = [g[0] for g in groups] + [groups[0][-1]]
            yield Lead("反復分岐", f"{f.name} の {var} 別処理", sites, f"{len(groups)}種類の同じ選択値が複数ブロックに出現。{f.link}。",
                       f"{var} で添字を選び、共有できる編集・描画だけをひとつにする。選択値ごとの上限は別に表す。",
                       "分岐ブロックの削除候補。添字処理と境界判定の費用があり、正味B数は未定。",
                       "全選択値、増減の非対称、ボタンイベント、PC直接入力を元の経路と比較。", 82)
    # Detect a wide local that only takes literal values in common units.
    for m in re.finditer(r"\b(?:uint32_t|unsigned long)\s+(\w+)\s*(?=[;=])", body):
        var = m[1]
        uses = rows_with(f, re.compile(rf"\b{var}\b"))
        vals = []
        for r in uses:
            assign = re.search(rf"\b{var}\s*=\s*({NUMBER})\s*;", r.excerpt)
            if assign:
                vals.append(c_integer(assign[1]))
            elif not re.fullmatch(rf"(?:uint32_t|unsigned long)\s+{var};|return\s+{var};|(?:}}\s*else\s+)?if\s*\(\s*{var}\s*(?:==|!=|>=|<=|<|>)\s*{NUMBER}\s*\)\s*\{{?", r.excerpt):
                break
        else:
            if len(set(vals)) >= 4:
                gcd = math.gcd(*vals)
                unit = gcd & -gcd
                if unit and max(vals)//unit <= 255:
                    yield Lead("整数の幅・単位", f"{f.name} の {var}", uses[:2] + uses[-1:],
                               f"直接代入した{len(set(vals))}値は{unit}の倍数。最大の商は{max(vals)//unit}。{f.link}。",
                               f"ローカル値を uint8_t の {unit} 単位で持つ。比較定数を換算し、戻り値に拡幅して単位を復元。",
                               "ローカル値は4→1 Bの表現。静的RAMへの直接効果0 B、Flashは生成命令次第。",
                               "全分岐の初期化、比較の丸め、単位境界、戻り型とキャスト順を比較。", 80)
    loops = list(loop_regions(f))
    for header, block in loops:
        # Use the induction variable both to index bytes and to control this exact loop.
        m = re.search(r"for\s*\(\s*(?:u?int8_t|byte)\s+(\w+)\s*=\s*([03])\s*;\s*\1\s*(<\s*4|>=\s*0)\s*;\s*(?:\1(?:\+\+|--)|(?:\+\+|--)\1)\s*\)", header.excerpt)
        if m and re.search(r"\[\s*"+m[1]+r"\s*\]", block) and re.search(r"(?:<<|>>)\s*=?\s*8\b", block) and not HARDWARE.search(block):
            yield Lead("4バイト演算", f"{f.name} の固定長シフト", [header],
                       f"同じループで {m[1]} をバイト添字に使用し8ビットずつシフト。{f.link}。",
                       "バイト順を確認し、0・8・16・24ビットの定位置ロード／ストアに展開して変数シフトとループ制御を除く。",
                       "正味は展開の増加とレジスタ配分次第。4反復をFlashサイズに掛けない。",
                       "符号拡張、ポインタ範囲、非整列アクセス、順序を比較。", 80)
        narrow = re.search(r"for\s*\(\s*(?:uint32_t|unsigned long)\s+(\w+)\s*=\s*0\s*;\s*\1\s*<\s*("+NUMBER+r")\s*;\s*(?:\1\+\+|\+\+\1)\s*\)", header.excerpt)
        if narrow:
            var, stop = narrow[1], c_integer(narrow[2])
            if 1 < stop <= 65535 and not re.search(r"\b"+var+r"\s*(?:[+*/%-]?=(?!=)|\+\+|--)", block):
                bits = 8 if stop <= 255 else 16
                yield Lead("整数の幅・単位", f"{f.name} のループ変数 {var}", [header],
                           f"0から{stop}で終了する32ビットの無符号カウンタ。{f.link}。",
                           f"終端値を保持できる uint{bits}_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。",
                           f"カウンタ表現は4→{bits//8} B。既に最適化済みならFlash差0 B。ループの命令を比較。",
                           "最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。", 62)
    crc = []
    # UPDATE_CRC mutates its first argument; ordinary checksum routines can take a path or buffer first.
    for _, block in loops:
        for m in re.finditer(r"\bUPDATE_CRC\(\s*(\w+)\s*,", block):
            name = m[1]
            if name in symbols and symbols[name][0] in "bBdD" and symbols[name][2] in (2, 4):
                crc.append(name)
    if crc:
        names = sorted(set(crc))
        sites = rows_with(f, re.compile(r"\bUPDATE_CRC\(\s*(?:"+"|".join(names)+r")\s*,"))
        yield Lead("ループ内の静的状態", f"{f.name} の {', '.join(names)}", sites,
                   f"ループで更新する累積値がELF上の静的シンボル（{', '.join(str(symbols[n][2])+' B' for n in names)}）。{f.link}。",
                   "累積値をローカルに保持し、初期化・更新・反転を保存して終了時に書き戻す。",
                   "ロード・ストア削減候補。反復回数はFlashサイズに掛けない。静的シンボル自体は残る。",
                   "CRC初期値・最終反転、交互の読出し、割込み／呼出先からの可視性を確認。", 88)


def loop_regions(f):
    """Pair a loop header with its own braced body or single controlled statement."""
    for i, row in enumerate(f.rows):
        match = re.search(r"\b(?:for|while)\s*\(", row.excerpt)
        if not match:
            continue
        line = STRINGS.sub(lambda m: " " * len(m[0]), row.excerpt)
        level = 1
        for j in range(match.end(), len(line)):
            level += int(line[j] == "(") - int(line[j] == ")")
            if level == 0:
                break
        if level:
            continue
        block = [line[j+1:].strip()]
        if not block[0] and i+1 < len(f.rows):
            block = [f.rows[i+1].excerpt]
            i += 1
        if block[0].startswith("{"):
            depth = 0
            region = []
            for fragment in chain(block, (other.excerpt for other in islice(f.rows, i+1, None))):
                fragment = STRINGS.sub(lambda m: " " * len(m[0]), fragment)
                closed = False
                for brace in re.finditer("[{}]", fragment):
                    depth += 1 if brace[0] == "{" else -1
                    if depth == 0:
                        fragment = fragment[:brace.end()]
                        closed = True
                        break
                region.append(fragment)
                if closed:
                    break
            block = region
        else:
            block = [block[0].split(";", 1)[0]]
        yield row, "\n".join(block)


def literal_enums(source):
    groups = []
    for m in re.finditer(r"\benum(?:\s+class)?(?:\s+\w+)?(?:\s*:\s*\w+)?\s*\{([^{}#]+)\}", source):
        values = {}
        next_value = 0
        for field in m[1].strip().rstrip(",").split(","):
            entry = re.fullmatch(r"\s*(\w+)\s*(?:=\s*("+NUMBER+r"))?\s*", field)
            if not entry:
                break
            if entry[2]:
                next_value = c_integer(entry[2])
            values[entry[1]] = next_value
            next_value += 1
        else:
            groups.append(values)
    return groups


def table_leads(texts, symbols):
    decl = re.compile(r"\b(\w+)\s*\[\s*\d*\s*\]\s*PROGMEM\s*=\s*\{([^;#]+?)\}\s*;", re.S)
    for path, source in texts.items():
        enums = literal_enums(source)
        for m in decl.finditer(source):
            name, body = m.groups()
            matches = [v for k, v in symbols.items() if k == name or (k.startswith("_Z") and k.removesuffix("E").endswith(f"{len(name)}{name}"))]
            if len(matches) != 1:
                continue
            size = matches[0][2]
            records = re.findall(r"\{\s*([^{}]+?)\s*\}", body)
            if records:
                if re.sub(r"\{[^{}]+\}|[\s,]", "", body):
                    continue
                matrix = [[s.strip() for s in row.split(",")] for row in records]
            else:
                matrix = [[s.strip()] for s in body.strip().rstrip(",").split(",")]
            count = len(matrix)
            if count < 8 or size % count or len({len(row) for row in matrix}) != 1:
                continue
            stride = size // count
            for col, values in enumerate(zip(*matrix)):
                # Multicolumn widths must be proven. Only accept a 3 B pair with
                # an explicit uint16_t key and byte-valued second field.
                if records and not (re.search(r"uint16_t\s+\w+;\s*\w+\s+\w+;\s*}\s*$", source[max(0, m.start()-160):m.start()]) and stride == 3 and col == 1 and len(matrix[0]) == 2 and
                                    all(re.fullmatch(NUMBER, r[0]) for r in matrix) and
                                    any(c_integer(r[0]) > 255 for r in matrix)):
                    continue
                if not all(re.fullmatch(rf"{NUMBER}|[A-Za-z_]\w*", v) for v in values):
                    continue
                width = 1 if records else stride
                if width not in (1, 2, 4):
                    continue
                numeric = all(re.fullmatch(NUMBER, v) for v in values)
                numbers = [c_integer(v) for v in values] if numeric else []
                if not numeric:
                    valid_enums = [enum for enum in enums if all(v in enum for v in values)]
                    if len(valid_enums) == 1:
                        numbers = [valid_enums[0][v] for v in values]
                        numeric = True
                distinct = len(set(numbers or values))
                if numbers and not records and width > 1 and count >= 16 and count & (count-1) == 0:
                    split = 1 << ((count.bit_length()-1)//2)
                    low, high = numbers[:split], numbers[::split]
                    if all(v == (low[i % split] ^ high[i // split]) for i, v in enumerate(numbers)):
                        site = Site(path, name, source.count("\n", 0, m.start())+1, name)
                        new_size = width * (len(low)+len(high))
                        yield Lead("定数テーブル", name + " のXOR分解", [site],
                                   f"実表{count}要素すべてで T[i] = T[i % {split}] XOR T[i − i % {split}] が一致。",
                                   f"先頭{split}件と{split}件おきの{len(high)}件を別々にPROGMEMに置き、添字の下位・上位で読んでXORする。",
                                   f"Flashの表のみ {size}→{new_size} B、{size-new_size} B減。2回目の読出し・XOR・各展開先のコード代は差し引く。静的RAM直接差0 B。",
                                   "元の表の全添字、表の外の補正ビット、最終CRCを比較。ROMダンプ／2M転送では追加読出しの速度も評価。", 96)
                if numbers and not records and width > 1 and all(v == 0 or v & (v-1) == 0 for v in numbers):
                    site = Site(path, name, source.count("\n", 0, m.start())+1, name)
                    yield Lead("定数テーブル", name + " の指数表現", [site],
                               f"{count}個すべてが0または2の冪。ELFの各要素は{width} B。",
                               "ゼロ用の符号を別に設け、他は指数1バイトで格納。読み出し時に元の unsigned 型で復元。",
                               f"表のみ {size}→{count} B。指数展開命令を含む正味B数は未計測。",
                               "ゼロ、最大シフト、整数昇格、元の順序・単位を全要素比較。", 67)
                dictionary = 0
                direct = numeric and max(numbers) <= 15
                if direct:
                    largest = max(numbers)
                elif 1 < distinct <= 16:
                    dictionary = distinct * width
                    largest = distinct - 1
                else:
                    continue
                bits = next(b for b in (1, 2, 4) if largest < 2**b)
                packed = (count * bits + 7)//8
                saving = count * width - packed - dictionary
                if saving < 6:
                    continue
                site = Site(path, name, source.count("\n", 0, m.start())+1, name)
                yield Lead("定数テーブル", f"{name} の第{col+1}列", [site],
                           f"ELF配列 {size} B、{count}要素、ストライド{stride} B。列の異なる表記／値は{distinct}種。",
                           f"列を{bits}ビットずつ格納し、添字からシフト・マスクで展開する。" + ("値への復元表を併設。" if dictionary else "値をそのまま復元。"),
                           f"Flashデータ {count*width}−{packed}−{dictionary} = {saving} B減のモデル。正味は復号コードの増減を含む。静的RAM直接差0 B。",
                           "PROGMEM読み出し、配列順、奇数末尾、重複キーの先勝ち、列型と全値を確認。", min(95, 50+saving))


def call_parts(row):
    m = CALL.fullmatch(row.excerpt)
    if not m or HARDWARE.search(row.excerpt):
        return None
    return m[1], re.sub(STRINGS.pattern + r"|\s+", lambda t: t[0] if t[0][0] in ('"', "'") else "", m[2], flags=re.X)


def reuse_leads(funcs):
    by_first = defaultdict(list)
    for f in funcs:
        seq = [call_parts(r) for r in f.rows]
        if f.emitted and 3 <= len(seq) <= 8 and all(seq):
            params = [] if f.params.strip() in ("", "void") else [p.strip().split()[-1].strip("*&") for p in f.params.split(",")]
            if all(re.fullmatch(r"\w+", p) for p in params):
                by_first[seq[0][0]].append((f, seq, params))
    hits = defaultdict(list)
    for f in funcs:
        calls = [call_parts(r) for r in f.rows]
        for i, call in enumerate(calls):
            if not call:
                continue
            for helper, seq, params in by_first.get(call[0], ()):
                actual = calls[i:i+len(seq)]
                if f is helper or len(actual) != len(seq) or not all(actual):
                    continue
                binding = {}
                for (op, pattern), (real, args) in zip(seq, actual):
                    if op != real:
                        break
                    if pattern in params and re.fullmatch(r"\w+", args) and binding.setdefault(pattern, args) == args:
                        continue
                    if pattern != args:
                        break
                else:
                    if set(binding) == set(params):
                        hits[helper.definition].append((f.rows[i], ", ".join(binding[p] for p in params), len(seq)))
    for helper, matches in hits.items():
        n = matches[0][2]
        count = len(matches)
        yield Lead("既存関数の再利用", f"既にリンク済みの {helper.name}", [helper]+[m[0] for m in matches],
                   f"関数全体の{n}呼出しが引数対応・順序を含め{count}か所で一致。先頭リンクが既存定義。",
                   f"一致箇所を {helper.name}({matches[0][1]}) 相当の1呼出しに置換。既存定義を再利用する。",
                   f"各操作が独立CALLなら、呼出命令部分の粗い差は{(n-1)*count*2}〜{(n-1)*count*4} B減。インライン・引数準備・末尾呼出しは別途確認。",
                   "引数評価を早めても値が変わらないこと、型・副作用・エラー表示・I/O順を照合。", min(94, 60+count*n))


def presentation_leads(f):
    for row in f.rows:
        text = row.excerpt
        m = re.search(r'([\w.]+)\.println\(\s*"([^"\\]+)"\s*\+\s*String\(\s*(\w+)\s*,\s*(HEX|DEC)\s*\)\s*\)', text)
        if m:
            yield Lead("一時文字列の除去", f.name+" の "+m[3]+" 表示", [row],
                       f"固定ラベルと String({m[3]}, {m[4]}) の連結を1回出力。{f.link}。",
                       "ラベルをFlashから直接printし、数値だけを同じ基数・大小文字で変換してprintlnする。",
                       "文字列連結と一時オブジェクトを除く候補。共有ライブラリまで消えるかは残りの呼出元に依存。",
                       "Arduino StringとPrintで16進英字の大小が違う場合がある。符号、幅、改行、書込失敗時の扱いを照合。", 83)
    for i, row in enumerate(f.rows[:-2]):
        middle, end = f.rows[i+1:i+3]
        if middle.excerpt.strip("} {") != "else":
            continue
        first = re.fullmatch(r'([\w.]+)\("(\w+)"\);', row.excerpt)
        second = re.fullmatch(r'([\w.]+)\("(\w+)"\);', end.excerpt)
        if first and second and first[1] == second[1]:
            long, short = sorted([first[2], second[2]], key=len, reverse=True)
            if long != short and len(short) >= 4 and long.endswith(short):
                yield Lead("文字列末尾の共有", f"{f.name} の {long} / {short}", [row, end],
                           f"同じ出力先の2分岐で短い文字列が長い文字列の末尾と一致。{f.link}。",
                           f"長い表記をPROGMEMに置き、条件で先頭か +{len(long)-len(short)} のポインタを選んで1回出力。",
                           f"格納の重複は最大{len(short)+1} B。リンカが既に共有した場合は文字列分0 B。アドレス選択と呼出しも計測。",
                           "条件のバス読出しを一度に保ち、両分岐の表示・文字終端・Flash文字列用APIを確認。", 72)


def frame_leads(funcs):
    markers = defaultdict(list)
    for f in funcs:
        for i,row in enumerate(f.rows):
            m = re.search(r'(\w+\.write)\(.*?("[^"]{2,16}")\s*,\s*(\d+)\s*\)', row.excerpt)
            if not m or i+1 == len(f.rows):
                continue
            loop = f.rows[i+1]
            if re.search(r"\bfor\s*\(", loop.excerpt) and m[1] in loop.excerpt:
                update = re.search(r"\b(\w+)\s*=\s*(\w+)\(\s*\1\s*,", loop.excerpt)
                if update:
                    markers[m[0], update[2]].append(row)
    for (marker, update), sites in markers.items():
        if len({s.name for s in sites}) >= 2:
            yield Lead("通信ヘッダーとCRC", f"{marker} と {update} の共通部分", sites,
                       f"同じマーカー出力直後に送信とCRC更新をするループが{len(sites)}か所。",
                       "ヘッダー生成・送信・CRC初期更新を1関数にまとめ、返したCRCから各ペイロードを続ける。",
                       "マーカー出力だけでなく繰返し本体が対象。正味B数はシーケンス引数・戻り値・LTOに依存。",
                       "ワイヤ上の全バイト、順序、シーケンス番号、CRC範囲、エラーとflushの位置を比較。", 92)


def assembly_leads(funcs, symbols):
    owners = {r.addr: f for f in funcs for r in f.emitted}
    ordered = sorted((r for f in funcs for r in f.emitted), key=lambda r: r.addr)
    # Only positive matches with disjoint extents. Similar bytes across I/O or jumps are excluded.
    covered = defaultdict(list)
    for model, key, hits in normalized_matches(ordered):
        fresh = []
        for r, a, b in hits:
            if not any(lo < b and a < hi for lo, hi in covered[r.addr]):
                fresh.append((r, a, b))
        if len(fresh) < 2:
            continue
        width = fresh[0][2]-fresh[0][1]
        model = (len(fresh)-1)*width - 4*len(fresh) - 2
        if model <= 0:
            continue
        for r, a, b in fresh:
            covered[r.addr].append((a, b))
        sites = [owners[r.addr].definition for r, _, _ in fresh]
        addresses = ", ".join(f"{r.name}@0x{a:x}" for r, a, b in fresh[:4])
        yield Lead("正規化した機械語", f"{fresh[0][0].name} 周辺の {len(key)} 命令", sites,
                   f"{addresses}。各{width} B、独立{len(fresh)}か所。命令 " + " ".join(op for op, _ in key) + "。",
                   "リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。",
                   f"CALL 4 B/箇所・RET 2 Bで仮計算するとFlash {model} B減。引数移動・SREG保存・LTOを含まない。",
                   "生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。", min(86, 44+model//2))
    div_ranges = [(addr, addr+size, name) for name, (_, addr, size) in symbols.items()
                  if re.fullmatch(r"__(?:u?divmod|u?div)(?:si|hi)[34]", name)]
    for r in ordered:
        f = owners[r.addr]
        divisions = [i for i in r.code if i.op in ("call", "rcall") and i.target is not None and
                     any(lo <= i.target < hi for lo, hi, _ in div_ranges)]
        if divisions:
            for header, block in loop_regions(f):
                division = re.search(r"\b([A-Za-z_]\w*)\s*([/%])\s*([A-Za-z_]\w*|[1-9]\d*)\b", block)
                if division and re.search(r"\b"+re.escape(division[1])+r"\s*(?:\+\+|\+=)|(?:\+\+\s*)"+re.escape(division[1])+r"\b", header.excerpt):
                    yield Lead("ループ内の除算", f"{f.name} の {division[0]}", [header],
                               f"カウンタに対する除算／剰余がループ内にあり、関数のELF内に除算呼出しが{len(divisions)}か所（0x{divisions[0].addr:x}ほか）。",
                               "除数と増分が一定の区間で境界までの残数を持ち、境界で商を進める試作を比較。逆アセンブルで対応する除算を特定する。",
                               "除算呼出しの削除とカウンタ更新の追加を比較。共有ランタイムの全サイズを削減量には含めない。",
                               "0除算、符号、端数、周回と早期終了を照合。他の箇所の除算なら除外。", 70)
        saved = saved_pairs(r)
        calls = [i for i in r.code if i.op in ("call", "rcall") and i.target in owners]
        live = rows_with(f, re.compile(r"\b(?:uint32_t|unsigned long|int32_t)\s+\w+"))
        if len(saved) >= 5 and calls and live:
            callees = list(dict.fromkeys(owners[i.target].name for i in calls))
            yield Lead("レジスタ退避", r.name + " の入口と復帰", [f.definition]+live[:2],
                       f"0x{r.addr:x}で {', '.join(saved)} のpushと逆順popを確認。呼出先に {', '.join(callees[:3])}。",
                       "下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。",
                       f"確認した1組の入口・出口は{4*len(saved)} B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。",
                       "時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。", min(69, 40+len(saved)))
    # Inline evidence is separate from a matched block: a source call by itself cannot prove inlining.
    for f in funcs:
        if not re.search(r"\b(?:inline|always_inline)\b", f.definition.excerpt) or not 2 <= len(f.rows) <= 20:
            continue
        if any(HARDWARE.search(r.excerpt) for r in f.rows):
            continue
        rx = re.compile(r"\b"+re.escape(f.name.split("::")[-1])+r"\s*\(")
        sites = []
        for caller in funcs:
            if caller is f or not caller.emitted:
                continue
            uses = rows_with(caller, rx)
            direct = {r.addr for r in f.emitted}
            if uses and not any(i.target in direct for r in caller.emitted for i in r.code if i.op in ("call","rcall","jmp","rjmp")):
                sites.append(uses[0])
        if len(sites) >= 3:
            yield Lead("インライン展開", f.name + " の展開先", [f.definition]+sites,
                       f"inline指定、独立した{len(sites)}呼出元のソースに出現。対応する本体への直接呼出しをそのELF範囲で検出せず。",
                       f"{f.name} のループ外の呼出箇所を対象に1定義に集約する試作を比較。ホットパスは個別に評価。",
                       "複数展開の仮説。定数畳み込み・未使用分岐もあり、展開バイトと純減は未確定。",
                       "定数引数の特殊化・呼出し順・CRCとタイミングを照合し、逆アセンブルで実際の展開を確認。", min(72, 50+len(sites)))


def discover(repo, artifact, prefix):
    routines, locals_, symbols = load_elf(artifact, prefix)
    texts, funcs = source_functions(repo / "Cart_Reader", routines, locals_)
    candidates = [lead for f in funcs for lead in source_leads(f, symbols)]
    candidates.extend(lead for f in funcs for lead in presentation_leads(f))
    for lead in table_leads(texts, symbols):
        decl = lead.sites[0]
        ref = re.compile(r"\b"+re.escape(decl.name)+r"\b")
        for n, line in enumerate(texts[decl.path].splitlines(), 1):
            if n != decl.line and ref.search(line):
                lead.sites.append(Site(decl.path, decl.name, n, line.strip()))
                if len(lead.sites) == 3:
                    break
        candidates.append(lead)
    candidates.extend(reuse_leads(funcs))
    candidates.extend(frame_leads(funcs))
    candidates.extend(assembly_leads(funcs, symbols))
    return candidates


def shortlist(candidates, limit=16):
    # Confidence within a mechanism, then breadth. A single style of change cannot fill the report.
    groups = defaultdict(list)
    for c in sorted(candidates, key=lambda c: (-c.priority, c.title)):
        groups[c.kind].append(c)
    selected, used = [], set()
    for _ in range(3):
        for bucket in groups.values():
            while bucket:
                c = bucket.pop(0)
                key = c.sites[0].path, c.sites[0].line
                if key not in used:
                    selected.append(c)
                    used.add(key)
                    break
            if len(selected) == limit:
                return selected
    return selected
