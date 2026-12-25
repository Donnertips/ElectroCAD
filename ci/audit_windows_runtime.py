#!/usr/bin/env python3
"""Audit the recursive PE import closure of the packaged Windows application.

Every DLL shipped in the package is scanned, not only the main executable.
Non-system imports must resolve to another file inside the package directory.
Windows API-set contracts and DLLs supplied by Windows System32 are accepted.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from collections import deque
from pathlib import Path


DLL_RE = re.compile(r"^\s*DLL Name:\s*(\S+)\s*$", re.IGNORECASE)
API_PREFIXES = ("api-ms-win-", "ext-ms-win-")


def imported_dlls(binary: Path) -> list[str]:
    result = subprocess.run(
        ["objdump", "-p", str(binary)],
        check=True,
        capture_output=True,
        text=True,
        errors="replace",
    )
    return sorted(
        {match.group(1) for line in result.stdout.splitlines()
         if (match := DLL_RE.match(line))},
        key=str.casefold,
    )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--package-dir", required=True, type=Path)
    parser.add_argument("--report", required=True, type=Path)
    args = parser.parse_args()

    package = args.package_dir.resolve()
    if not package.is_dir():
        parser.error(f"package directory does not exist: {package}")

    executables = list(package.rglob("qelectrotech.exe"))
    if len(executables) != 1:
        print(f"Expected exactly one qelectrotech.exe, found {len(executables)}", file=sys.stderr)
        return 2

    package_files = [
        path for path in package.rglob("*")
        if path.is_file() and path.suffix.casefold() == ".dll"
    ]
    package_index: dict[str, Path] = {}
    duplicates: list[str] = []
    for path in package_files:
        key = path.name.casefold()
        if key in package_index and package_index[key] != path:
            duplicates.append(f"{package_index[key]} ; {path}")
        else:
            package_index[key] = path

    windows_root = Path(os.environ.get("WINDIR", "C:/Windows"))
    system_dirs = [windows_root / "System32", windows_root / "SysWOW64"]
    queue: deque[Path] = deque([executables[0], *package_files])
    visited: set[Path] = set()
    packaged_edges: list[tuple[str, str]] = []
    system_edges: list[tuple[str, str]] = []
    api_edges: list[tuple[str, str]] = []
    missing: list[tuple[str, str]] = []
    scan_errors: list[str] = []

    while queue:
        binary = queue.popleft()
        binary = binary.resolve()
        if binary in visited:
            continue
        visited.add(binary)
        try:
            imports = imported_dlls(binary)
        except (OSError, subprocess.CalledProcessError) as exc:
            scan_errors.append(f"{binary}: {exc}")
            continue

        for name in imports:
            lower = name.casefold()
            if lower.startswith(API_PREFIXES):
                api_edges.append((str(binary.relative_to(package)), name))
                continue

            packaged = package_index.get(lower)
            if packaged is not None:
                packaged_edges.append((str(binary.relative_to(package)), name))
                queue.append(packaged)
                continue

            system_match = next(
                (directory / name for directory in system_dirs
                 if (directory / name).is_file()),
                None,
            )
            if system_match is not None:
                system_edges.append((str(binary.relative_to(package)), name))
            else:
                missing.append((str(binary.relative_to(package)), name))

    lines = [
        "ElectroCAD Windows recursive runtime dependency audit",
        f"Package: {package}",
        f"Executable: {executables[0]}",
        f"Scanned PE files: {len(visited)}",
        f"Packaged DLL files: {len(package_files)}",
        f"Packaged dependency edges: {len(packaged_edges)}",
        f"Windows system dependency edges: {len(system_edges)}",
        f"Windows API-set contracts: {len(api_edges)}",
        f"Missing dependencies: {len(missing)}",
        f"Duplicate packaged DLL basenames: {len(duplicates)}",
        f"PE scan errors: {len(scan_errors)}",
        "",
    ]
    for title, entries in (
        ("MISSING", missing),
        ("DUPLICATE PACKAGE DLLS", [(item, "") for item in duplicates]),
        ("PE SCAN ERRORS", [(item, "") for item in scan_errors]),
    ):
        lines.append(f"## {title}")
        lines.extend(f"{source} -> {dependency}".rstrip() for source, dependency in entries)
        lines.append("")

    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))

    if missing or duplicates or scan_errors:
        print("Recursive Windows runtime audit failed.", file=sys.stderr)
        return 1
    print("Recursive Windows runtime audit passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
