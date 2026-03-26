#!/usr/bin/env python3
"""Map C/C++ source files to headers using compile_commands.json only.

This script is the command-only mapper. It does not rely on compiler-generated
dependency files. Instead, it reads include-related flags from each compile
command, resolves direct and nested `#include` directives, and builds a
source-to-header map from that traversal.

Author: Abdelrahman Elgharabawy
"""

from __future__ import annotations

import argparse
import json
import re
import shlex
from pathlib import Path
from typing import Dict, Iterable, List, Optional, Set, Tuple


INCLUDE_PATTERN = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]')
HEADER_EXTENSIONS = {".h", ".hh", ".hpp", ".hxx", ".inl", ".inc"}


def parse_arguments() -> argparse.Namespace:
    """Parse command-line arguments for the command-only header mapper."""
    parser = argparse.ArgumentParser(
        description=(
            "Build a source-to-header map using only compile_commands.json and recursive "
            "#include resolution based on compiler include flags."
        )
    )
    parser.add_argument(
        "--compile-commands",
        default="compile_commands.json",
        help="Path to compile_commands.json. Defaults to ./compile_commands.json.",
    )
    parser.add_argument(
        "--output",
        default=None,
        help="Optional output JSON file. Prints to stdout when omitted.",
    )
    parser.add_argument(
        "--verbose",
        action="store_true",
        help="Print resolved include directories and file traversal details.",
    )
    return parser.parse_args()


def load_compile_commands(path: Path) -> List[dict]:
    """Load compile_commands.json."""
    with path.open("r", encoding="utf-8") as handle:
        return json.load(handle)


def is_source_file(path: Path) -> bool:
    """Return whether the path looks like a C or C++ source file."""
    return path.suffix.lower() in {".c", ".cc", ".cpp", ".cxx"}


def split_command(entry: dict) -> List[str]:
    """Return the command arguments from a compile database entry."""
    if "arguments" in entry:
        return list(entry["arguments"])

    command_text = entry.get("command", "")
    return shlex.split(command_text, posix=False)


def collect_include_flags(arguments: List[str], working_directory: Path) -> Tuple[List[Path], List[Path]]:
    """Extract include directories and forced-include files from compiler arguments."""
    include_dirs: List[Path] = []
    forced_includes: List[Path] = []

    index = 0
    while index < len(arguments):
        argument = arguments[index]

        # Support flag forms where the path is provided as the next token.
        if argument in ("-I", "-isystem", "-iquote", "/I"):
            if index + 1 < len(arguments):
                include_dirs.append(resolve_command_path(arguments[index + 1], working_directory))
                index += 2
                continue

        # Support compact forms such as `-Iinclude` or `/Iinclude`.
        if argument.startswith("-I") and len(argument) > 2:
            include_dirs.append(resolve_command_path(argument[2:], working_directory))
            index += 1
            continue

        if argument.startswith("/I") and len(argument) > 2:
            include_dirs.append(resolve_command_path(argument[2:], working_directory))
            index += 1
            continue

        # Forced-include files are treated like implicit dependencies even if
        # they are not mentioned directly in the source file text.
        if argument in ("-include", "/FI"):
            if index + 1 < len(arguments):
                forced_includes.append(resolve_command_path(arguments[index + 1], working_directory))
                index += 2
                continue

        if argument.startswith("/FI") and len(argument) > 3:
            forced_includes.append(resolve_command_path(argument[3:], working_directory))
            index += 1
            continue

        index += 1

    return deduplicate_paths(include_dirs), deduplicate_paths(forced_includes)


def resolve_command_path(value: str, working_directory: Path) -> Path:
    """Resolve a path argument relative to the compile command working directory."""
    raw_path = Path(value.strip('"'))
    if raw_path.is_absolute():
        return raw_path.resolve()
    return (working_directory / raw_path).resolve()


def deduplicate_paths(paths: Iterable[Path]) -> List[Path]:
    """Deduplicate paths while preserving order."""
    ordered: List[Path] = []
    seen: Set[Path] = set()
    for path in paths:
        normalized = path.resolve()
        if normalized not in seen:
            seen.add(normalized)
            ordered.append(normalized)
    return ordered


def parse_includes_from_file(path: Path) -> List[Tuple[str, bool]]:
    """Parse direct includes from a source or header file."""
    try:
        content = path.read_text(encoding="utf-8", errors="ignore")
    except OSError:
        return []

    includes: List[Tuple[str, bool]] = []
    for line in content.splitlines():
        match = INCLUDE_PATTERN.match(line)
        if not match:
            continue

        delimiter, include_name = match.groups()
        is_quoted = delimiter == '"'
        includes.append((include_name.strip(), is_quoted))

    return includes


def resolve_include(include_name: str, is_quoted: bool, current_file: Path, include_dirs: List[Path]) -> Optional[Path]:
    """Resolve one include directive to a concrete file path."""
    search_paths: List[Path] = []

    if is_quoted:
        # Quoted includes search relative to the current file first.
        search_paths.append(current_file.parent)

    # Angle-bracket includes rely on the configured include directories, and
    # quoted includes fall back to those directories after the local lookup.
    search_paths.extend(include_dirs)

    for search_path in search_paths:
        candidate = (search_path / include_name).resolve()
        if candidate.exists() and candidate.is_file():
            return candidate

    return None


def collect_headers_recursive(
    root_file: Path,
    include_dirs: List[Path],
    forced_includes: List[Path],
    verbose: bool,
) -> List[str]:
    """Recursively collect headers reachable from one source file."""
    discovered_headers: Set[str] = set()
    visited_files: Set[Path] = set()
    pending: List[Path] = [root_file]

    # Seed the traversal with forced-include files so they participate in the
    # same recursive include walk as regular includes.
    for forced_include in forced_includes:
        if forced_include.exists() and forced_include.is_file():
            pending.append(forced_include)

    while pending:
        current = pending.pop()
        current = current.resolve()

        if current in visited_files or not current.exists() or not current.is_file():
            continue

        visited_files.add(current)

        for include_name, is_quoted in parse_includes_from_file(current):
            resolved = resolve_include(include_name, is_quoted, current, include_dirs)
            if resolved is None:
                continue

            if resolved.suffix.lower() in HEADER_EXTENSIONS:
                discovered_headers.add(str(resolved))

            if verbose:
                print(f"{current} -> {resolved}")

            # Continue into resolved headers so nested includes are captured too.
            if resolved not in visited_files:
                pending.append(resolved)

    return sorted(discovered_headers)


def build_mapping(entries: Iterable[dict], verbose: bool) -> Dict[str, List[str]]:
    """Create a source-to-header map using compile commands only."""
    mapping: Dict[str, List[str]] = {}

    for entry in entries:
        working_directory = Path(entry["directory"]).resolve()
        source_path = Path(entry["file"])
        if not source_path.is_absolute():
            source_path = (working_directory / source_path).resolve()
        else:
            source_path = source_path.resolve()

        if not is_source_file(source_path):
            continue

        # The compile command tells us where to look for includes and whether
        # the compiler injects any forced-include headers into the translation unit.
        arguments = split_command(entry)
        include_dirs, forced_includes = collect_include_flags(arguments, working_directory)

        if verbose:
            print(f"[source] {source_path}")
            for include_dir in include_dirs:
                print(f"  [include-dir] {include_dir}")
            for forced_include in forced_includes:
                print(f"  [forced-include] {forced_include}")

        mapping[str(source_path)] = collect_headers_recursive(source_path, include_dirs, forced_includes, verbose)

    return mapping


def main() -> int:
    """Run the command-only header mapper."""
    arguments = parse_arguments()
    compile_commands_path = Path(arguments.compile_commands).resolve()
    entries = load_compile_commands(compile_commands_path)
    mapping = build_mapping(entries, arguments.verbose)

    output_text = json.dumps(mapping, indent=2, sort_keys=True)
    if arguments.output:
        output_path = Path(arguments.output).resolve()
        output_path.write_text(output_text + "\n", encoding="utf-8")
    else:
        print(output_text)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
