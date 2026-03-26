#!/usr/bin/env python3
"""Map C/C++ source files to headers using compile_commands.json and dependency data.

This script is the dependency-aware mapper. It first looks for compiler-generated
dependency files such as GCC/Clang `.d` files. If those are not available, it can
fall back to Ninja dependency metadata, which is especially useful for `MSVC + Ninja`
builds where `.d` files are commonly absent.

Author: Abdelrahman Elgharabawy
"""

from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
from pathlib import Path
from typing import Dict, Iterable, List, Optional, Set


HEADER_EXTENSIONS = {".h", ".hh", ".hpp", ".hxx", ".inl", ".inc"}


def parse_arguments() -> argparse.Namespace:
    """Parse command-line arguments for the dependency mapper."""
    parser = argparse.ArgumentParser(
        description=(
            "Build a source-to-header map from compile_commands.json and generated dependency data. "
            "The script prefers GCC/Clang .d files and falls back to Ninja's dependency database when needed."
        )
    )
    parser.add_argument(
        "--compile-commands",
        default="compile_commands.json",
        help="Path to compile_commands.json. Defaults to ./compile_commands.json.",
    )
    parser.add_argument(
        "--build-dir",
        default=None,
        help="Optional build directory to search for dependency files and Ninja metadata.",
    )
    parser.add_argument(
        "--output",
        default=None,
        help="Optional output JSON file. Prints to stdout when omitted.",
    )
    parser.add_argument(
        "--verbose",
        action="store_true",
        help="Print dependency-source diagnostics to stderr.",
    )
    return parser.parse_args()


def load_compile_commands(path: Path) -> List[dict]:
    """Load and decode compile_commands.json."""
    with path.open("r", encoding="utf-8") as handle:
        return json.load(handle)


def is_source_file(path: Path) -> bool:
    """Return whether the path looks like a C or C++ source file."""
    return path.suffix.lower() in {".c", ".cc", ".cpp", ".cxx"}


def candidate_depfiles(entry: dict, build_dir: Path | None) -> List[Path]:
    """Build a list of possible dependency-file paths for a compile database entry."""
    working_directory = Path(entry["directory"])
    output_value = entry.get("output")
    source_path = Path(entry["file"])
    if not source_path.is_absolute():
        source_path = (working_directory / source_path).resolve()
    else:
        source_path = source_path.resolve()

    candidates: List[Path] = []

    if output_value:
        output_path = Path(output_value)
        if not output_path.is_absolute():
            output_path = (working_directory / output_path).resolve()
        else:
            output_path = output_path.resolve()

        # Different generators and compilers place dependency files next to the
        # object file using slightly different naming conventions, so we try a
        # small set of common patterns before falling back to a recursive search.
        candidates.append(output_path.with_suffix(".d"))
        candidates.append(Path(str(output_path) + ".d"))
        candidates.append(output_path.parent / (source_path.name + ".d"))
        candidates.append(output_path.parent / (source_path.stem + ".d"))

    search_roots: List[Path] = []
    if build_dir is not None:
        search_roots.append(build_dir)
    search_roots.append(working_directory)

    seen_roots: Set[Path] = set()
    for root in search_roots:
        if root in seen_roots or not root.exists():
            continue
        seen_roots.add(root)
        # Recursive scanning gives the script a second chance when the compile
        # database output path is missing or does not match the actual depfile path.
        candidates.extend(root.rglob(source_path.name + ".d"))
        candidates.extend(root.rglob(source_path.stem + ".d"))
        candidates.extend(root.rglob(source_path.name + ".o.d"))
        candidates.extend(root.rglob(source_path.name + ".obj.d"))

    unique_candidates: List[Path] = []
    seen: Set[Path] = set()
    for candidate in candidates:
        resolved = candidate.resolve()
        if resolved not in seen:
            seen.add(resolved)
            unique_candidates.append(resolved)

    return unique_candidates


def unescape_make_token(token: str) -> str:
    """Convert escaped makefile path tokens back to normal text."""
    return token.replace("\\ ", " ").replace("\\#", "#").replace("\\:", ":").replace("\\\\", "\\")


def parse_depfile(path: Path) -> List[Path]:
    """Parse a GCC/Clang .d dependency file into a list of dependency paths."""
    content = path.read_text(encoding="utf-8")
    # Make-style depfiles may continue long dependency lists with a trailing slash.
    normalized = content.replace("\\\n", " ")
    if ":" not in normalized:
        return []

    _, dependency_block = normalized.split(":", 1)
    tokens = re.findall(r"(?:\\.|[^\s])+", dependency_block)

    dependencies: List[Path] = []
    for token in tokens:
        cleaned = unescape_make_token(token)
        if cleaned:
            dependencies.append(Path(cleaned))
    return dependencies


def normalize_dependency(path: Path, depfile: Path) -> Path:
    """Normalize a dependency path relative to the depfile location when needed."""
    if path.is_absolute():
        return path.resolve()
    return (depfile.parent / path).resolve()


def read_cmake_cache_value(cache_path: Path, key: str) -> Optional[str]:
    """Read a cache entry from CMakeCache.txt."""
    if not cache_path.exists():
        return None

    pattern = re.compile(rf"^{re.escape(key)}:[^=]+=(.*)$")
    for line in cache_path.read_text(encoding="utf-8", errors="ignore").splitlines():
        match = pattern.match(line)
        if match:
            return match.group(1).strip()
    return None


def find_ninja_executable(build_dir: Path | None) -> Optional[Path]:
    """Locate the Ninja executable used by the build."""
    if build_dir is not None:
        cache_value = read_cmake_cache_value(build_dir / "CMakeCache.txt", "CMAKE_MAKE_PROGRAM")
        if cache_value:
            ninja_path = Path(cache_value)
            if ninja_path.exists():
                return ninja_path.resolve()

    which_result = shutil.which("ninja")
    if which_result:
        return Path(which_result).resolve()

    common_candidates = [
        Path(r"C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"),
        Path(r"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"),
        Path(r"C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"),
    ]
    for candidate in common_candidates:
        if candidate.exists():
            return candidate.resolve()

    return None


def parse_ninja_deps_output(output_text: str, build_dir: Path) -> List[Path]:
    """Parse `ninja -t deps` output and return normalized dependency paths."""
    dependencies: List[Path] = []
    for line in output_text.splitlines():
        if not line.startswith("    "):
            continue

        # `ninja -t deps` prints dependency paths indented under the object file.
        relative_path = line.strip()
        dependencies.append((build_dir / relative_path).resolve())
    return dependencies


def read_ninja_dependencies(build_dir: Path | None, output_path: Path) -> List[Path]:
    """Read dependency information from Ninja's .ninja_deps database for one object file."""
    if build_dir is None:
        return []

    ninja_executable = find_ninja_executable(build_dir)
    if ninja_executable is None:
        return []

    try:
        relative_output = output_path.resolve().relative_to(build_dir.resolve())
    except ValueError:
        relative_output = output_path

    try:
        result = subprocess.run(
            [str(ninja_executable), "-C", str(build_dir), "-t", "deps", str(relative_output)],
            check=True,
            capture_output=True,
            text=True,
        )
    except (OSError, subprocess.CalledProcessError):
        return []

    return parse_ninja_deps_output(result.stdout, build_dir.resolve())


def dependency_headers_from_paths(paths: Iterable[Path]) -> Set[str]:
    """Filter dependency paths down to header-like files."""
    headers: Set[str] = set()
    for dependency in paths:
        if dependency.suffix.lower() in HEADER_EXTENSIONS:
            headers.add(str(dependency.resolve()))
    return headers


def build_mapping(entries: Iterable[dict], build_dir: Path | None, verbose: bool) -> Dict[str, List[str]]:
    """Create a source-file to header-file map."""
    mapping: Dict[str, List[str]] = {}

    for entry in entries:
        source_path = Path(entry["file"])
        if not source_path.is_absolute():
            source_path = (Path(entry["directory"]) / source_path).resolve()
        else:
            source_path = source_path.resolve()

        if not is_source_file(source_path):
            continue

        headers: Set[str] = set()
        dependency_source = "none"

        # Prefer `.d` files because they usually reflect the compiler's full
        # view of the translation unit, including nested header dependencies.
        for depfile in candidate_depfiles(entry, build_dir):
            if not depfile.exists():
                continue

            depfile_headers = dependency_headers_from_paths(
                normalize_dependency(dependency, depfile) for dependency in parse_depfile(depfile)
            )
            if depfile_headers:
                headers.update(depfile_headers)
                dependency_source = f".d file: {depfile}"
                break

        # If no depfile was found, ask Ninja for the dependencies recorded for
        # the object file. This keeps the script useful for MSVC/Ninja builds.
        if not headers and entry.get("output"):
            output_path = Path(entry["output"])
            if not output_path.is_absolute():
                output_path = (Path(entry["directory"]) / output_path).resolve()
            else:
                output_path = output_path.resolve()

            ninja_headers = dependency_headers_from_paths(read_ninja_dependencies(build_dir, output_path))
            if ninja_headers:
                headers.update(ninja_headers)
                dependency_source = ".ninja_deps via ninja -t deps"

        if verbose:
            print(f"{source_path} -> {dependency_source}", flush=True)

        mapping[str(source_path)] = sorted(headers)

    return mapping


def main() -> int:
    """Run the dependency mapper."""
    arguments = parse_arguments()
    compile_commands_path = Path(arguments.compile_commands).resolve()
    build_dir = Path(arguments.build_dir).resolve() if arguments.build_dir else None

    entries = load_compile_commands(compile_commands_path)
    mapping = build_mapping(entries, build_dir, arguments.verbose)

    output_text = json.dumps(mapping, indent=2, sort_keys=True)
    if arguments.output:
        output_path = Path(arguments.output).resolve()
        output_path.write_text(output_text + "\n", encoding="utf-8")
    else:
        print(output_text)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
