"""Derive isolated feature-build profiles from changed preprocessor contexts.

Normal FAST15 is unchanged. Extra profiles keep GBX for GBA/PC guards and
enable the affected cores/features. Explicit profiles supplement detection.
"""
from __future__ import annotations
import re
import subprocess

NORMAL = set("GBX MD N64 NES SMS SNES NGP MSX PCE POKE SFM SV ST VBOY WS".split())
CORE = NORMAL | set("2600 5200 7800 JAGUAR LYNX ATARI8 BALLY LJ LJPRO PCW PV1000 COLV C64 VIC20 ARC FAIRCHILD FLASH FLASH8 FLASH16 INTV LEAP ODY2 RCA GPC TI99 PYUUTA TRS80 VECTREX VSMILE WSV SUPRACAN LOOPY CPS3".split())
EXTRA = CORE | {"CONTROLLERTEST"}

def profile_name(macros):
    macros = set(macros) | {"GBX"}
    if macros & {"SFM", "SV", "ST", "GPC"}:
        macros.add("SNES")
    if "CPS3" in macros:
        macros.update(("FLASH8", "FLASH16"))
    if not macros <= EXTRA:
        raise ValueError("Unknown feature macros: " + str(macros - EXTRA))
    return "extra-" + "-".join(sorted(macros))

def validate_profile(name):
    if not isinstance(name, str) or not name.startswith("extra-"):
        raise ValueError("Invalid extra profile")
    if name != profile_name(name[6:].split("-")):
        raise ValueError("Noncanonical extra profile: " + name)
    return name

def positive_guards(lines):
    """Track required positive ENABLE macros, excluding negative/#else.
    OR expressions are not guessed; explicit profiles can supplement them.
    """
    stack = []
    for line in lines:
        directive = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", line)
        if directive:
            kind, expr = directive.groups()
            def positive():
                if kind == "ifdef":
                    match = re.match(r"\s*ENABLE_([A-Z0-9]+)\b", expr)
                    return {match[1]} & EXTRA if match else set()
                if kind in ("if", "elif") and "||" not in expr:
                    return set(re.findall(r"(?<!!)\bdefined\s*\(\s*ENABLE_([A-Z0-9]+)\s*\)", expr)) & EXTRA
                return set()
            if kind in ("if", "ifdef", "ifndef"):
                stack.append(positive())
            elif kind in ("elif", "else"):
                if stack:
                    stack[-1] = positive()
            elif stack:
                stack.pop()
        yield set().union(*stack)

def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], text=True, encoding="utf-8", errors="replace")

def detect_profiles(repo, base, head):
    changes = git(repo, "diff", "--no-renames", "--name-only", base, head, "--", "Cart_Reader/")
    macros = set()
    for path in changes.splitlines():
        if not path.endswith((".ino", ".cpp", ".h", ".hpp", ".S")):
            continue
        patch = git(repo, "diff", "--no-renames", "--unified=0", base, head, "--", path)
        hunks = re.findall(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", patch, re.M)
        if not hunks:
            continue
        for ref, start_index in ((base, 0), (head, 2)):
            try:
                source = git(repo, "show", ref + ":" + path).splitlines()
            except subprocess.CalledProcessError:
                continue
            contexts = list(positive_guards(source))
            for hunk in hunks:
                start, count = int(hunk[start_index]), int(hunk[start_index + 1] or 1)
                for ctx in contexts[max(0, start - 1):max(0, start - 1) + count]:
                    macros.update(ctx)
    return [profile_name(macros)] if macros - NORMAL else []

def configure(repo, request, precheck, ledger):
    user14 = request["build_profile"] == "fast14-v1-gba1-none"
    # User explicitly chose only the 14 everyday cores for this size round.
    # Old feature history remains in the ledger; it is not a size veto here.
    carried = [] if user14 else ledger.get("feature_profiles_by_firmware", {}).get(request["base"], [])
    precheck["carried_feature_profiles"] = sorted({validate_profile(x) for x in carried})
    for row in precheck["candidates"]:
        candidate = row["candidate"]
        if row["skip"]:
            continue
        requested = candidate.get("feature_profiles", [])
        if not isinstance(requested, list):
            raise ValueError("feature_profiles must be a list")
        detected = detect_profiles(repo, request["base"], candidate["head"])
        candidate["feature_profiles"] = sorted({validate_profile(x) for x in requested + detected})
        if user14 and candidate["feature_profiles"]:
            # Only the explicitly reviewed all-core DB migration is exempt:
            # keep FAST14 as the size reference and independently compile
            # its affected optional cores in isolated diagnostic profiles.
            migration_profiles = ["extra-CPS3-FLASH16-FLASH8-GBX","extra-GBX-LOOPY","extra-5200-COLV-GBX-INTV-JAGUAR-LYNX-PCW-POKE-WSV"]
            if not (request["id"] == "phase56-fast14-indexed-text-unified" and
                    request["base"] == "a87e7e2b2ffa68a3587b173a3cdd52ac44804022" and
                    request["auto_integrate"] is False and
                    candidate["id"] == "indexed-text-unified" and
                    candidate["head"] == "538a08e15e2f4c7de670cbfd8a015d769c63498c" and
                    candidate.get("diagnostic_only") is True and
                    sorted(requested) == sorted(migration_profiles)):
                raise ValueError("FAST14 requests must target enabled everyday cores, not optional-only profiles")
            covered = set().union(*(set(p[6:].split("-")) for p in migration_profiles))
            required = set().union(*(set(p[6:].split("-")) for p in detected)) - NORMAL
            if not required <= covered:
                raise ValueError("DB migration does not cover changed optional cores")
            candidate["feature_profiles"] = sorted(migration_profiles)
    precheck["eligible"] = [row["candidate"] for row in precheck["candidates"] if not row["skip"]]
    return precheck
