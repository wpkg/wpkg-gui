"""Check legacy target defaults without requiring Windows headers or MFC."""

import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
HEADERS = (
    ROOT / "Sources/wpkginst/stdafx.h",
    ROOT / "Sources/wpkglogon/targetver.h",
)


class TargetVersionsTest(unittest.TestCase):
    def test_windows_xp_defaults_remain_overrideable(self):
        for path in HEADERS:
            text = path.read_text(encoding="utf-8")
            for macro in ("WINVER", "_WIN32_WINNT"):
                with self.subTest(path=path.name, macro=macro):
                    pattern = rf"#ifndef\s+{macro}\s*\n#define\s+{macro}\s+0x0501\b"
                    self.assertRegex(text, re.compile(pattern))


if __name__ == "__main__":
    unittest.main()
