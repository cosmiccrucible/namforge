#!/usr/bin/env python3
"""Fail if any pack (or the HISE node folder) ships a stale copy of the shared C++ sources.

Checked against `cpp/`: `NamA2Core.h`, `NamA2DualCore.h` (where present) and the whole
`nam/` engine folder (without `tests/`).
"""

from __future__ import annotations

import hashlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CANONICAL = ROOT / "cpp" / "NamA2Core.h"
CANONICAL_DUAL = ROOT / "cpp" / "NamA2DualCore.h"
CANONICAL_NAM = ROOT / "cpp" / "nam"
HISE_SRC = ROOT / "hise" / "DspNetworks" / "ThirdParty" / "NamA2" / "src"


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def _engine_files(base: Path, canonical: bool) -> dict[str, Path]:
    """Files under `base`. The canonical side skips tests/ and __pycache__ (not shipped); a staged
    copy is listed in full, so a copied tests/ folder shows up as EXTRA."""
    return {
        p.relative_to(base).as_posix(): p
        for p in base.rglob("*")
        if p.is_file()
        and not (
            canonical
            and ("tests" in p.relative_to(base).parts or "__pycache__" in p.relative_to(base).parts)
        )
    }


def check_src(src: Path, label: str, require_dual: bool) -> list[str]:
    bad: list[str] = []
    for name, canonical, required in (
        ("NamA2Core.h", CANONICAL, True),
        ("NamA2DualCore.h", CANONICAL_DUAL, require_dual),
    ):
        staged = src / name
        if not staged.is_file():
            if required:
                bad.append(f"MISSING {label}/{name}")
            continue
        if sha256(staged) != sha256(canonical):
            bad.append(f"STALE   {label}/{name}")
    canon = _engine_files(CANONICAL_NAM, True) if CANONICAL_NAM.is_dir() else {}
    if "NamEngine.h" not in canon or not any(r.startswith("engine/") and r.endswith(".h") for r in canon):
        return bad + [f"BROKEN  canonical {CANONICAL_NAM} lacks NamEngine.h or engine/*.h"]
    staged_root = src / "nam"
    if not staged_root.is_dir():
        return bad + [f"MISSING {label}/nam/"]
    staged = _engine_files(staged_root, False)
    for rel in sorted(canon):
        if rel not in staged:
            bad.append(f"MISSING {label}/nam/{rel}")
        elif sha256(staged[rel]) != sha256(canon[rel]):
            bad.append(f"STALE   {label}/nam/{rel}")
    for rel in sorted(set(staged) - set(canon)):
        bad.append(f"EXTRA   {label}/nam/{rel}")
    return bad


def main() -> int:
    bad: list[str] = []
    checked = 0
    for src in sorted((ROOT / "packs").glob("*/src")):
        label = src.relative_to(ROOT).as_posix()
        problems = check_src(src, label, require_dual=True)
        print(("FAIL  " if problems else "ok    ") + label)
        bad += problems
        checked += 1
    if HISE_SRC.is_dir():
        label = HISE_SRC.relative_to(ROOT).as_posix()
        problems = check_src(HISE_SRC, label, require_dual=True)
        print(("FAIL  " if problems else "ok    ") + label)
        bad += problems
        checked += 1
    for line in bad:
        print(line)
    if bad:
        print(f"\n{len(bad)} difference(s) from cpp/NamA2Core.h, cpp/NamA2DualCore.h, cpp/nam")
        return 1
    print(f"\nall {checked} source folders match the canonical cpp sources")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
