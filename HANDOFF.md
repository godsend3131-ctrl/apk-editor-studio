# HANDOFF — APK Editor Studio

## Project
- Repository: https://github.com/godsend3131-ctrl/apk-editor-studio
- Upstream: https://github.com/kefir500/apk-editor-studio
- Baseline branch: 1.8.0
- Working branch: agent/apktool-signing-hardening
- Baseline VERSION file: 1.7.2
- Draft PR: https://github.com/godsend3131-ctrl/apk-editor-studio/pull/1
- Current validated PR workflow head: 4fa8f2c004fe50ddcbd75dec1a0c1dba0306389b (run #60); latest HANDOFF edit is committed separately.
- Goal: maintain APK Editor Studio, update official Apktool, harden APK signing and verification, fix defects, and produce verifiable platform builds.

## Current state
- Public GPL-3.0 C++/Qt application using CMake.
- Connected owner account has admin and push permission.
- No local checkout, Qt SDK, compiler or GUI runtime is available in this session; use GitHub Actions for builds and record that limitation.
- GitHub Actions run #60 (PR #1) completed: Windows MSI, Windows ZIP, Linux AppImage, and macOS APP/DMG build jobs all succeeded. The three-platform APK toolchain smoke-test jobs failed at the same incorrect Apktool CLI-help assertion. No installation test or full APK round-trip has been confirmed.
- Source changes are on a dedicated branch and collected in a draft PR. The default branch has not been modified.

## Roadmap
1. Audit architecture, build scripts, tool integrations, updater, signing, packaging and upstream changes.
2. Upgrade Apktool and Android SDK Build Tools; validate command compatibility and verify downloads.
3. Harden keystore/key password handling, APK signing, v1-v4 verification and sidecar handling.
4. Make zipalign and file replacement failure-safe; audit process lifecycle and temporary-file cleanup.
5. Repair CI and release workflow; branch pushes must not publish public releases, only explicit version tags may do so.
6. Build all supported platforms and run toolchain smoke tests.
7. Test a real APK decode/edit/build/align/sign/verify cycle and regressions.
8. Update documentation/version/changelog and publish only verified release artifacts.

## Changes committed on working branch
- scripts/download.py: official Apktool 3.0.3 download with SHA-256 validation; Android SDK Build Tools 37.0.0 with official per-platform archive names and SHA-1 checksums; ZIP integrity and required-file checks; platform tools download.
- src/base/apktoolupdateinfo.cpp/.h: latest stable Apktool release fetched from the official GitHub Releases API; validates asset name, URL, and SHA-256 digest.
- src/base/updateitemsmodel.cpp: separates application update metadata from official Apktool release metadata.
- src/windows/downloader.cpp/.h: optional SHA-256 verification and atomic file saving through QSaveFile.
- src/tools/apktool.cpp: version-aware CLI options for Apktool 2.x and 3.x; AAPT1 omitted for v3; --debuggable and --all-src used for v3.
- src/windows/optionsdialog.cpp: disables AAPT1 selection for Apktool 3.
- src/tools/apksigner.cpp/.h: password values no longer appear in process arguments; short-lived owner-restricted password files; signing to a unique temporary APK; verification before replacing the original; atomic APK and .idsig replacement with rollback handling; v4 signing for bundled apksigner; v1-v4 scheme reporting.
- src/tools/keytool.cpp: keytool passwords passed through process-specific environment sources instead of command-line arguments.
- src/base/process.cpp/.h: supports process-specific QProcessEnvironment.
- src/tools/zipalign.cpp: aligns to a temporary file and uses QSaveFile for failure-safe replacement; bundled zipalign uses 16 KB page alignment, custom older binaries retain the legacy option.
- src/windows/signatureviewer.cpp: v4 signature status displayed, including .idsig.
- scripts/linux/packages/appimage/build.appimage.sh: packages the verified bundled adb and zipalign instead of overwriting them with host distribution binaries.
- .github/workflows/build.yml: feature branch and PR builds upload workflow artifacts; public releases are restricted to version tags; added toolchain smoke-test job, artifact retention, path filters and concurrency cancellation for superseded new runs.
- scripts/tests/test_apk_tools.py: smoke test for Apktool version and v3 CLI flags, zipalign 16 KB alignment, file-backed apksigner passwords, v4 verification, and keytool environment-backed passwords.
- README.md, COMPILATION.md, PROJECT_STATUS.md: toolchain and build documentation.

## Verified facts and local checks
- Official Apktool latest stable at audit time: v3.0.3. The GitHub release API asset name and SHA-256 digest match the pinned value:
  dbf930b076c6b9be08d57c449cacefc3bdd6b71ebd59b3066fc0e1f5b14f9423
- Android SDK Build Tools 37.0.0 official archive names and SHA-1 values:
  - Windows: build-tools_r37_windows.zip — e9c97e26b5b5678002e9d3fed632c841ae62d99f
  - Linux: build-tools_r37_linux.zip — 70954e99f4c3d9d46ee70fa32624672fe7cd6ebe
  - macOS: build-tools_r37_macosx.zip — eb080751b2b2028eb3604f571027d6f7b3c46321
- The demo JKS was inspected locally: alias is demo and both store/key passwords are 123456.
- Keytool environment-backed password syntax (-storepass:env and -keypass:env) was tested locally with JDK 21; a new JKS was successfully generated and listed.
- The Python smoke-test script passed a local syntax parse.
- No real apksigner, zipalign, Apktool decode/build, C++ compile or GUI runtime test has yet passed.

## CI history and current blocker
- Earlier workflow runs #4 and #15 encountered HTTP 404 from an incorrect Build Tools 36.0.0 archive URL. The downloader was corrected to official Build Tools 37.0.0 archive names and checksums.
- Latest inspected PR workflow: run #60, created 2026-12-16, head `4fa8f2c004fe50ddcbd75dec1a0c1dba0306389b`.
- Run #60 results:
  - Windows MSI build: success.
  - Windows ZIP build: success.
  - Linux AppImage build: success.
  - macOS APP/DMG build: success.
  - Ubuntu, Windows 2022 and Intel macOS APK toolchain smoke tests: failure.
- All three smoke tests stop at the same test-harness assertion: the test runs `apktool.jar decode` with no APK and then expects the output to contain `--all-src`. Apktool correctly reports that no input APK was specified. This does not yet prove the decode/build flags are incompatible; the test must be corrected to inspect proper help output or exercise a real APK fixture.
- Run URL: https://github.com/godsend3131-ctrl/apk-editor-studio/actions/runs/49788968819
- Platform build artifacts are available from run #60, but are not yet considered release-ready because the toolchain tests failed and no install/runtime or full APK round-trip has passed.
- The workflow restricts public release publishing to version tags; no release should be published yet.

## Known issues / risks
- CI has not yet validated the updated Build Tools 37.0.0 downloader or compiled C++ changes.
- The smoke-test APK uses a minimal ZIP fixture; if apksigner requires a valid binary AndroidManifest, replace it with a real test APK fixture.
- Apktool 3.x and Build Tools 37.0.0 require a 64-bit host and Java 17+. The app's Windows executable is still 32-bit but is expected to run on 64-bit Windows.
- Existing custom Apktool 2.x paths retain legacy CLI behavior; custom apksigner paths do not force v4.
- The signing implementation stages output in a unique temporary file, verifies it, then atomically replaces the APK. APK and .idsig are two separate filesystem entries, so an abrupt process/power failure between the two commits can still leave the sidecar out of sync; normal reported I/O failures trigger rollback/cleanup.
- Project VERSION remains 1.7.2 while the working branch is named 1.8.0; decide the release version only after successful CI and regression testing.

## Exact next action
1. Fix the smoke-test harness so Apktool 3 CLI compatibility is checked using supported help syntax or a real APK fixture, not by running decode with no input.
2. Re-run the toolchain smoke tests on Ubuntu, Windows 2022 and Intel macOS; inspect and fix the next concrete failure.
3. Confirm the four successful platform packages from run #60 are valid artifacts and test installation/startup where runner support permits.
4. Test official in-app Apktool update, password-safe key creation/alias listing, sign+verify, v4 sidecar handling, failure-safe zipalign, and a real APK decode → edit → build → align → sign → verify round-trip.
5. Decide the release version, finalize changelog/docs, and only then publish a version-tag release.

## Constraints and safety
- Do not publish a release or tag until the final version is built and validated.
- Never add private keystores, signing passwords, tokens or API keys to the repository.
- Preserve user changes and do not rewrite the default branch until the working branch is validated.

## User-directed scope change — Windows Portable only (2026-12-17)
- The user explicitly prioritized only the Windows portable ZIP build until that package is final.
- CI workflow was narrowed: APK toolchain smoke tests now run only on Windows 2022; only the Windows ZIP packaging job remains enabled. Windows MSI, Linux AppImage, and macOS APP/DMG jobs were removed from the active workflow for now. Do not resume them until the Windows portable release is complete.
- Fixed the invalid Apktool smoke-test preflight: the test no longer invokes `decode`/ `build` without an APK and then searches the error output for CLI flags. Compatibility is instead exercised through the pinned real APK fixture decode/build round-trip already in the test.
- Commits for this scope change:
  - Workflow: `e669b788334544ecc1662de3440ad89833a0e0ac`
  - Test harness: `e0a0f107d5b7804066c3dc920c5fdb8bb9021383`
- Next: inspect the newly triggered Windows-only Actions run; fix any concrete failure; validate ZIP contents, executable startup, bundled Java/Apktool/Build Tools, zipalign/apksigner, signing and verification. Do not call the portable build final based on packaging success alone.
- Keep the MSI/Linux/macOS work deferred. No public release/tag until the Windows portable ZIP passes the required checks.
