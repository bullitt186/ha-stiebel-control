"""Credits under [Unreleased] in CHANGELOG.md name the contributor by handle (AGENTS.md, Documentation).

Offline, so it cannot tell whether an entry without any credit came from an outside contributor.
Run: python3 -m unittest discover -s tests -p 'test_check_*.py'
"""
import re
import unittest
from pathlib import Path

CHANGELOG = Path(__file__).resolve().parent.parent / "CHANGELOG.md"


def credits_without_handle(text: str) -> list[str]:
    """Every "thanks to ..." of the text that is not followed by an @handle."""
    return [" ".join(m.group(0).split()) for m in re.finditer(r"thanks\s+to\b(?!\s+@\w).{0,30}", text, re.I | re.S)]


def unreleased(changelog: str) -> str:
    return re.split(r"^## ", changelog.split("## [Unreleased]", 1)[1], maxsplit=1, flags=re.M)[0]


class ChangelogCreditsTest(unittest.TestCase):
    def test_credit_without_handle_is_found(self) -> None:
        self.assertEqual(len(credits_without_handle("(#1, thanks to the reporter).")), 1)
        self.assertEqual(len(credits_without_handle("(#1, Thanks\n  to someone).")), 1)
        self.assertEqual(credits_without_handle("(#1, thanks to\n  @some-one, #2)."), [])

    def test_only_unreleased_is_read(self) -> None:
        self.assertEqual(unreleased("## [Unreleased]\n### Added\nnew\n## [1.0.0]\nold\n"), "\n### Added\nnew\n")

    def test_unreleased_credits_name_a_handle(self) -> None:
        self.assertEqual(credits_without_handle(unreleased(CHANGELOG.read_text(encoding="utf-8"))), [])


if __name__ == "__main__":
    unittest.main()
