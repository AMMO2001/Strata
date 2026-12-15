#!/usr/bin/env python3
"""Генерирует STRUCTURE.md со схемой директорий проекта.

Запуск (из любой папки):
    python3 gen_structure.py                # корень = текущая папка
    python3 gen_structure.py path/to/Strata # явный корень
    python3 gen_structure.py -o DOCS.md     # другое имя файла
    python3 gen_structure.py -i data -i tmp # добавить свои исключения
"""
import argparse
import fnmatch
import os
from pathlib import Path

# Что не показываем: служебные и сборочные папки/файлы.
DEFAULT_IGNORE = [
    ".git", ".idea", ".vscode", "__pycache__", "node_modules",
    "build", "cmake-build-*", "out", ".cache", ".DS_Store", "*.o", "*.a",
]


def is_ignored(name, patterns):
    return any(fnmatch.fnmatch(name, p) for p in patterns)


def build_tree(directory, patterns, skip_file, prefix=""):
    """Возвращает список строк дерева для содержимого directory."""
    try:
        entries = [e for e in os.scandir(directory) if not is_ignored(e.name, patterns)]
    except PermissionError:
        return [prefix + "└── [нет доступа]"]
    entries = [e for e in entries if Path(e.path) != skip_file]
    # Сначала папки, потом файлы; внутри групп — по алфавиту без учёта регистра.
    entries.sort(key=lambda e: (not e.is_dir(follow_symlinks=False), e.name.lower()))

    lines = []
    for i, entry in enumerate(entries):
        last = i == len(entries) - 1
        branch = "└── " if last else "├── "
        is_dir = entry.is_dir(follow_symlinks=False)
        lines.append(prefix + branch + entry.name + ("/" if is_dir else ""))
        if is_dir:
            extension = "    " if last else "│   "
            lines.extend(build_tree(entry.path, patterns, skip_file, prefix + extension))
    return lines


def main():
    parser = argparse.ArgumentParser(description="Генерация STRUCTURE.md")
    parser.add_argument("root", nargs="?", default=".", help="корневая папка проекта")
    parser.add_argument("-o", "--output", default="STRUCTURE.md", help="имя выходного файла")
    parser.add_argument("-i", "--ignore", action="append", default=[],
                        help="доп. шаблон исключения (можно несколько раз)")
    args = parser.parse_args()

    root = Path(args.root).resolve()
    if not root.is_dir():
        raise SystemExit(f"Не папка: {root}")
    out_path = root / args.output
    patterns = DEFAULT_IGNORE + args.ignore

    tree = [root.name + "/"] + build_tree(root, patterns, out_path)
    content = (
        f"# Структура проекта {root.name}\n\n"
        "```text\n" + "\n".join(tree) + "\n```\n"
    )
    out_path.write_text(content, encoding="utf-8")
    print(f"Записано: {out_path} ({len(tree)} строк)")


if __name__ == "__main__":
    main()
