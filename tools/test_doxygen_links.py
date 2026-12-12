"""验证文档首页中的仓库链接及其发布结果。"""

from pathlib import Path
import tempfile
import unittest
from urllib.parse import unquote

from doxygen_links import check_links, render_readme


class DoxygenLinksTests(unittest.TestCase):
    def setUp(self) -> None:
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        (self.root / "docs").mkdir()
        (self.root / "docs" / "连续随机流.md").touch()
        self.repo = "https://example.org/owner/library"
        self.revision = "release"

    def render(self, text: str) -> tuple[str, set[str]]:
        return render_readme(text, self.root, self.repo, self.revision)

    def test_repository_files_directories_and_anchors(self) -> None:
        text = "[`next_id()`](docs/连续随机流.md#恢复分配) · [文档](docs/)\n"
        rendered, links = self.render(text)
        file_url = f"{self.repo}/blob/{self.revision}/docs/连续随机流.md#恢复分配"
        directory_url = f"{self.repo}/tree/{self.revision}/docs"
        self.assertEqual(unquote(rendered), f"[`next_id()`]({file_url}) · [文档]({directory_url})\n")
        self.assertEqual({unquote(link) for link in links}, {file_url, directory_url})

    def test_examples_and_external_references_keep_their_text(self) -> None:
        text = (
            "[目录](#目录) [外部](https://example.org/docs/) [站点](/guide)\n"
            "`[示例](example.cpp)`\n"
            "```cpp\n[源码](example.cpp)\n```\n"
            "~~~\n[源码](sample.cpp)\n~~~\n"
        )
        self.assertEqual(self.render(text), (text, set()))

    def test_source_target_must_exist(self) -> None:
        with self.assertRaisesRegex(ValueError, "sample.cpp"):
            self.render("[示例](sample.cpp)")

    def test_encoded_path_and_html_query_parameters(self) -> None:
        (self.root / "docs" / "test file.md").touch()
        rendered, links = self.render("[文档](docs/test%20file.md?a=one&b=two#intro)")
        url = f"{self.repo}/blob/{self.revision}/docs/test%20file.md?a=one&b=two#intro"
        self.assertEqual(rendered, f"[文档]({url})")
        check_links(f'<a href="{url.replace("&", "&amp;")}">文档</a>', links)

    def test_rendered_page_must_link_every_target(self) -> None:
        links = {"https://example.org/a", "https://example.org/b"}
        html = '<a href="https://example.org/a">甲</a> https://example.org/b'
        with self.assertRaisesRegex(ValueError, "https://example.org/b"):
            check_links(html, links)
        check_links(html + '<a href="https://example.org/b">乙</a>', links)


if __name__ == "__main__":
    unittest.main()
