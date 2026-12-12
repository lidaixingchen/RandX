"""将 README 的仓库相对链接映射到本次文档构建的提交。"""

import argparse
from html import unescape
import os
from pathlib import Path
import re
import sys
from urllib.parse import quote, unquote, urlsplit


INLINE = re.compile(r"(?P<code>`[^`]*`)|(?P<label>\[[^\]]+\])\((?P<url>[^\s()]+)\)")


def render_readme(text: str, root: Path, repository: str, revision: str) -> tuple[str, set[str]]:
    links: set[str] = set()

    def rewrite(match: re.Match[str]) -> str:
        if match["code"]:
            return match[0]
        url = urlsplit(match["url"])
        if url.scheme or url.netloc or not url.path or url.path.startswith("/"):
            return match[0]
        path = Path(unquote(url.path))
        target = root / path
        if not target.exists():
            raise ValueError(f"README 链接目标不存在 {path}")
        kind = "tree" if target.is_dir() else "blob"
        address = f"{repository}/{kind}/{revision}/{quote(path.as_posix())}"
        if url.query:
            address += "?" + url.query
        if url.fragment:
            address += "#" + quote(unquote(url.fragment))
        links.add(address)
        return f"{match['label']}({address})"

    lines = []
    fence = ""
    for line in text.splitlines(keepends=True):
        stripped = line.lstrip()
        if fence:
            if stripped.rstrip() == fence:
                fence = ""
        elif marker := re.match(r"`{3,}|~{3,}", stripped):
            fence = marker[0]
        else:
            line = INLINE.sub(rewrite, line)
        lines.append(line)
    return "".join(lines), links


def check_links(html: str, expected: set[str]) -> None:
    actual = {unescape(url) for url in re.findall(r'<a\b[^>]*\bhref="([^"]+)"', html)}
    missing = expected - actual
    if missing:
        raise ValueError("文档首页缺少仓库链接\n" + "\n".join(sorted(missing)))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("readme", type=Path)
    parser.add_argument("--check", type=Path, help="核对生成的 HTML 首页")
    args = parser.parse_args()
    repository = f"{os.environ['GITHUB_SERVER_URL']}/{os.environ['GITHUB_REPOSITORY']}"
    text, links = render_readme(
        args.readme.read_text(encoding="utf-8"), args.readme.parent, repository, os.environ["GITHUB_SHA"]
    )
    if args.check:
        check_links(args.check.read_text(encoding="utf-8"), links)
        print(f"文档首页已包含全部 {len(links)} 个仓库链接。")
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
