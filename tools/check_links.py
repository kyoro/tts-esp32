#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Checks the links between the files of this repository, with their anchors."""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent


def anchors(path):
    found = set()
    for title in re.findall(r"^#+ (.+)$", path.read_text(), re.M):
        title = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", title).strip().lower()
        found.add(re.sub(r"[^\w\- ]", "", title).replace(" ", "-"))
    return found


bad = []
pages = [p for p in root.rglob("*") if p.suffix in (".md", ".html") and not {".pio", "build", "managed_components"} & set(p.parts)]
for page in pages:
    text = re.sub(r"```.*?```", "", page.read_text(), flags=re.S)
    for link in re.findall(r"\]\(([^)\s]+)\)|(?:src|href)=\"([^\"]+)\"", text):
        link = (link[0] or link[1]).replace("https://github.com/kyoro/tts-esp32/blob/main/", f"{root}/")
        if re.match(r"\w+:", link):
            continue
        name, _, anchor = link.partition("#")
        target = (page.parent / name).resolve() if name else page
        if not target.exists():
            bad.append(f"{page.relative_to(root)}: {link}")
        elif anchor and anchor not in anchors(target):
            bad.append(f"{page.relative_to(root)}: no heading for {link}")
print("\n".join(bad) or f"{len(pages)} pages, all links found")
sys.exit(bool(bad))
