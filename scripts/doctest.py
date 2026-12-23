#!/usr/bin/env python3
"""
Extract and verify C docstring code examples from headers, Markdown, and Typst.

In C header/source files (.h, .c), fenced code blocks inside /* ... */ comments
are checked automatically:
  ```c             Top-level C translation unit (auto-includes owning header)
  ```c compile     Same as ```c
  ```c body        Statement block wrapped inside a helper function
  ```c run         Kernel selftest snippet: compile-checked by default, and
                   built + executed in `minemu` when --run is passed
  ```c should_fail Compile-check expected to fail (useful for testing doctest)
  ```c ignore      Explicitly skipped (pseudocode / ellipses)

In Markdown (.md) and Typst (.typ) files, fenced blocks opt in explicitly via
```c doctest, ```c compile, ```c body, ```c run, or ```c should_fail.

Compiler diagnostics use `#line` directives pointing back to the exact file and
line number in the original header or document.
"""

from __future__ import annotations

import argparse
import dataclasses
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

DOCTEST_PASS_CODE = 0x00D0C7E5
DOCTEST_PASS_TRACE = 0x20000000 | DOCTEST_PASS_CODE

C_COMMENT_RE = re.compile(r"/\*.*?\*/", re.DOTALL)
FENCE_OPEN_RE = re.compile(r"^```c(?:\s+([A-Za-z0-9_,-]+))?\s*$")
FENCE_CLOSE_RE = re.compile(r"^```\s*$")


@dataclasses.dataclass
class Block:
    path: pathlib.Path
    line: int          # 1-indexed line of the first code line inside the fence
    mode: str          # compile | body | run | should_fail | ignore
    code: str


def strip_comment_prefix(line: str) -> str:
    """Strips leading ` * ` or ` *` from a C block-comment line."""
    s = line.lstrip(" \t")
    if s.startswith("*"):
        s = s[1:]
        if s.startswith(" "):
            s = s[1:]
    return s


def extract_from_c(path: pathlib.Path, text: str) -> list[Block]:
    blocks: list[Block] = []
    for match in C_COMMENT_RE.finditer(text):
        comment_start_line = text.count("\n", 0, match.start()) + 1
        raw_lines = match.group(0).splitlines()
        in_fence = False
        mode = ""
        code_start_line = 0
        buf: list[str] = []

        for idx, raw in enumerate(raw_lines):
            # Drop opening /* and closing */ delimiters if present on this line.
            cleaned = raw
            if idx == 0:
                cleaned = cleaned[2:]
            if idx == len(raw_lines) - 1 and cleaned.rstrip().endswith("*/"):
                cleaned = cleaned.rstrip()[:-2]
            line = strip_comment_prefix(cleaned)
            lineno = comment_start_line + idx

            if not in_fence:
                m = FENCE_OPEN_RE.match(line.strip())
                if m:
                    tag = (m.group(1) or "compile").strip()
                    if tag in ("compile", "doctest"):
                        mode = "compile"
                    elif tag in ("body", "run", "ignore", "should_fail"):
                        mode = tag
                    else:
                        raise ValueError(
                            f"{path}:{lineno}: unknown doctest tag '{tag}'"
                        )
                    in_fence = True
                    code_start_line = lineno + 1
                    buf = []
            else:
                if FENCE_CLOSE_RE.match(line.strip()):
                    blocks.append(Block(path, code_start_line, mode, "\n".join(buf) + "\n"))
                    in_fence = False
                else:
                    buf.append(line)

        if in_fence:
            raise ValueError(f"{path}:{code_start_line - 1}: unclosed ```c fence")
    return blocks


def extract_from_doc(path: pathlib.Path, text: str) -> list[Block]:
    """Extracts explicitly tagged ```c <tag> blocks from Markdown or Typst."""
    blocks: list[Block] = []
    lines = text.splitlines()
    in_fence = False
    mode = ""
    code_start_line = 0
    buf: list[str] = []

    for idx, line in enumerate(lines, start=1):
        if not in_fence:
            m = FENCE_OPEN_RE.match(line.strip())
            if m and m.group(1):
                tag = m.group(1).strip()
                if tag in ("doctest", "compile"):
                    mode = "compile"
                elif tag in ("body", "run", "should_fail"):
                    mode = tag
                elif tag == "ignore":
                    mode = "ignore"
                else:
                    continue
                in_fence = True
                code_start_line = idx + 1
                buf = []
        else:
            if FENCE_CLOSE_RE.match(line.strip()):
                blocks.append(Block(path, code_start_line, mode, "\n".join(buf) + "\n"))
                in_fence = False
            else:
                buf.append(line)

    if in_fence:
        raise ValueError(f"{path}:{code_start_line - 1}: unclosed ```c fence")
    return blocks


def owner_include(root: pathlib.Path, path: pathlib.Path) -> str | None:
    rel = path.relative_to(root).as_posix()
    if rel.startswith("include/") and rel.endswith(".h"):
        return f"#include <{rel[len('include/'):]}>"
    if rel.startswith("user/include/") and rel.endswith(".h"):
        return f"#include <{rel[len('user/include/'):]}>"
    return None


def split_includes(code: str, start_line: int) -> tuple[list[tuple[int, str]], list[tuple[int, str]]]:
    """Splits top-level #include lines from body lines, preserving line numbers."""
    includes: list[tuple[int, str]] = []
    body: list[tuple[int, str]] = []
    for offset, line in enumerate(code.splitlines()):
        lineno = start_line + offset
        if line.lstrip().startswith("#include "):
            includes.append((lineno, line))
        else:
            body.append((lineno, line))
    return includes, body


def render_unit(root: pathlib.Path, block: Block) -> str:
    rel = block.path.relative_to(root).as_posix()
    out: list[str] = []

    inc = owner_include(root, block.path)
    if inc:
        out.append(inc)

    if block.mode == "run":
        out.append("#include <kernel/selftest.h>")
        includes, body = split_includes(block.code, block.line)
        for lineno, line in includes:
            out.append(f'#line {lineno} "{rel}"')
            out.append(line)
        has_selftest = "void selftest(" in block.code
        has_example = "void example(void)" in block.code
        has_pass = ("TEST_PASS(" in block.code) or ("USER_TEST_PASS(" in block.code)
        if has_selftest:
            if body:
                out.append(f'#line {body[0][0]} "{rel}"')
                out.extend(line for _, line in body)
        elif has_example:
            if body:
                out.append(f'#line {body[0][0]} "{rel}"')
                out.extend(line for _, line in body)
            out.append("void selftest(void) {")
            out.append("    example();")
            if not has_pass:
                out.append(f"    TEST_PASS({DOCTEST_PASS_CODE:#x}u);")
            out.append("}")
        else:
            out.append("void selftest(void) {")
            if body:
                out.append(f'#line {body[0][0]} "{rel}"')
                out.extend(line for _, line in body)
            if not has_pass:
                out.append(f"    TEST_PASS({DOCTEST_PASS_CODE:#x}u);")
            out.append("}")
        return "\n".join(out) + "\n"

    if block.mode == "body":
        includes, body = split_includes(block.code, block.line)
        for lineno, line in includes:
            out.append(f'#line {lineno} "{rel}"')
            out.append(line)
        out.append("static void __doctest_body(void) {")
        if body:
            out.append(f'#line {body[0][0]} "{rel}"')
            out.extend(line for _, line in body)
        out.append("}")
        return "\n".join(out) + "\n"

    # compile / should_fail: top-level translation unit
    out.append(f'#line {block.line} "{rel}"')
    out.append(block.code)
    return "\n".join(out) + "\n"


def compile_block(root: pathlib.Path, cc: str, unit_src: str) -> tuple[bool, str]:
    with tempfile.NamedTemporaryFile(
        mode="w", suffix=".c", prefix="doctest_", delete=True
    ) as tmp:
        tmp.write(unit_src)
        tmp.flush()
        cmd = [
            cc,
            "-mcpu=cortex-a9",
            "-marm",
            "-mfloat-abi=soft",
            "-std=c11",
            "-ffreestanding",
            "-fno-builtin",
            "-fno-stack-protector",
            "-Iinclude",
            "-Iuser/include",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-Wno-unused-function",
            "-fsyntax-only",
            tmp.name,
        ]
        res = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
        return res.returncode == 0, (res.stdout + res.stderr).strip()


def run_block(
    root: pathlib.Path,
    minemu: str,
    index: int,
    unit_src: str,
) -> tuple[bool, str]:
    work = root / "build" / "doctests" / f"case_{index}"
    work.mkdir(parents=True, exist_ok=True)
    src_path = work / "selftest.c"
    manifest_path = work / "test.toml"
    src_path.write_text(unit_src)

    rel_work = work.relative_to(root).as_posix()
    rel_src = src_path.relative_to(root).as_posix()
    build = subprocess.run(
        [
            "make",
            "--no-print-directory",
            "-s",
            f"BUILD={rel_work}",
            f"SELFTEST={rel_src}",
            f"MINEMU={minemu}",
            "image",
        ],
        cwd=root,
        capture_output=True,
        text=True,
    )
    if build.returncode != 0:
        return False, (build.stdout + build.stderr).strip()

    manifest_path.write_text(
        f'image = "minimum.img"\n'
        f'boot_rom = "../../../bootloader/bootloader.bin"\n'
        f"max_ticks = 2000000\n\n"
        f"[assert]\n"
        f'uart0_not_contains = ["panic"]\n'
        f"trace_values = [{DOCTEST_PASS_TRACE:#010x}]\n"
    )
    test = subprocess.run(
        [minemu, "test", str(manifest_path)],
        cwd=root,
        capture_output=True,
        text=True,
    )
    return test.returncode == 0, (test.stdout + test.stderr).strip()


def collect_files(root: pathlib.Path, paths: list[str]) -> list[pathlib.Path]:
    if paths:
        targets = [root / p for p in paths]
    else:
        targets = [root / p for p in ("include", "user/include", "docs") if (root / p).exists()]

    files: list[pathlib.Path] = []
    for t in targets:
        if t.is_file():
            files.append(t)
        elif t.is_dir():
            for ext in ("*.h", "*.md", "*.typ"):
                files.extend(sorted(t.rglob(ext)))
    return sorted(set(files))


def main() -> int:
    parser = argparse.ArgumentParser(description="Compile and optionally run C docstring examples.")
    parser.add_argument("paths", nargs="*", help="Files or directories to scan (default: include, user/include, docs)")
    parser.add_argument("--root", default=".", help="Repository root directory")
    parser.add_argument("--cc", default="arm-none-eabi-gcc", help="Cross-compiler executable")
    parser.add_argument("--minemu", default="minemu", help="minemu executable (used with --run)")
    parser.add_argument("--run", action="store_true", help="Also build and execute ```c run blocks in minemu")
    args = parser.parse_args()

    root = pathlib.Path(args.root).resolve()
    files = collect_files(root, args.paths)

    blocks: list[Block] = []
    for path in files:
        text = path.read_text()
        if path.suffix in (".h", ".c"):
            blocks.extend(extract_from_c(path, text))
        elif path.suffix in (".md", ".typ"):
            blocks.extend(extract_from_doc(path, text))

    passed = 0
    ran = 0
    failed = 0
    ignored = 0

    for idx, block in enumerate(blocks):
        rel = block.path.relative_to(root).as_posix()
        label = f"{rel}:{block.line} [{block.mode}]"

        if block.mode == "ignore":
            ignored += 1
            print(f"doctest {label} ... ignored")
            continue

        unit = render_unit(root, block)
        ok, output = compile_block(root, args.cc, unit)

        if block.mode == "should_fail":
            if not ok:
                passed += 1
                print(f"doctest {label} ... ok (failed to compile as expected)")
            else:
                failed += 1
                print(f"doctest {label} ... FAILED (compiled unexpectedly)")
            continue

        if not ok:
            failed += 1
            print(f"doctest {label} ... FAILED (compile)")
            if output:
                print(output)
            continue

        if block.mode == "run" and args.run:
            run_ok, run_out = run_block(root, args.minemu, idx, unit)
            if run_ok:
                passed += 1
                ran += 1
                print(f"doctest {label} ... ok (ran in minemu)")
            else:
                failed += 1
                print(f"doctest {label} ... FAILED (run)")
                if run_out:
                    print(run_out)
        else:
            passed += 1
            print(f"doctest {label} ... ok")

    if args.run:
        doctest_dir = root / "build" / "doctests"
        if doctest_dir.exists():
            shutil.rmtree(doctest_dir)

    status = "ok" if failed == 0 else "FAILED"
    extra = f" ({ran} ran in minemu)" if args.run else ""
    print(f"\ndoctest result: {status}. {passed} passed{extra}; {failed} failed; {ignored} ignored")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
