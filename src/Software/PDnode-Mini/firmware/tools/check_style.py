#!/usr/bin/env python3
"""!
@file    check_style.py
@brief   Check the mandatory source code rules of the PDNode-Mini firmware.

Rules checked in every file below firmware/:
 - only ASCII characters;
 - C sources and headers: every function declaration and every function
   definition is preceded by a Doxygen block that contains @brief, one @param
   per parameter (or "@param None" for a function without parameters) and
   @return (with "None" for a function that returns nothing);
 - Python sources: every function has a Doxygen docstring with @brief,
   @param and @return in the same way.

Usage:
    python check_style.py            check the firmware tree
    python check_style.py <path>...  check the given files or folders

Exit code 0 when no rule is broken.
"""

import ast
import re
import sys
from pathlib import Path

FIRMWARE = Path(__file__).resolve().parent.parent
C_SUFFIXES = {".c", ".h"}
TEXT_SUFFIXES = {".c", ".h", ".py", ".md", ".cmake", ".html", ".txt", ".js", ".json", ".css"}
KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "else", "do", "case", "defined"}

FUNCTION = re.compile(
    r"^(?P<head>[A-Za-z_][\w \t\*]*?[ \t\*])(?P<name>[A-Za-z_]\w*)[ \t]*"
    r"\((?P<params>[^;{}()]*(?:\([^;{}()]*\)[^;{}()]*)*)\)"
    r"(?P<attr>[ \t\n]*__attribute__[ \t]*\(\(.*?\)\))?[ \t\n]*(?P<end>[;{])",
    re.M | re.S)


def strip_comments(text: str) -> str:
    """!
    @brief  Replace the content of comments and string literals by spaces, so
            that the function search does not match text inside them. Line
            structure and character positions are kept.
    @param  text  C source text.
    @return Text of the same length without comment and string content.
    """
    out = list(text)
    pattern = re.compile(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)
    for match in pattern.finditer(text):
        for index in range(match.start(), match.end()):
            if out[index] != "\n":
                out[index] = " "
    return "".join(out)


def parameter_names(params: str) -> list:
    """!
    @brief  Extract the parameter names from a C parameter list.
    @param  params  Text between the parentheses of a function.
    @return List of names; empty for "void" or an empty list; "..." is left out.
    """
    names = []
    text = params.strip()
    if text in ("", "void"):
        return names
    depth = 0
    current = ""
    parts = []
    for char in text:
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
        if char == "," and depth == 0:
            parts.append(current)
            current = ""
        else:
            current += char
    parts.append(current)
    for part in parts:
        part = part.strip()
        if part == "...":
            continue
        pointer = re.search(r"\(\s*\*\s*(\w+)\s*\)", part)
        if pointer:
            names.append(pointer.group(1))
            continue
        part = re.sub(r"\[[^\]]*\]", "", part)
        found = re.findall(r"[A-Za-z_]\w*", part)
        if found:
            names.append(found[-1])
    return names


def preceding_block(text: str, position: int) -> str:
    """!
    @brief  Find the Doxygen block directly in front of a position.
    @param  text      Original C source text.
    @param  position  Index of the first character of the function.
    @return The block, or an empty string when the function is not preceded
            by a Doxygen block.
    """
    before = text[:position].rstrip()
    if not before.endswith("*/"):
        return ""
    start = before.rfind("/*")
    block = before[start:]
    return block if block.startswith("/**") and not block.startswith("/**<") else ""


def check_c(path: Path) -> list:
    """!
    @brief  Check the Doxygen blocks of all functions in a C file.
    @param  path  File to check.
    @return List of problem descriptions.
    """
    problems = []
    text = path.read_text(encoding="utf-8", errors="replace")
    code = strip_comments(text)
    for match in FUNCTION.finditer(code):
        name = match.group("name")
        head = match.group("head")
        first_word = (head.split() or [""])[0]
        if name in KEYWORDS or first_word in KEYWORDS | {"typedef", "return", "else", "extern"} and "(" in head:
            continue
        if first_word in ("typedef", "return", "else", "goto", "case"):
            continue
        # Only file scope: the line must start in the first column.
        line_start = code.rfind("\n", 0, match.start()) + 1
        if line_start != match.start():
            continue
        line = text.count("\n", 0, match.start()) + 1
        kind = "definition" if match.group("end") == "{" else "declaration"
        block = preceding_block(text, match.start())
        where = f"{path}:{line}: {kind} of {name}()"
        if not block:
            problems.append(f"{where}: no Doxygen block")
            continue
        if "@brief" not in block:
            problems.append(f"{where}: no @brief")
        documented = re.findall(r"@param(?:\[[^\]]*\])?\s+(\S+)", block)
        names = parameter_names(match.group("params"))
        if not names:
            if "None" not in documented:
                problems.append(f"{where}: no '@param None'")
        else:
            for parameter in names:
                if parameter not in documented:
                    problems.append(f"{where}: parameter '{parameter}' not documented")
        returns = re.search(r"@return\s+(\S+)", block)
        if not returns:
            problems.append(f"{where}: no @return")
        else:
            is_void = re.fullmatch(r"(static\s+|inline\s+|extern\s+)*void\s*", head) is not None
            if is_void and returns.group(1) != "None":
                problems.append(f"{where}: returns nothing, '@return None' expected")
            if not is_void and returns.group(1) == "None":
                problems.append(f"{where}: returns a value, but '@return None' is written")
    return problems


def check_python(path: Path) -> list:
    """!
    @brief  Check the docstrings of all functions in a Python file.
    @param  path  File to check.
    @return List of problem descriptions.
    """
    problems = []
    tree = ast.parse(path.read_text(encoding="utf-8"))
    module_doc = ast.get_docstring(tree, clean=False) or ""
    if "@brief" not in module_doc:
        problems.append(f"{path}:1: module docstring without @brief")
    for node in ast.walk(tree):
        if not isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            continue
        where = f"{path}:{node.lineno}: function {node.name}()"
        doc = ast.get_docstring(node, clean=False)
        if not doc:
            problems.append(f"{where}: no docstring")
            continue
        if "@brief" not in doc:
            problems.append(f"{where}: no @brief")
        documented = re.findall(r"@param\s+(\S+)", doc)
        names = [a.arg for a in node.args.posonlyargs + node.args.args + node.args.kwonlyargs if a.arg != "self"]
        if not names:
            if "None" not in documented:
                problems.append(f"{where}: no '@param None'")
        else:
            for parameter in names:
                if parameter not in documented:
                    problems.append(f"{where}: parameter '{parameter}' not documented")
        if not re.search(r"@return\s+\S+", doc):
            problems.append(f"{where}: no @return")
    return problems


def check_ascii(path: Path) -> list:
    """!
    @brief  Check that a file contains ASCII characters only.
    @param  path  File to check.
    @return List of problem descriptions, one per offending line.
    """
    problems = []
    for number, line in enumerate(path.read_bytes().split(b"\n"), start=1):
        if any(byte > 126 or (byte < 32 and byte not in (9, 13)) for byte in line):
            problems.append(f"{path}:{number}: character outside printable ASCII")
    return problems


def collect(arguments: list) -> list:
    """!
    @brief  Build the list of files to check.
    @param  arguments  Files or folders from the command line; empty for the
                       whole firmware tree.
    @return Sorted list of files.
    """
    roots = [Path(a) for a in arguments] or [FIRMWARE]
    files = []
    for root in roots:
        if root.is_dir():
            files += [p for p in root.rglob("*") if p.is_file() and p.suffix in TEXT_SUFFIXES]
        else:
            files.append(root)
    return sorted(set(files))


def main() -> int:
    """!
    @brief  Entry point: check all files and print the problems found.
    @param  None
    @return Process exit code, 0 when no rule is broken.
    """
    problems = []
    files = collect(sys.argv[1:])
    for path in files:
        problems += check_ascii(path)
        if path.suffix in C_SUFFIXES:
            problems += check_c(path)
        elif path.suffix == ".py":
            problems += check_python(path)
    for problem in problems:
        print(problem)
    print(f"{len(files)} files checked, {len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
