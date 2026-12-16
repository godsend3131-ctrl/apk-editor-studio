# HANDOFF — APK Editor Studio

## Project
- Repository: https://github.com/godsend3131-ctrl/apk-editor-studio
- Upstream: https://github.com/kefir500/apk-editor-studio
- Baseline branch: 1.8.0
- Working branch: agent/apktool-signing-hardening
- Baseline VERSION file: 1.7.2
- Goal: maintain APK Editor Studio, update official Apktool, harden APK signing and verification, fix defects, and produce verifiable platform builds.

## Current state
- Public GPL-3.0 C++/Qt application using CMake.
- Connected owner account has admin and push permission.
- No local checkout, Qt SDK, compiler or GUI runtime is available in this session; use GitHub Actions for builds and record that limitation.
- No successful build, installation test or full APK round-trip has been confirmed yet.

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
- src/tools/apksigner.cpp/.h: password values no longer appear in process arguments; temporary password files; v4 signing for bundled apksigner; post-sign verification; v1-v4 scheme reporting.
- src/tools/keytool.cpp: keytool passwords passed through process-specific environment sources instead of command-line arguments.
- src/base/process.cpp/.h: supports process-specific QProcessEnvironment.
- src/tools/zipalign.cpp: aligns to a temporary file and uses QSaveFile for failure-safe replacement.
- src/windows/signatureviewer.cpp: v4 signature status displayed, including .idsig.
- .github/workflows/build.yml: feature branch builds upload workflow artifacts; public releases are restricted to version tags; added toolchain smoke-test job and artifact retention.
- scripts/tests/test_apk_tools.py: smoke test for Apktool, zipalign, apksigner and v4 signature verification.
- README.md, COMPILATION.md, PROJECT_STATUS.md: toolchain and build documentation.

## Known issues / risks
- The first Build Tools 36.0.0 URL pattern returned HTTP 404. It was replaced with official Build Tools 37.0.0 URLs and verified SHA-1 values.
- CI has not yet validated the updated 37.0.0 downloader or compiled C++ changes.
- The smoke-test APK uses a minimal ZIP fixture; if apksigner requires a valid binary AndroidManifest, replace it with a real test APK fixture.
- Apktool 3.x and Build Tools 37.0.0 require a 64-bit host and Java 17+. The app's Windows executable is still 32-bit but is expected to run on 64-bit Windows.
- Existing custom Apktool 2.x paths retain legacy CLI behavior; custom apksigner paths do not force v4.
- The initial commits triggered multiple CI runs before the safer workflow update landed. Runs using the old workflow may still be queued; their tool-download stage failed with HTTP 404 in observed Windows/Linux jobs. No development release was found at the last check.

## CI history and results
- Workflow run #15 (commit ecba019): toolchain smoke-test job failed because Build Tools 36.0.0 URL returned HTTP 404; Windows and Linux jobs encountered the same downloader error. No C++ compilation was reached in those jobs.
- Workflow run #4 (commit 1ece343): Windows MSI and ZIP jobs failed at the same Build Tools 36.0.0 URL.
- Downloader corrected to Build Tools 37.0.0 using the official archive names:
  - Windows: build-tools_r37_windows.zip
  - Linux: build-tools_r37_linux.zip
  - macOS: build-tools_r37_macosx.zip
- Official Build Tools 37.0.0 SHA-1 values:
  - Windows: e9c97e26b5b5678002e9d3fed632c841ae62d99f
  - Linux: 70954e99f4c3d9d46ee70fa32624672fe7cd6ebe
  - macOS: eb080751b2b2028eb3604f571027d6f7b3c46321
- Official Apktool latest stable at audit time: v3.0.3; release asset SHA-256:
  dbf930b076c6b9be08d57c449cacefc3bdd6b71ebd59b3066fc0e1f5b14f9423
- The latest CI run for the corrected downloader was queued when this file was last updated; inspect Actions before making further assumptions.

## Last successful operation
- Updated keytool to use environment-backed password sources.
- Added process environment support to the Process wrapper.
- Disabled the removed AAPT1 setting for Apktool 3.
- Fixed zipalign temporary-file cleanup on Windows by closing the aligned file before deleting it.

## Exact next action
1. Fetch the latest branch Actions run and inspect the APK Toolchain Smoke Tests job.
2. If the downloader succeeds, run/inspect Windows MSI/ZIP, Linux AppImage and macOS build jobs.
3. Fix the first concrete failure, commit the correction, and repeat until all build jobs pass.
4. Then test the official in-app updater and real APK round-trip; do not mark complete based only on successful compilation.

## Constraints and safety
- Do not publish a release or tag until the user-approved final version is built and validated.
- Never add private keystores, signing passwords, tokens or API keys to the repository.
- Preserve user changes and do not rewrite the default branch until the working branch is validated.
