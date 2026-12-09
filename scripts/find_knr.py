#!/usr/bin/env python3
"""
find_knr.py — Scan ReUnix C source for K&R-style function definitions.

K&R style detected: a line that is ONLY a return-type/qualifier prefix
(static, void, int, char, bool, size_t, const, struct, extern, ...) 
immediately followed by a line whose first token is an identifier followed
by '(' — i.e. the function name starts the next line with no type on that
line.

This is the "return type on its own line" form, which is legal C11 but is
stylistically K&R / pre-ANSI. The converter joins the prefix line with the
function-name line so the full prototype appears on one line (signature only;
function bodies are untouched).

Historical V7 source under kernel/, userland/, utils/, shell/ is NEVER
touched — those files preserve their original form verbatim.
"""

import re
import sys
from pathlib import Path
from typing import Optional

SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent
# Directory names whose contents are original Research Unix V7 / upstream
# historical code. Those files are preserved verbatim and never modified.
HISTORICAL_DIR_NAMES = frozenset({
    "kernel", "userland", "utils", "shell",
})
# Path prefixes that contain original V7 / upstream historical source.
HISTORICAL_PATH_PREFIXES = (
    "reunix-materials",
    "vendor",
)

# Prefix tokens that can appear on the line BEFORE a K&R function name.
# A prefix line is one or more type/qualifier/storage-class words (and
# whitespace) only. The next line must start with a function name + '('.
# Single-token types.
_TYPE_TOKEN = r"(void|int|char|short|long|float|double|bool|signed|unsigned|size_t|int8_t|int16_t|int32_t|int64_t|uint8_t|uint16_t|uint32_t|uint64_t|const|struct|enum|union)"
# Storage-class / qualifier modifiers.
_MODIFIER_TOKEN = r"(static|extern|inline|volatile|restrict|typedef)"
_PREFIX_LINE = re.compile(
    r"^\s*"
    r"((?:" + _MODIFIER_TOKEN + r"\s+)?(?:" + _TYPE_TOKEN + r"\s*)+"
    r"|" + _MODIFIER_TOKEN + r"\s+)+"
    r"\s*$"
)

# A function-name line: leading whitespace, then an identifier, then '('.
FUNC_NAME_LINE = re.compile(r"^\s*([A-Za-z_][A-Za-z0-9_]*)\s*\(")


def is_path_historical(path: Path, root: Optional[Path] = None) -> bool:
    # Determine the project-relative path components.
    if root is None:
        root = PROJECT_ROOT
    try:
        rel = path.relative_to(root)
    except ValueError:
        # Outside the project tree — treat as non-historical.
        return False
    parts = rel.parts
    # Top-level historical V7 directories (original Research Unix V7 code).
    top_level_historical = {"kernel", "userland", "utils", "shell"}
    if parts and parts[0] in top_level_historical:
        return True
    # Anything under reunix-materials/ or vendor/ is upstream/third-party.
    for part in parts:
        if part in HISTORICAL_PATH_PREFIXES:
            return True
    return False


def scan(directory: Path):
    """Yield (path, line_index, prefix_line, name_line) for each K&R hit."""
    for path in sorted(directory.rglob("*.c")):
        if is_path_historical(path, directory):
            continue
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        for i in range(len(lines) - 1):
            prefix = lines[i]
            name_line = lines[i + 1]
            if _PREFIX_LINE.match(prefix) and FUNC_NAME_LINE.match(name_line):
                yield (path, i, prefix, name_line)


def count_hits(directory: Path):
    return sum(1 for _ in scan(directory))


def convert_file(path: Path, dry_run: bool = False) -> int:
    """Join K&R prefix lines with the following function-name line.
    Returns number of conversions applied."""
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines(True)
    out = []
    applied = 0
    i = 0
    while i < len(lines):
        line = lines[i]
        # Keep trailing newline handling simple: work with rstripped content
        # but preserve original line endings by re-reading below.
        stripped = line.rstrip("\n\r")
        if (i + 1 < len(lines)) and _PREFIX_LINE.match(stripped):
            next_stripped = lines[i + 1].rstrip("\n\r")
            m = FUNC_NAME_LINE.match(next_stripped)
            if m:
                # Join: prefix + space + function-name line
                joined = stripped + " " + next_stripped + "\n"
                if not dry_run:
                    out.append(joined)
                else:
                    out.append(lines[i])
                    out.append(lines[i + 1])
                applied += 1
                i += 2
                continue
        if not dry_run:
            out.append(line)
        else:
            out.append(line)
        i += 1

    if applied and not dry_run:
        path.write_text("".join(out), encoding="utf-8")
    return applied


def main():
    import argparse

    ap = argparse.ArgumentParser(description="Find/convert K&R-style function definitions in ReUnix C source.")
    ap.add_argument("--root", type=Path, default=PROJECT_ROOT, help="Project root")
    ap.add_argument("--scan", action="store_true", help="Only scan; report hits")
    ap.add_argument("--convert", action="store_true", help="Convert in place")
    ap.add_argument("--dry-run", action="store_true", help="Convert dry-run (print planned changes)")
    ap.add_argument("--paths", nargs="*", help="Limit to specific files")
    args = ap.parse_args()

    target = args.root if args.root else PROJECT_ROOT
    # Sanity: if the chosen root doesn't look like the project, fall back to CWD.
    if not (target / "CMakeLists.txt").exists():
        target = Path.cwd()
    if not (target / "CMakeLists.txt").exists():
        print("Error: cannot locate project root (no CMakeLists.txt)", file=sys.stderr)
        return 2

    if args.paths:
        files = [target / p for p in args.paths]
    else:
        files = sorted([p for p in target.rglob("*.c") if not is_path_historical(p)])

    if args.scan:
        hits = list(scan(target))
        print(f"K&R-style function definitions found: {len(hits)}")
        print(f"Historical V7 directories excluded: {', '.join(sorted(HISTORICAL_DIR_NAMES))}")
        print()
        for path, idx, prefix, name_line in hits:
            print(f"{path.relative_to(target)}:{idx + 1}:")
            print(f"  prefix : {prefix.rstrip()}")
            print(f"  name   : {name_line.rstrip()}")
        return 0

    if args.convert or args.dry_run:
        total = 0
        for path in files:
            n = convert_file(path, dry_run=args.dry_run)
            if n:
                total += n
                rel = path.relative_to(target) if path.is_relative_to(target) else path
                print(f"{rel}: {n} conversion(s)")
        print(f"Total conversions: {total}")
        return 0

    # Default: scan only
    hits = list(scan(target))
    print(f"K&R-style function definitions found: {len(hits)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
