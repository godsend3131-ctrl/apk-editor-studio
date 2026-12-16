# Project Status — APK Editor Studio

**Status:** Source implementation committed to a draft PR; validation is blocked by queued GitHub Actions runs. No final build is available.
**Working branch:** agent/apktool-signing-hardening
**Head commit:** c33c4be4f218a78afeb298ff8b3faa9b86ebe9ac
**Draft PR:** https://github.com/godsend3131-ctrl/apk-editor-studio/pull/1
**Baseline:** branch 1.8.0; project VERSION file 1.7.2.

## Implemented (awaiting CI verification)
- Bundled official Apktool 3.0.3 with SHA-256 validation.
- Added in-app Apktool update checks against the official GitHub Releases API; downloaded JARs are checked against the asset digest and saved atomically.
- Updated Android SDK Build Tools to 37.0.0 with official per-platform archive names and SHA-1 checksums.
- Added Apktool 2.x/3.x CLI compatibility and disabled AAPT1 for Apktool 3.
- Removed keystore/key passwords from apksigner and keytool command-line arguments.
- Staged APK signing to a unique temporary file; verifies the staged APK before replacing the original; supports v4 and .idsig with rollback handling.
- Added v1-v4 signature display.
- Made zipalign replacement failure-safe and enabled 16 KB native-library alignment for the bundled tool.
- Fixed Linux AppImage packaging to keep the verified bundled adb/zipalign binaries.
- Added CI smoke tests for tool downloads, Apktool 3 flags, zipalign, apksigner file-password sources, v4 verification and keytool environment passwords.
- Changed CI so branch/PR builds upload artifacts and only version tags publish public releases.

## Verified locally
- Official Apktool v3.0.3 release metadata and pinned SHA-256 digest match.
- Build Tools 37.0.0 archive names and official SHA-1 checksums checked.
- Demo keystore alias/password verified.
- Keytool environment-backed password options tested with JDK 21.
- Python smoke-test script syntax parsed.

## Not yet verified
- Build Tools 37.0.0 downloads and archive extraction on Windows/Linux/macOS.
- C++ compilation and linking.
- Windows MSI/ZIP, Linux AppImage and macOS APP/DMG packaging.
- Actual apksigner and zipalign behavior.
- In-app updater runtime behavior.
- Real APK decode/edit/build/sign/verify round-trip.
- Installation and GUI regression tests.

## Blocker
GitHub Actions has a backlog of queued runs from early branch pushes. The connected GitHub tools can inspect runs but cannot cancel them. Cancel stale runs #1–27 and redundant push run #39 in the GitHub Actions UI, leaving PR run #40 to execute.

See HANDOFF.md for the full execution record and resume point.
