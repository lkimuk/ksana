#!/usr/bin/env python3
"""Archive WeFlow doc articles from the bundled single-page app."""

from __future__ import annotations

import argparse
from dataclasses import dataclass
import html.parser
import re
import ssl
import sys
import urllib.parse
import urllib.request
from pathlib import Path


DEFAULT_SITE = "https://doc.weflow.top/"


@dataclass(frozen=True)
class Article:
    id: str
    title: str
    subtitle: str
    markdown: str


class AssetParser(html.parser.HTMLParser):
    def __init__(self) -> None:
        super().__init__()
        self.scripts: list[str] = []
        self.stylesheets: list[str] = []

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        values = dict(attrs)
        if tag == "script" and values.get("type") == "module" and values.get("src"):
            self.scripts.append(values["src"] or "")
        if tag == "link" and values.get("rel") == "stylesheet" and values.get("href"):
            self.stylesheets.append(values["href"] or "")


def fetch_text(url: str, insecure_tls: bool) -> str:
    context = ssl._create_unverified_context() if insecure_tls else None
    with urllib.request.urlopen(url, context=context, timeout=45) as response:
        charset = response.headers.get_content_charset() or "utf-8"
        return response.read().decode(charset, errors="replace")


def read_template_literal(source: str, start: int) -> tuple[str, int]:
    if source[start] != "`":
        raise ValueError("template literal must start with a backtick")

    out: list[str] = []
    i = start + 1
    while i < len(source):
        ch = source[i]
        if ch == "`":
            return "".join(out), i + 1
        if ch == "\\":
            if i + 1 >= len(source):
                out.append(ch)
                i += 1
                continue
            nxt = source[i + 1]
            if nxt in ("`", "\\", "$"):
                out.append(nxt)
            elif nxt == "n":
                out.append("\n")
            elif nxt == "r":
                out.append("\r")
            elif nxt == "t":
                out.append("\t")
            else:
                out.append(ch)
                out.append(nxt)
            i += 2
            continue
        out.append(ch)
        i += 1

    raise ValueError("unterminated template literal")


def extract_markdown_articles(bundle: str) -> list[Article]:
    articles: list[Article] = []
    pattern = re.compile(r"\b([A-Za-z_$][\w$]*)\s*=\s*`")

    for match in pattern.finditer(bundle):
        body, _ = read_template_literal(bundle, match.end() - 1)
        if not body.startswith("---\n") or "\nid:" not in body[:300]:
            continue

        meta = parse_frontmatter(body)
        if "id" not in meta or "title" not in meta:
            continue

        articles.append(
            Article(
                id=meta["id"],
                title=meta["title"],
                subtitle=meta.get("subtitle", ""),
                markdown=body.rstrip() + "\n",
            )
        )

    return articles


def parse_frontmatter(markdown: str) -> dict[str, str]:
    end = markdown.find("\n---", 4)
    if end == -1:
        return {}

    meta: dict[str, str] = {}
    for line in markdown[4:end].splitlines():
        if ":" not in line:
            continue
        key, value = line.split(":", 1)
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] == '"':
            value = value[1:-1]
        meta[key.strip()] = value
    return meta


def slugify(value: str) -> str:
    value = value.strip().lower()
    value = re.sub(r"[^\w\u4e00-\u9fff.-]+", "-", value)
    value = re.sub(r"-+", "-", value).strip("-")
    return value or "article"


def normalize_newlines(value: str) -> str:
    return value.replace("\r\n", "\n").replace("\r", "\n")


def write_text_lf(path: Path, value: str) -> None:
    with path.open("w", encoding="utf-8", newline="\n") as output:
        output.write(normalize_newlines(value))


def write_archive(
    output_dir: Path,
    site_url: str,
    app_url: str,
    css_url: str | None,
    insecure_tls: bool,
    html_text: str,
    bundle_text: str,
    articles: list[Article],
) -> None:
    output_dir.mkdir(parents=True, exist_ok=True)
    assets_dir = output_dir / "assets"
    assets_dir.mkdir(exist_ok=True)

    write_text_lf(assets_dir / "index.html", html_text)
    write_text_lf(assets_dir / Path(urllib.parse.urlparse(app_url).path).name, bundle_text)

    if css_url:
        css_text = fetch_text(css_url, insecure_tls=insecure_tls)
        write_text_lf(assets_dir / Path(urllib.parse.urlparse(css_url).path).name, css_text)

    lines = [
        "# WeFlow 文章归档",
        "",
        f"- Source: {site_url}",
        f"- App bundle: {app_url}",
        f"- Articles: {len(articles)}",
        "",
        "## Articles",
        "",
    ]

    for index, article in enumerate(articles, start=1):
        file_name = f"{index:02d}-{slugify(article.id)}.md"
        path = output_dir / file_name
        write_text_lf(path, article.markdown)
        subtitle = f" - {article.subtitle}" if article.subtitle else ""
        lines.append(f"{index}. [{article.title}]({file_name}){subtitle}")

    write_text_lf(output_dir / "README.md", "\n".join(lines) + "\n")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--site", default=DEFAULT_SITE, help="WeFlow documentation site URL")
    parser.add_argument(
        "--output",
        default="docs/weflow-archive",
        help="Directory where archived Markdown files are written",
    )
    parser.add_argument(
        "--strict-tls",
        action="store_true",
        help="Use normal TLS verification instead of the compatibility downloader",
    )
    args = parser.parse_args()

    site_url = args.site if args.site.endswith("/") else args.site + "/"
    insecure_tls = not args.strict_tls
    html_text = fetch_text(site_url, insecure_tls=insecure_tls)

    assets = AssetParser()
    assets.feed(html_text)
    if not assets.scripts:
        raise RuntimeError("could not find the module script in the site HTML")

    app_url = urllib.parse.urljoin(site_url, assets.scripts[0])
    css_url = urllib.parse.urljoin(site_url, assets.stylesheets[0]) if assets.stylesheets else None

    bundle_text = fetch_text(app_url, insecure_tls=insecure_tls)
    articles = extract_markdown_articles(bundle_text)
    if not articles:
        raise RuntimeError("no Markdown articles were found in the app bundle")

    write_archive(
        Path(args.output),
        site_url,
        app_url,
        css_url,
        insecure_tls,
        html_text,
        bundle_text,
        articles,
    )

    print(f"archived {len(articles)} articles into {args.output}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:
        print(f"download_weflow_articles.py: {error}", file=sys.stderr)
        raise SystemExit(1)
