"""
Mirrors projectsunrise.dev/docs/ and /guides/ into Markdown: one file per page, images in _images.

Usage, from the repository root:

    python tools/mirror_docs.py website-docs

Needs Python 3.11+, BeautifulSoup (`pip install beautifulsoup4`) and pandoc on PATH. The
`reference`, `guides` and `_images` folders under the output are replaced; other files, such as
its README.md, are kept. A second argument names a folder to save each page's raw HTML in.
"""
import posixpath
import re
import shutil
import subprocess
import sys
import time
import urllib.parse
import urllib.request
from pathlib import Path

from bs4 import BeautifulSoup

BASE = "https://projectsunrise.dev"
# Site section -> folder in the backup.
SECTIONS = {"/docs/": "reference", "/guides/": "guides"}
out = Path(sys.argv[1])
raw = Path(sys.argv[2]) if len(sys.argv) > 2 else None
for folder in (*SECTIONS.values(), "_images"):
    shutil.rmtree(out / folder, ignore_errors=True)


def fetch(path: str) -> bytes:
    request = urllib.request.Request(BASE + path, headers={"User-Agent": "docs-backup"})
    for attempt in range(4):
        try:
            with urllib.request.urlopen(request, timeout=30) as response:
                return response.read()
        except Exception:
            if attempt == 3:
                raise
            time.sleep(2 ** attempt)


def section_of(path: str) -> str | None:
    return next((root for root in SECTIONS if path.startswith(root)), None)


def local_md(path: str) -> str:
    """/docs/ -> reference/README.md, /docs/a/ -> reference/a/README.md, /docs/a/b/ -> reference/a/b.md"""
    root = section_of(path)
    parts = [SECTIONS[root]] + [p for p in path[len(root):].split("/") if p]
    if len(parts) <= 2:
        return "/".join(parts) + "/README.md"
    return "/".join(parts[:-1]) + f"/{parts[-1]}.md"


def relative(target: str, source: str) -> str:
    """Link from the file `source` to the file `target`, both relative to the output root."""
    return posixpath.relpath(target, posixpath.dirname(source) or ".")


pages: dict[str, str] = {}
queue = list(SECTIONS)
images: set[str] = set()
while queue:
    path = queue.pop(0)
    if path in pages:
        continue
    html = fetch(path).decode("utf-8")
    pages[path] = html
    if raw is not None:
        (raw / (local_md(path).replace("/", "__") + ".html")).write_text(html, encoding="utf-8")
    for href in re.findall(r'href=["\']?([^"\' >]+)', html):
        href = urllib.parse.urljoin(path, href.split("#")[0])
        if section_of(href) and href.endswith("/") and href not in pages and href not in queue:
            queue.append(href)
    time.sleep(0.2)

for path, html in pages.items():
    target = local_md(path)
    soup = BeautifulSoup(html, "html.parser")
    article = soup.select_one("article.docs-content")
    if article is None:
        print("no article:", path)
        continue
    for pager in article.select("nav.docs-pager"):
        pager.decompose()
    # Chroma code blocks: keep the text and the language only.
    for block in article.select("div.highlight"):
        code = block.find("code")
        language = (code.get("data-lang") if code else None) or ""
        text = code.get_text() if code else block.get_text()
        pre = soup.new_tag("pre")
        new_code = soup.new_tag("code", attrs={"class": language} if language else {})
        new_code.string = text
        pre.append(new_code)
        block.replace_with(pre)
    for anchor in article.select("a[href]"):
        href = anchor["href"]
        full, _, fragment = urllib.parse.urljoin(path, href).partition("#")
        if section_of(full) and full.endswith("/") and full in pages:
            link = relative(local_md(full), target)
            anchor["href"] = link + (f"#{fragment}" if fragment else "")
        elif full.startswith("/"):
            anchor["href"] = BASE + full + (f"#{fragment}" if fragment else "")
    # Cards are one link wrapping a heading and text: link the heading, keep the text plain.
    for card in article.select("a[href]"):
        heading = card.find(["h1", "h2", "h3", "h4"])
        if heading is None:
            continue
        link = soup.new_tag("a", href=card["href"])
        link.string = heading.get_text(strip=True)
        heading.clear()
        heading.append(link)
        for arrow in card.find_all(string=lambda text: text.strip() == "Open section →"):
            arrow.extract()
        card.unwrap()
    for image in article.select("img[src]"):
        src = urllib.parse.urljoin(path, image["src"])
        if src.startswith("/"):
            images.add(src)
            image["src"] = relative("_images" + src, target)
    for heading_anchor in article.select("a.heading-anchor, a.anchor"):
        heading_anchor.decompose()
    markdown = subprocess.run(
        ["pandoc", "-f", "html", "-t", "gfm-raw_html", "--wrap=none"],
        input=str(article), capture_output=True, text=True, check=True,
    ).stdout
    markdown = re.sub(r"^(Open section|Read more) →\n\n?", "", markdown, flags=re.M)
    markdown = re.sub(r"^``` (\S+)$", r"```\1", markdown, flags=re.M)
    header = f"<!-- Backup of {BASE}{path} -->\n\n"
    destination = out / target
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(header + markdown.strip() + "\n", encoding="utf-8")

for src in sorted(images):
    destination = out / "_images" / src.lstrip("/")
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_bytes(fetch(src))

print(f"{len(pages)} pages, {len(images)} images")
