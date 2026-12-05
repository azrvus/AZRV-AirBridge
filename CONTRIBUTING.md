# Contributing

Use feature branches and Conventional Commits. Review diffs and scan staged files
for credentials, personal addresses, logs, and unrelated changes before committing.
Push focused tested increments and open a PR. Record compilation separately from
physical testing. Do not claim hardware behavior from CI. Merge with a merge commit
only when acceptance checks pass; preserve branch protections and published history.

Run `scripts/compile.sh` for Phase 1. Toolchain details and hardware gates are in
[docs/hardware.md](docs/hardware.md). Never flash someone else's board without approval.

## Repository configuration

Configured and verified through the GitHub API on 2026-12-05. Visibility remains
public. Main uses a single classic branch protection rule (no duplicate ruleset):
PRs required, zero approving reviewers for solo maintenance, stale reviews dismissed,
conversations resolved, and administrators covered. No bypass actors are configured.
Force pushes and branch deletion are disabled. Linear history is not required.
Merge commits are enabled; squash and rebase merges are disabled. Merged feature
branches are deleted automatically. Issues, vulnerability alerts, Dependabot security
updates, secret scanning, and secret-scanning push protection are enabled.

Firmware CI pins Arduino CLI 1.6.0, ESP32 core 4.0.0, and action commit revisions.
After a successful GitHub Actions run, firmware-compile is now a required check
bound to GitHub Actions, with strict up-to-date branches. CI does not test physical Bluetooth behavior.
The owner has approved development firmware uploads to this project board; a full
flash erase and unrelated system-wide changes still require explicit approval.

Functional verification: Phase 1 feature-branch pushes and protected PR #1 merge
with a merge commit succeeded without bypassing protection. Its remote branch was
automatically removed. Phase 2 feature-branch push and draft PR #2 also succeeded.
The main protection API confirms enforcement for everyone and strict CI checks.
