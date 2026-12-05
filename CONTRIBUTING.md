# Contributing

Use feature branches and Conventional Commits. Review diffs and scan staged files
for credentials, personal addresses, logs, and unrelated changes before committing.
Push focused tested increments and open a PR. Record compilation separately from
physical testing. Do not claim hardware behavior from CI. Merge with a merge commit
only when acceptance checks pass; preserve branch protections and published history.

Run `scripts/compile.sh` for Phase 1. Toolchain details and hardware gates are in
[docs/hardware.md](docs/hardware.md). Never flash someone else's board without approval.
