"""Run against the extension in the build directory passed on the command line."""

import importlib.util
from pathlib import Path
import sys
import sysconfig
import unittest


build_dir = Path(sys.argv.pop(1)).resolve()
extension = build_dir / ("pltxt2htm" + sysconfig.get_config_var("EXT_SUFFIX"))
spec = importlib.util.spec_from_file_location("pltxt2htm", str(extension))
pltxt2htm = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pltxt2htm)


class BindingTests(unittest.TestCase):
    def test_version(self):
        self.assertIsInstance(pltxt2htm.__version__, tuple)
        self.assertEqual(len(pltxt2htm.__version__), 3)
        self.assertTrue(all(isinstance(part, int) for part in pltxt2htm.__version__))

    def test_common_positional_and_keyword(self):
        text = "<b>\u4f60\u597d \U0001f600</b>"
        expected = "<strong>\u4f60\u597d&nbsp;\U0001f600</strong>"
        self.assertEqual(pltxt2htm.common_parser(text), expected)
        self.assertEqual(pltxt2htm.common_parser(text=text), expected)
        self.assertEqual(pltxt2htm.common_parser(""), "")

    def test_fixedadv_positional_keyword_and_mixed(self):
        text = "{Project} {Visitor} {Author} {CoAuthors}"
        context = dict(
            host="localhost", project="\u9879\u76ee", visitor="visitor",
            author="author", coauthors="coauthors",
        )
        expected = "\u9879\u76ee&nbsp;visitor&nbsp;author&nbsp;coauthors"
        self.assertEqual(pltxt2htm.fixedadv_parser(text, *context.values()), expected)
        self.assertEqual(pltxt2htm.fixedadv_parser(text=text, **context), expected)
        remaining = {key: value for key, value in context.items() if key != "host"}
        self.assertEqual(pltxt2htm.fixedadv_parser(text, context["host"], **remaining), expected)

    def test_missing_duplicate_and_unknown_arguments(self):
        calls = (
            lambda: pltxt2htm.common_parser(),
            lambda: pltxt2htm.common_parser("text", "extra"),
            lambda: pltxt2htm.common_parser("text", text="duplicate"),
            lambda: pltxt2htm.common_parser(unknown="text"),
            lambda: pltxt2htm.fixedadv_parser("text", "host", "project", "visitor", "author"),
            lambda: pltxt2htm.fixedadv_parser(
                "text", "host", "project", "visitor", "author", "coauthors", unknown="extra",
            ),
            lambda: pltxt2htm.fixedadv_parser(
                "text", "host", "project", "visitor", "author", "coauthors", text="duplicate",
            ),
        )
        for call in calls:
            with self.subTest(call=call), self.assertRaises(TypeError):
                call()

    def test_invalid_strings_and_error_recovery(self):
        invalid = (
            (None, TypeError), (1, TypeError), (b"text", TypeError),
            ("a\0b", ValueError), ("\ud800", UnicodeEncodeError),
        )
        for value, error in invalid:
            with self.subTest(value=value), self.assertRaises(error):
                pltxt2htm.common_parser(value)
            for index in range(6):
                arguments = ["text", "host", "project", "visitor", "author", "coauthors"]
                arguments[index] = value
                with self.subTest(value=value, index=index), self.assertRaises(error):
                    pltxt2htm.fixedadv_parser(*arguments)
            self.assertEqual(pltxt2htm.common_parser("ok"), "ok")


if __name__ == "__main__":
    unittest.main()
