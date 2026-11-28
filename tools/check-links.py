#!/usr/bin/env python3
"""Проверка относительных Markdown-ссылок в репозитории."""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LINK_RE = re.compile(r"\[[^\]]*\]\(([^)]+)\)")

SKIP_PREFIXES = (
    "http://",
    "https://",
    "mailto:",
    "tel:",
    "data:",
)


def markdown_files() -> list[Path]:
    files = [ROOT / "README.md", ROOT / "AGENTS.md", ROOT / "CHANGELOG.md"]
    for folder in ("docs", "legacy", ".opencode"):
        base = ROOT / folder
        if base.exists():
            files.extend(base.rglob("*.md"))
    return sorted({path for path in files if path.is_file()})


def check_file(path: Path) -> list[tuple[Path, str]]:
    bad: list[tuple[Path, str]] = []
    text = path.read_text(encoding="utf-8")
    for match in LINK_RE.finditer(text):
        raw = match.group(1).strip()
        if not raw or raw.startswith(SKIP_PREFIXES) or raw.startswith("#"):
            continue
        target = raw.split("#", 1)[0].split("?", 1)[0]
        if not target:
            continue
        resolved = (path.parent / target).resolve()
        if not resolved.exists():
            bad.append((path, raw))
    return bad


def main() -> int:
    failures: list[tuple[Path, str]] = []
    files = markdown_files()
    for path in files:
        failures.extend(check_file(path))

    print(f"Checked {len(files)} Markdown files")
    if failures:
        print(f"Broken links: {len(failures)}")
        for path, link in failures:
            print(f"  {path.relative_to(ROOT)} -> {link}")
        return 1

    print("Broken links: 0")
    return 0


if __name__ == "__main__":
    sys.exit(main())
