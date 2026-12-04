# Repository development standards

## Development philosophy
- Prioritize simplicity, reliability, maintainability, and compatibility. Follow upstream architecture, conventions, and naming.
- Prefer native functionality. Avoid unnecessary abstractions, duplication, configuration, hardcoded values, and dependencies. Share code where appropriate while keeping projects independent.
- Remove superseded code, configuration, and documentation. Investigate root causes and review the entire affected subsystem.

## Upstream synchronization
- Treat official MeshCore as authoritative. Keep fork `main` synchronized with stable releases while retaining the fork overview and needed workflows.
- Keep fork `dev` as a fast-forward-only mirror of `upstream/dev`. Start focused upstream contribution branches from current `dev` and target `meshcore-dev/MeshCore:dev` with PRs. Follow upstream CONTRIBUTING.md, including discussing larger changes before implementation.
- Keep fork firmware experiments on `feature/<name>` branches based on a validated stable release. Integrate release updates through `update/<version>/<name>` branches and PRs to the corresponding firmware branch. Use `archive/` for retired experiments.
- Extract upstream-ready changes from firmware branches into focused branches based on `dev`. Review the PR diff against `upstream/dev` and keep fork-specific firmware and workflows out of it.
- Isolate custom functionality by branch and hardware target. Evaluate native replacements and preserve upstream improvements during merges.
- Keep stable descriptive branch names and preserve rollback refs before substantial changes. Never force-push or rewrite published history without explicit approval.

## Firmware versioning
- Use target-specific versions in the format `v<upstream-version>-<feature>.<revision>`. Preserve shared upstream defaults.
- Include the custom version and abbreviated Git SHA in artifact names. Increment custom revisions for functional changes and trace binaries to source, configuration defaults, and upstream releases.

## Embedded reliability
- Prioritize unattended operation, predictable recovery, and backward compatibility. Account for board revisions, pin assignments, electrical limits, and peripherals.
- Review power, memory, timing, radio, persistent settings, and OTA. Avoid blocking normal radio operation and unnecessary periodic work or flash writes.
- Preserve manual settings and make optional features disableable where practical to restore standard behavior.
- Prefer graceful recovery. Introduce watchdogs or subsystem resets only with demonstrated need and explicit approval.

## Testing and validation
- Retain existing tests and run comprehensive regressions before publishing functional changes. Cover new behavior, boundaries, failures, and disabled features using production values where practical.
- Build affected targets, validate packages, and verify standard targets and behavior.
- Distinguish automated and physical validation. Claim physical validation only if performed. Deploy to hardware only with explicit approval.

## Configuration and documentation
- Centralize settings, provide sensible defaults, and expose meaningful options.
- Keep branch READMEs concise and cover goals, functionality, options, commands, builds, downloads, and the upstream release and SHA. Link to main and upstream documentation.
- Put engineering analysis, limitations, tests, and history in supporting docs, issues, or PRs. Update docs when behavior, settings, or builds change.

## Development environment
- Support PlatformIO on Windows and Linux. Respect environment variables and user-defined toolchains. Prefer repository-relative paths.
- Keep binaries, caches, credentials, local IDE settings, and temporary files out of Git. Prefer reproducible builds with existing GitHub Actions.

## Git and change management
- Use descriptive commits for related changes. Push custom work only to the fork. Keep independent projects separate unless asked to combine them.
- Keep changes focused, review the complete diff, and preserve behavior and defaults unless requested or technically justified.

## Communication and reporting
- Surface issues and improvement opportunities. Explain meaningful trade-offs and disclose assumptions, deviations, limitations, and unresolved issues.
- Summarize changes, validation, and outstanding issues. Ask before destructive, irreversible, or hardware-deployment operations. Otherwise proceed within scope.
- Maintain this file as standing development standards.
