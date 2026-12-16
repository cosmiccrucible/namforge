"""Copy the shared C++ inference sources into a pack's `src/` folder.

A pack ships `NamA2Core.h`, `NamA2DualCore.h` and the header-only engine front
`nam/` (a byte-identical copy of `cpp/nam` without `tests/`). The engine's
`#include "../NamA2Core.h"` resolves to the pack's own copies, so the whole
`src/` folder is include-path ready.
"""

from __future__ import annotations

import shutil
from pathlib import Path

from packmeta import ROOT

ENGINE_SRC = ROOT / "cpp" / "nam"
SKIP_DIRS = ("tests", "__pycache__")


def copy_core_and_engine(src_dir: Path) -> None:
    """Copy NamA2Core.h, NamA2DualCore.h and cpp/nam (minus tests) into `src_dir`."""
    src_dir.mkdir(parents=True, exist_ok=True)
    for name in ("NamA2Core.h", "NamA2DualCore.h"):
        shutil.copy2(ROOT / "cpp" / name, src_dir / name)
    dest = src_dir / "nam"
    if dest.exists():
        shutil.rmtree(dest)
    shutil.copytree(ENGINE_SRC, dest, ignore=shutil.ignore_patterns(*SKIP_DIRS))
