"""PR guard reporting with the two token permission levels used by Actions."""
import importlib.util
import io
import json
import tempfile
import unittest
from contextlib import ExitStack
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch


class GuardReportTests(unittest.TestCase):
    def setUp(self):
        path = Path(__file__).resolve().parents[1] / ".github" / "pr_guard.py"
        spec = importlib.util.spec_from_file_location("pr_guard", path)
        self.guard = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.guard)
        stack = ExitStack()
        self.addCleanup(stack.close)
        directory = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        self.event = directory / "event.json"
        self.summary = directory / "summary.md"
        self.guard.os = SimpleNamespace(environ={
            "PR_NUMBER": "7", "GITHUB_TOKEN": "test",
            "GITHUB_EVENT_PATH": str(self.event), "GITHUB_STEP_SUMMARY": str(self.summary),
        })
        self.urlopen = stack.enter_context(patch("urllib.request.urlopen"))
        self.guard.open_claims = lambda: [{"number": 3, "target": "example"}]
        self.guard.files_for_claim = lambda target: {"build/units.json"}
        self.guard.api = {
            "/pulls/7/files?per_page=100": [
                {"filename": "build/units.json", "patch": '+ "address": "0x00401234"'}],
            "/pulls/7": {"body": ""},
        }.__getitem__

    def run_guard(self, head_id):
        pull = {"base": {"repo": {"id": 1}}, "head": {"repo": {"id": head_id}}}
        self.event.write_text(json.dumps({"pull_request": pull}), encoding="utf-8")
        self.guard.main()

    def test_fork_keeps_warnings_without_comment_access(self):
        self.summary.write_text("Earlier summary\n", encoding="utf-8")
        self.run_guard(2)
        self.urlopen.assert_not_called()
        report = self.summary.read_text(encoding="utf-8")
        self.assertTrue(report.startswith("Earlier summary\n"))
        self.assertIn("0x00401234", report)
        self.assertIn("#3 (example) also touches build/units.json", report)

    def test_same_repository_still_posts_comment(self):
        self.urlopen.return_value.__enter__.side_effect = [io.BytesIO(b"[]"), SimpleNamespace(status=201)]
        self.run_guard(1)
        req = self.urlopen.call_args.args[0]
        self.assertEqual(req.get_method(), "POST")
        self.assertIn("0x00401234", json.loads(req.data)["body"])
        self.assertFalse(self.summary.exists())

    def test_comment_failures_are_not_swallowed(self):
        self.urlopen.return_value.__enter__.side_effect = [io.BytesIO(b"[]"), PermissionError("denied")]
        with self.assertRaises(PermissionError):
            self.run_guard(1)
