# HANDOFF — APK Editor Studio

## Project
- Repository: https://github.com/godsend3131-ctrl/apk-editor-studio
- Upstream: https://github.com/kefir500/apk-editor-studio
- Baseline branch: 1.8.0
- Working branch: agent/apktool-signing-hardening
- Baseline VERSION file: 1.7.2
- Draft PR: https://github.com/godsend3131-ctrl/apk-editor-studio/pull/1
- Current head commit: c33c4be4f218a78afeb298ff8b3faa9b86ebe9ac
- Goal: maintain APK Editor Studio, update official Apktool, harden APK signing and verification, fix defects, and produce verifiable platform builds.

## Current state
- Public GPL-3.0 C++/Qt application using CMake.
- Connected owner account has admin and push permission.
- No local checkout, Qt SDK, compiler or GUI runtime is available in this session; use GitHub Actions for builds and record that limitation.
- No successful C++ build, package, installation test or full APK round-trip has been confirmed.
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
- Workflow run #4 and run #15 encountered HTTP 404 when the downloader used the incorrect Build Tools 36.0.0 URL pattern. Apktool itself downloaded and passed its SHA-256 check in the toolchain job before the Build Tools URL failed.
- The downloader has since been corrected to Build Tools 37.0.0 with the official archive names and checksums.
- Latest current-branch workflow runs:
  - #39 push run: queued.
  - #40 pull_request run for PR #1: queued.
- Earlier push commits created a backlog of queued runs. The available GitHub connection can inspect runs and logs but does not expose a cancel-workflow-run action, so the stale queued runs cannot be cleared from this session.
- The PR run #40 is the run to keep. Stale queued runs #1–27 and the redundant push run #39 should be cancelled in the GitHub Actions UI to free the queue. Runs #28–38 have already been cancelled or superseded.
- No development release was found at the last check. The updated workflow restricts release publishing to version tags.

## Known issues / risks
- CI has not yet validated the updated Build Tools 37.0.0 downloader or compiled C++ changes.
- The smoke-test APK uses a minimal ZIP fixture; if apksigner requires a valid binary AndroidManifest, replace it with a real test APK fixture.
- Apktool 3.x and Build Tools 37.0.0 require a 64-bit host and Java 17+. The app's Windows executable is still 32-bit but is expected to run on 64-bit Windows.
- Existing custom Apktool 2.x paths retain legacy CLI behavior; custom apksigner paths do not force v4.
- The signing implementation stages output in a unique temporary file, verifies it, then atomically replaces the APK. APK and .idsig are two separate filesystem entries, so an abrupt process/power failure between the two commits can still leave the sidecar out of sync; normal reported I/O failures trigger rollback/cleanup.
- Project VERSION remains 1.7.2 while the working branch is named 1.8.0; decide the release version only after successful CI and regression testing.

## Exact next action
1. Cancel stale queued Actions runs #1–27 and redundant push run #39 in the GitHub Actions UI, leaving PR run #40 queued.
2. Resume and inspect run #40. Fix the first concrete downloader, smoke-test, compiler, linker or packaging failure.
3. Get Windows MSI/ZIP, Linux AppImage and macOS APP/DMG jobs to pass.
4. Test official in-app Apktool update, password-safe key creation/alias listing, sign+verify, v4 sidecar handling, failure-safe zipalign, and a real APK decode → edit → build → align → sign → verify round-trip.
5. Decide the release version, finalize changelog/docs, and only then publish a version-tag release.

## Constraints and safety
- Do not publish a release or tag until the final version is built and validated.
- Never add private keystores, signing passwords, tokens or API keys to the repository.
- Preserve user changes and do not rewrite the default branch until the working branch is validated.
