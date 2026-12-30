"""Fast controls of the report and scratch directory rules, no private inputs."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import offline_suite as suite
from pack_output import destination


class SuiteTests(unittest.TestCase):
    def setUp(self):
        suite.OUT.mkdir(exist_ok=True)
        temp = TemporaryDirectory(dir=suite.OUT)
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name)
        self.data = {"sample": {"status": "PASS", "seconds": 1.0, "coverage": ["a", "b"]}}

    def save(self, n, data, drift=False):
        folder = self.path / str(n)
        folder.mkdir()
        return suite.report(folder, data, {}, {"a": "2"} if drift else {})

    def test_baseline(self):
        self.assertTrue(self.save(1, self.data))
        for index, state in enumerate(("FAIL", "BLOCKED"), 2):
            self.assertFalse(self.save(index, {"sample": {"status": state, "seconds": 0}}))
        self.assertFalse(self.save(4, self.data, True))
        self.assertFalse(self.save(5, {}))
        self.data["sample"]["coverage"] = ["a", "c"]
        self.assertFalse(self.save(6, self.data))
        record = json.loads((self.path / "6/report.json").read_text("utf-8"))
        self.assertEqual(record["missing_cases"], {"sample": ["b"]})
        self.assertEqual(json.loads((self.path/"last-pass.json").read_text("utf-8"))["run"], "1")
        self.data["sample"]["coverage"].append("b")
        self.assertTrue(self.save(7, self.data))

    def test_ctest(self):
        file = self.path / "cases.xml"
        row = '<testcase name="case" status="run"/>'
        for invalid in ("", row*2, row.replace("run", "notrun"), row.replace("case\"", "other\""),
                        row.replace("/>", "><skipped/></testcase>"), row.replace("/>", "><failure/></testcase>")):
            file.write_text("<testsuite>"+invalid+"</testsuite>", "utf-8")
            with self.assertRaises(ValueError):
                suite.tests(file, {"case"})
        file.write_text("<testsuite>"+row+"</testsuite>", "utf-8")
        self.assertEqual(suite.tests(file, {"case"}), ["case"])
        self.assertEqual(len(suite.INTEROP), 92)

    def test_scratch(self):
        original = self.path / "Existing"
        original.mkdir()
        other = self.path / "suite-scratch"
        other.mkdir()
        with patch("sys.argv", ["check", "--scratch", str(original)]):
            with self.assertRaises(ValueError):
                destination(original)
        with patch("sys.argv", ["check", "--scratch", str(other)]):
            self.assertEqual(destination(original), other / original.name)
            with self.assertRaises(FileExistsError):
                destination(original)
        self.assertEqual(list(original.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
