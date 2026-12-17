# Quality gates and commit hooks

The pre-commit configuration runs clang-format, CMake formatting, YAML and JSON
validation, whitespace checks, actionlint, and the commit-hook regression
tests on relevant staged files. Formatters may modify those files; review and
stage their changes before retrying. Existing files are not reformatted by
installing the hooks.

To opt in, install pre-commit with `uv tool install pre-commit`, then run:

```sh
pre-commit install --install-hooks
```

This installs both `pre-commit` and `commit-msg` hooks in the current Git
checkout. It writes hook files and downloads the configured tools. Check any
existing hooks and `core.hooksPath` before installing; do not overwrite existing
hooks without review. For a repository-wide check, use
`pre-commit run --all-files`; formatters can change tracked files. The existing
repository has formatting differences, so review the impact first.

The commit-message hook requires Python 3.10+ and enforces Conventional Commit
subjects such as `fix: handle out-of-range input`. Subjects are limited to
72 characters; a body must follow a blank line. Git-generated merge, revert,
fixup, and squash subjects are exempt from the header rules.

Optional AI review is disabled unless `AI_REVIEW_CMD` names an executable local
runner, without arguments. The runner receives the staged diff, full message,
and `.ai/agents/commit-review.md` on standard input and must print `PASS` or
`FAIL: <reason>`. A configured review must pass; an unconfigured review emits
a warning. Review the runner's data handling before enabling it: it receives
your staged source code and must not send it to an external service without
authorization. `PYTHON` and `AI_REVIEW_AGENT_FILE` can override the interpreter
and role file.

## Optional requirements traceability

Strict traceability is not enabled by default: this repository has no
established requirements registry. If approved, adapt
`traceability.example.json` to existing approved requirement records and save
it as `.githooks/traceability.json`. A configured policy is enforced against
the staged index; missing or invalid records fail the check. To check a message:

```sh
python .githooks/check_commit_message.py message.txt
```

For CI, pass `--policy .githooks/traceability.json --base BASE_SHA --head HEAD_SHA`
with full history and an explicitly chosen post-adoption baseline. The checker
validates records and statuses, not whether a requirement is satisfied. No
traceability policy or CI traceability gate is enabled by copying these files.
