# HANDOFF — APK Editor Studio hardening

## Project
- Repository: https://github.com/godsend3131-ctrl/apk-editor-studio
- Upstream: https://github.com/kefir500/apk-editor-studio
- Default branch at audit start: `1.8.0`
- Working branch: `agent/apktool-signing-hardening`
- Purpose: maintain APK Editor Studio, update official Apktool integration, harden APK signing/verification, fix defects, and produce verifiable builds.

## Current state (verified)
- Repository is a public GPL-3.0 fork; connected owner account has admin/push access.
- Baseline version file: `1.7.2` (the branch name is `1.8.0`).
- C++11 / Qt 5 application, CMake >= 3.20.
- Existing build workflow: `.github/workflows/build.yml`; Windows MSI+ZIP, Linux AppImage, macOS APP/DMG.
- `scripts/download.py` pins Apktool 2.11.0 from Bitbucket and Android Build Tools 33.0.1.
- `src/tools/apksigner.cpp` passes keystore/key passwords as `pass:<secret>` process arguments.
- Signature verification currently recognizes v1/v2/v3 only; no v4/.idsig reporting.
- `src/tools/zipalign.cpp` deletes the original APK before checking that the aligned temp file can be renamed.
- Workflow currently publishes all platform packages to the public `development` prerelease on every push. This must be changed before CI is triggered from this work branch to avoid unintended public release updates.
- No local checkout/build/test has been executed in this session. GitHub API source inspection is not equivalent to compiling or runtime testing.

## Roadmap
1. Baseline inventory: inspect project files, build scripts, packaging, tool integration, signer UI, settings, and upstream changes.
2. Toolchain: update Apktool from official iBotPeaches releases; validate CLI compatibility and retain a documented compatible version strategy. Refresh Android Build Tools/ADB with reproducible versioned downloads and integrity checks where feasible.
3. Signing/security: remove passwords from process arguments; ensure temporary secret handling; validate keystore input; preserve original APK on alignment/signing failures; verify output after signing; support/report v4 only if apksigner toolchain and workflow support it.
4. Reliability: inspect process lifecycle/error handling, file replacement, temp cleanup, paths, and malformed inputs.
5. CI/release: separate build artifacts from public release publishing; build all supported platforms; retain logs and artifacts; publish only on an explicit version tag.
6. QA: compile, run available automated tests, validate downloaded tools, test decode/build/sign/verify/align workflows with test fixtures, and perform regression checks.
7. Docs/release: update README/compilation docs, version/changelog, PROJECT_STATUS.md, HANDOFF.md; create validated release artifacts if possible.

## Completed
- Created isolated working branch from `1.8.0`.
- Audited repository metadata, root layout, CMake configuration, compilation guide, CI workflow, Apktool wrapper, signer wrapper, keystore selection, keytool, and zipalign.
- Confirmed upstream official Apktool releases page currently shows v3.0.2 as latest; major-version compatibility must be checked before adoption.

## In progress
- Source-level audit and implementation planning.

## Known defects / risks
- Apktool 2.11.0 is pinned and stale relative to official releases.
- Android Build Tools 33.0.1 is pinned.
- Password leakage via process command-line arguments in apksigner and keytool paths.
- Zipalign replacement is not failure-safe.
- v4 signature scheme is not represented in SignatureViewer.
- CI publishes a prerelease on every push.
- The default branch's version file and branch name are inconsistent.

## Tests and results
- Repository and file metadata fetched successfully through GitHub connector.
- No compilation, unit test, GUI runtime, APK round-trip, or package install test has been run yet.
- Do not mark the project complete until remote CI and relevant functional tests pass.

## Last successful operation
- Created branch `agent/apktool-signing-hardening` from `1.8.0`.

## Exact next action
- Continue reading signer/keystore UI call sites, command/process handling, download and package scripts, then implement the security and toolchain changes on this branch.
- Before pushing any code that triggers CI, revise workflow publishing behavior so ordinary branch pushes only upload build artifacts and only explicit version tags create releases.

## Constraints
- No local Git checkout, compiler, Qt SDK, Android SDK, or GUI runtime has been made available to this session. Use GitHub Actions for builds; report clearly if runtime validation cannot be performed.
- Never add signing credentials, private keystores, API tokens, or passwords to the repository.
