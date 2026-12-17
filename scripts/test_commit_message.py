from __future__ import annotations

import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).resolve().parents[1] / ".githooks" / "check_commit_message.py"
SPEC = importlib.util.spec_from_file_location("check_commit_message", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
check_commit_message = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(check_commit_message)


class CommitTraceabilityTests(unittest.TestCase):
    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory(prefix="commit-traceability-")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.git("init", "-q")
        self.git("config", "user.name", "Traceability Test")
        self.git("config", "user.email", "traceability@example.invalid")
        self.git("config", "core.hooksPath", ".unused-hooks")
        self.policy_data = {
            "schema_version": 1,
            "requirements": ["docs/requirements.md"],
            "change_requests": ["docs/changes.md"],
            "exception_categories": ["maintenance"],
        }
        self.policy_path = self.root / ".githooks" / "traceability.json"
        self.write_policy()
        self.requirements = self.root / "docs" / "requirements.md"
        self.requirements.parent.mkdir()
        self.requirements.write_text(
            "# Requirements\n\n### SYS-001 - Persist logs\n\n- Status: Approved\n\n"
            "### SUB-STORAGE-001 - Store completed logs\n\n- Status: Approved\n",
            encoding="utf-8",
        )
        (self.root / "docs" / "changes.md").write_text(
            "# Changes\n\n### ENG-247 - Update runner\n\n- Status: Approved\n- Category: maintenance\n",
            encoding="utf-8",
        )
        self.git("add", ".")
        self.git("commit", "-qm", "legacy baseline without traceability")
        self.base = self.git("rev-parse", "HEAD").strip()
        (self.root / "storage.txt").write_text("implementation\n", encoding="utf-8")
        self.git("add", "storage.txt")

    def git(self, *arguments: str) -> str:
        return subprocess.run(
            ["git", "-C", str(self.root), *arguments], capture_output=True, text=True, check=True,
        ).stdout

    def write_policy(self) -> None:
        self.policy_path.parent.mkdir(exist_ok=True)
        self.policy_path.write_text(json.dumps(self.policy_data), encoding="utf-8")

    def run_checker(self, *arguments: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [sys.executable, str(SCRIPT), *arguments], cwd=self.root,
            capture_output=True, text=True, check=False,
        )

    def lint(self, text: str) -> list[str]:
        return check_commit_message.lint_traceability(
            text, check_commit_message.load_policy(self.policy_path),
            self.root, "", check_commit_message.changed_paths(self.root),
        )

    def test_accepts_exact_ids_and_other_git_trailers(self) -> None:
        self.assertEqual(self.lint(
            "fix(storage): preserve logs\n\nDetails.\n\n"
            "Requirement: SUB-STORAGE-001\nRequirement: SYS-001\n"
            "BREAKING CHANGE: remove old format\nCo-authored-by: Test <test@example.invalid>\n"
        ), [])

    def test_rejects_body_mentions_unknown_and_duplicate_ids(self) -> None:
        for footer in (
            "Requirement: SYS-001\n\nThis is body prose, not a trailer.",
            "Requirement: SYS-999",
            "Requirement: SYS-001, SUB-STORAGE-001",
            "Requirement: SYS-001\nRequirement: SYS-001",
            "Requirement: sys-001",
        ):
            with self.subTest(footer=footer):
                self.assertTrue(self.lint(f"fix: preserve logs\n\n{footer}\n"))

    def test_implementation_uses_staged_status_not_unstaged_approval(self) -> None:
        for status in ("Proposed", "Deprecated"):
            self.requirements.write_text(
                f"### SYS-001 - Persist logs\n\n- Status: {status}\n", encoding="utf-8",
            )
            self.git("add", "docs/requirements.md")
            self.requirements.write_text(
                "### SYS-001 - Persist logs\n\n- Status: Approved\n", encoding="utf-8",
            )
            with self.subTest(status=status):
                self.assertTrue(self.lint("fix: preserve logs\n\nRequirement: SYS-001\n"))

    def test_only_requirement_changes_allow_drafting_and_deprecation(self) -> None:
        self.git("restore", "--staged", "storage.txt")
        for status in ("Proposed", "Deprecated"):
            self.requirements.write_text(
                f"### SYS-001 - Persist logs\n\n- Status: {status}\n", encoding="utf-8",
            )
            self.git("add", "docs/requirements.md")
            with self.subTest(status=status):
                self.assertEqual(self.lint("docs: revise requirement\n\nRequirement: SYS-001\n"), [])
        (self.root / "docs" / "index.md").write_text("# Index\n", encoding="utf-8")
        self.git("add", "docs/index.md")
        self.assertTrue(self.lint("docs: revise requirement\n\nRequirement: SYS-001\n"))

    def test_exceptions_resolve_approved_matching_records(self) -> None:
        message = "ci: update runner\n\nTraceability-Exception: maintenance\nChange-Request: ENG-247\n"
        self.assertEqual(self.lint(message), [])
        for invalid in (
            message.replace("maintenance", "unrestricted"),
            message.replace("ENG-247", "ENG-999"),
            message.replace("Change-Request: ENG-247", ""),
            message + "Change-Request: ENG-247\n",
            message + "Requirement: SYS-001\n",
        ):
            with self.subTest(message=invalid):
                self.assertTrue(self.lint(invalid))
        for fields in (
            "- Status: Proposed\n- Category: maintenance\n",
            "- Status: Approved\n- Category: documentation\n",
        ):
            (self.root / "docs" / "changes.md").write_text(
                f"### ENG-247 - Update runner\n\n{fields}", encoding="utf-8",
            )
            self.git("add", "docs/changes.md")
            self.assertTrue(self.lint(message))

    def test_records_exclude_examples_and_reject_duplicate_definitions(self) -> None:
        self.requirements.write_text(
            "# Requirements\n\n```markdown\n### SYS-999 - Fake\n\n- Status: Approved\n```\n\n"
            "<!--\n### SYS-998 - Fake\n\n- Status: Approved\n-->\n\n"
            "### SYS-001 - Persist logs\n\n- Status: Approved\n", encoding="utf-8",
        )
        self.git("add", "docs/requirements.md")
        for identifier in ("SYS-999", "SYS-998"):
            self.assertTrue(self.lint(f"fix: preserve logs\n\nRequirement: {identifier}\n"))
        with self.requirements.open("a", encoding="utf-8") as stream:
            stream.write("\n### SYS-001 - Duplicate\n\n- Status: Approved\n")
        self.git("add", "docs/requirements.md")
        with self.assertRaisesRegex(ValueError, "duplicate record ID"):
            self.lint("fix: preserve logs\n\nRequirement: SYS-001\n")

    def test_policy_rejects_invalid_shape_unsafe_paths_and_partial_exceptions(self) -> None:
        for overrides in (
            {"requirements": []}, {"requirements": ["../requirements.md"]},
            {"requirements": ["C:/requirements.md"]}, {"requirements": ["docs\\requirements.md"]},
            {"requirements": ["docs/requirements.md", "docs/requirements.md"]},
            {"change_requests": []}, {"exception_categories": ["Not-a-category"]},
            {"schema_version": True}, {"extra": "ignored?"},
        ):
            with self.subTest(overrides=overrides):
                self.policy_path.write_text(json.dumps(self.policy_data | overrides), encoding="utf-8")
                with self.assertRaises(ValueError):
                    check_commit_message.load_policy(self.policy_path)

    def test_cli_autodetects_policy_and_never_exempts_generated_messages(self) -> None:
        message_file = self.root / "message.txt"
        for subject in ("fix: preserve logs", "Merge branch 'feature'", 'Revert "fix"', "fixup! fix: preserve logs"):
            message_file.write_text(subject + "\n", encoding="utf-8")
            result = self.run_checker(str(message_file))
            self.assertEqual(result.returncode, 1, result.stderr)
            self.assertIn("Requirement:", result.stderr)
        message_file.write_text("fix: preserve logs\n\nRequirement: SYS-001\n", encoding="utf-8")
        self.assertEqual(self.run_checker(str(message_file)).returncode, 0)
        missing = self.run_checker(str(message_file), "--policy", "absent.json")
        self.assertEqual(missing.returncode, 2)

    def test_summary_supplies_only_referenced_staged_records_for_review(self) -> None:
        message = self.root / "message.txt"
        message.write_text("fix: preserve logs\n\nRequirement: SYS-001\n", encoding="utf-8")
        self.requirements.write_text("unstaged, invalid requirements\n", encoding="utf-8")
        result = self.run_checker(str(message), "--summary")
        self.assertEqual(result.returncode, 0, result.stderr)
        context = json.loads(result.stdout.split("Staged traceability context:\n", 1)[1])
        self.assertEqual(set(context["referenced_records"]), {"SYS-001"})
        self.assertEqual(context["referenced_records"]["SYS-001"]["title"], "Persist logs")
        self.assertEqual(context["referenced_records"]["SYS-001"]["status"], "Approved")

    @unittest.skipUnless(shutil.which("sh"), "POSIX sh is unavailable")
    def test_hook_enforces_policy_and_passes_full_trace_context_to_runner(self) -> None:
        hooks = self.root / ".githooks"
        shutil.copy2(SCRIPT, hooks / SCRIPT.name)
        shutil.copy2(SCRIPT.parent / "commit-msg", hooks / "commit-msg")
        message = self.root / "message.txt"
        message.write_text("fix: preserve logs\n", encoding="utf-8")
        (self.root / "agent.md").write_text("Review the full message and trace links.\n", encoding="utf-8")
        runner = self.root / "review-runner"
        runner.write_text(
            "#!/bin/sh\ncat > review-input.txt\nprintf 'PASS\\n'\n", encoding="utf-8",
        )
        runner.chmod(0o755)
        environment = os.environ.copy()
        environment.update(AI_REVIEW_CMD="./review-runner", AI_REVIEW_AGENT_FILE="agent.md")
        environment.pop("PYTHON", None)
        arguments = ["sh", ".githooks/commit-msg", "message.txt"]
        invalid = subprocess.run(
            arguments, cwd=self.root, env=environment, capture_output=True, text=True, check=False,
        )
        self.assertNotEqual(invalid.returncode, 0)
        self.assertFalse((self.root / "review-input.txt").exists())
        message.write_text("fix: preserve logs\n\nRequirement: SYS-001\n", encoding="utf-8")
        valid = subprocess.run(
            arguments, cwd=self.root, env=environment, capture_output=True, text=True, check=False,
        )
        self.assertEqual(valid.returncode, 0, valid.stderr)
        prompt = (self.root / "review-input.txt").read_text(encoding="utf-8")
        self.assertIn("Requirement: SYS-001", prompt)
        self.assertIn('"title": "Persist logs"', prompt)
        self.assertIn("Deterministic lint", prompt)

    def test_duplicate_ids_across_registries_and_duplicate_status_fail(self) -> None:
        second = self.root / "docs" / "second.md"
        second.write_text("### SYS-001 - Duplicate\n\n- Status: Approved\n", encoding="utf-8")
        self.policy_data["requirements"] = ["docs/requirements.md", "docs/second.md"]
        self.write_policy()
        self.git("add", "docs/second.md")
        with self.assertRaisesRegex(ValueError, "duplicate record IDs across"):
            self.lint("fix: preserve logs\n\nRequirement: SYS-001\n")
        second.write_text(
            "### SYS-002 - Ambiguous status\n\n- Status: Approved\n- Status: Proposed\n", encoding="utf-8",
        )
        self.git("add", "docs/second.md")
        with self.assertRaisesRegex(ValueError, "duplicate status"):
            self.lint("fix: preserve logs\n\nRequirement: SYS-001\n")

    def test_range_excludes_old_history_and_checks_each_commit_snapshot(self) -> None:
        self.git("commit", "-qm", "fix: preserve logs\n\nRequirement: SYS-001")
        # A later withdrawal must not invalidate an earlier implementation.
        self.requirements.write_text(
            "### SYS-001 - Persist logs\n\n- Status: Deprecated\n", encoding="utf-8",
        )
        self.git("add", "docs/requirements.md")
        self.git("commit", "-qm", "docs: withdraw requirement\n\nRequirement: SYS-001")
        valid = self.run_checker("--base", self.base, "--policy", str(self.policy_path))
        self.assertEqual(valid.returncode, 0, valid.stderr)
        self.assertIn("2 commits checked", valid.stdout)
        (self.root / "storage.txt").write_text("more implementation\n", encoding="utf-8")
        self.git("add", "storage.txt")
        self.git("commit", "-qm", "fix: change logs\n\nRequirement: SYS-001")
        bad_sha = self.git("rev-parse", "HEAD").strip()
        self.requirements.write_text(
            "### SYS-001 - Persist logs\n\n- Status: Approved\n", encoding="utf-8",
        )
        self.git("add", "docs/requirements.md")
        self.git("commit", "-qm", "docs: approve requirement\n\nRequirement: SYS-001")
        invalid = self.run_checker("--base", self.base, "--policy", str(self.policy_path))
        self.assertEqual(invalid.returncode, 1, invalid.stderr)
        self.assertIn(bad_sha, invalid.stderr)
        self.assertIn("Deprecated", invalid.stderr)

    def test_range_includes_merge_commit_and_accepts_explicit_head(self) -> None:
        self.git("commit", "-qm", "fix: preserve logs\n\nRequirement: SYS-001")
        main_head = self.git("rev-parse", "HEAD").strip()
        self.git("checkout", "-qb", "feature")
        (self.root / "feature.txt").write_text("feature\n", encoding="utf-8")
        self.git("add", "feature.txt")
        self.git("commit", "-qm", "feat: add feature\n\nRequirement: SYS-001")
        self.git("checkout", "--detach", main_head)
        self.git("merge", "--no-ff", "feature", "-m", "Merge feature")
        merge_sha = self.git("rev-parse", "HEAD").strip()
        invalid = self.run_checker("--base", self.base, "--head", merge_sha, "--policy", str(self.policy_path))
        self.assertEqual(invalid.returncode, 1, invalid.stderr)
        self.assertIn(merge_sha, invalid.stderr)
        self.assertIn("Requirement:", invalid.stderr)

    def test_missing_registry_missing_history_and_empty_range_fail_explicitly(self) -> None:
        missing_ref = self.run_checker("--base", "nonexistent", "--policy", str(self.policy_path))
        self.assertEqual(missing_ref.returncode, 2)
        empty = self.run_checker("--base", self.base, "--policy", str(self.policy_path))
        self.assertEqual(empty.returncode, 2)
        self.assertIn("no new commits", empty.stderr)
        self.git("rm", "docs/requirements.md")
        self.git("commit", "-qm", "fix: preserve logs\n\nRequirement: SYS-001")
        missing_registry = self.run_checker("--base", self.base, "--policy", str(self.policy_path))
        self.assertEqual(missing_registry.returncode, 2)
        self.assertIn("docs/requirements.md", missing_registry.stderr)

    def test_shallow_history_cannot_produce_a_partial_pass(self) -> None:
        with tempfile.TemporaryDirectory(prefix="traceability-shallow-") as directory:
            clone = Path(directory) / "clone"
            self.git("clone", "--quiet", "--no-local", "--depth", "1", str(self.root), str(clone))
            result = subprocess.run(
                [sys.executable, str(SCRIPT), "--base", self.base, "--policy", ".githooks/traceability.json"],
                cwd=clone, capture_output=True, text=True, check=False,
            )
        self.assertEqual(result.returncode, 2, result.stderr)
        self.assertIn("full history", result.stderr)


class CommitMessageTests(unittest.TestCase):
    def test_accepts_allowed_types_scopes_breaking_markers_and_body(self) -> None:
        for message in (
            "feat(parser): add fallback",
            "perf!: reduce startup time",
            "chore: update maintenance metadata\n\nDetails here.\n\nBREAKING CHANGE: old mode removed",
        ):
            with self.subTest(message=message):
                self.assertEqual(check_commit_message.lint_message(message), [])

    def test_reports_invalid_type_subject_and_body_spacing(self) -> None:
        self.assertIn("unsupported commit type: mystery", check_commit_message.lint_message("mystery: do work"))
        self.assertIn("subject must not end with a period", check_commit_message.lint_message("docs: update guide."))
        self.assertIn(
            "commit body must be separated from the subject by a blank line",
            check_commit_message.lint_message("docs: update guide\nbody"),
        )
        self.assertTrue(any("maximum is 72" in finding for finding in check_commit_message.lint_message(
            "docs: " + ("a" * 70)
        )))

    def test_ignores_git_generated_messages_and_scissors_content(self) -> None:
        self.assertEqual(check_commit_message.lint_message("Merge branch 'feature'"), [])
        self.assertEqual(
            check_commit_message.lint_message(
                "docs: valid subject\n\n# ------------------------ >8 ------------------------\ninvalid body"
            ),
            [],
        )

    def test_staged_summary_handles_renames_deletions_and_spaces(self) -> None:
        with tempfile.TemporaryDirectory(prefix="commit-summary-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            subprocess.run(["git", "-C", str(root), "config", "user.name", "Test"], check=True)
            subprocess.run(["git", "-C", str(root), "config", "user.email", "test@example.invalid"], check=True)
            (root / "old file.txt").write_text("rename content\n", encoding="utf-8")
            (root / "delete me.txt").write_text("delete content\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "."], check=True)
            subprocess.run(["git", "-C", str(root), "commit", "-qm", "test: baseline"], check=True)

            (root / "old file.txt").rename(root / "new file.txt")
            (root / "delete me.txt").unlink()
            (root / "another file.txt").write_text("new content\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "-A"], check=True)

            summary = check_commit_message.staged_change_summary(root)

        self.assertTrue(any(line.startswith("R") and '"old file.txt" -> "new file.txt"' in line for line in summary))
        self.assertIn('D "delete me.txt"', summary)
        self.assertIn('A "another file.txt"', summary)

    @unittest.skipUnless(shutil.which("sh"), "POSIX sh is unavailable")
    def test_hook_warns_when_ai_review_is_not_configured(self) -> None:
        repository = SCRIPT.parents[1]
        with tempfile.TemporaryDirectory(prefix="commit-hook-test-") as directory:
            root = Path(directory)
            hooks = root / ".githooks"
            hooks.mkdir()
            shutil.copy2(repository / ".githooks" / "commit-msg", hooks / "commit-msg")
            shutil.copy2(SCRIPT, hooks / SCRIPT.name)
            message = root / "message.txt"
            environment = os.environ.copy()
            environment["AI_REVIEW_CMD"] = ""
            environment.pop("PYTHON", None)

            message.write_text("invalid message\n", encoding="utf-8")
            lint_result = subprocess.run(
                ["sh", ".githooks/commit-msg", "message.txt"],
                cwd=root,
                env=environment,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertNotEqual(lint_result.returncode, 0)
            self.assertIn("Conventional Commit syntax", lint_result.stderr)
            self.assertNotIn("AI_REVIEW_CMD is not set", lint_result.stderr)

            message.write_text("feat: valid subject\n", encoding="utf-8")
            ai_result = subprocess.run(
                ["sh", ".githooks/commit-msg", "message.txt"],
                cwd=root,
                env=environment,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(ai_result.returncode, 0)
            self.assertIn("AI_REVIEW_CMD is not set", ai_result.stderr)
            self.assertIn("warning", ai_result.stderr.lower())
            self.assertIn("stdin", ai_result.stderr)
            self.assertIn("PASS", ai_result.stderr)
            self.assertIn("export AI_REVIEW_CMD=", ai_result.stderr)

    @unittest.skipUnless(shutil.which("sh"), "POSIX sh is unavailable")
    def test_hook_requires_configured_ai_review_to_pass(self) -> None:
        repository = SCRIPT.parents[1]
        with tempfile.TemporaryDirectory(prefix="commit-hook-test-") as directory:
            root = Path(directory)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            hooks = root / ".githooks"
            hooks.mkdir()
            shutil.copy2(repository / ".githooks" / "commit-msg", hooks / "commit-msg")
            shutil.copy2(SCRIPT, hooks / SCRIPT.name)
            (root / "change.txt").write_text("staged change\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "change.txt"], check=True)
            (root / "message.txt").write_text("feat: valid subject\n", encoding="utf-8")
            (root / "agent.md").write_text("Review the subject.\n", encoding="utf-8")
            runner = root / "review-runner"
            environment = os.environ.copy()
            environment["AI_REVIEW_CMD"] = "./review-runner"
            environment["AI_REVIEW_AGENT_FILE"] = "agent.md"
            environment.pop("PYTHON", None)

            runner.write_text(
                "#!/bin/sh\n"
                "grep -q 'feat: valid subject' || exit 1\n"
                "echo PASS\n",
                encoding="utf-8",
            )
            runner.chmod(0o755)
            result = subprocess.run(
                ["sh", ".githooks/commit-msg", "message.txt"],
                cwd=root, env=environment, capture_output=True, text=True, check=False,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertNotIn("AI_REVIEW_CMD is not set", result.stderr)

            runner.write_text("#!/bin/sh\necho 'FAIL: subject does not cover the change'\n", encoding="utf-8")
            result = subprocess.run(
                ["sh", ".githooks/commit-msg", "message.txt"],
                cwd=root, env=environment, capture_output=True, text=True, check=False,
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("FAIL: subject does not cover the change", result.stderr)


if __name__ == "__main__":
    unittest.main()
