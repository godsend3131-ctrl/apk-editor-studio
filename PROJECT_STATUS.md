# Project Status — APK Editor Studio

**Status:** Implementation in progress; latest source changes are committed, but no successful end-to-end build or APK smoke test has yet been confirmed.
**Working branch:** agent/apktool-signing-hardening
**Baseline:** branch 1.8.0; project VERSION file 1.7.2.

## Implemented (awaiting CI verification)
- Bundled official Apktool 3.0.3; its release JAR is SHA-256 verified.
- Added in-app Apktool update checks against the official iBotPeaches GitHub Releases API; downloaded JARs are checked against the release asset digest and saved atomically.
- Updated Android SDK Build Tools to 37.0.0 using the official platform archive names and published SHA-1 checksums; archive integrity and required files are checked.
- Added Apktool 2.x/3.x command-line compatibility for changed decode/build flags; AAPT1 is disabled in the options UI when Apktool 3 is selected.
- Removed keystore and key passwords from apksigner and keytool command-line arguments; apksigner uses short-lived password files and keytool uses process-specific environment password sources.
- Added automatic post-sign verification for APKs; bundled apksigner enables v4 signing and the Signature Viewer reports v1-v4, including .idsig verification.
- Reworked zipalign replacement to use QSaveFile so a failed alignment or replacement does not delete the original APK.
- Changed CI so feature-branch pushes upload workflow artifacts rather than updating a public prerelease; only version tags publish release assets.
- Added APK toolchain smoke tests for Apktool version, zipalign, signing and v4 verification.

## Verified CI findings
- The official Apktool v3.0.3 release API returns the expected asset name and SHA-256 digest; it matches the pinned download checksum.
- The first CI attempt downloaded and verified Apktool successfully, then failed because the Build Tools 36.0.0 archive URL format was incorrect (HTTP 404).
- The downloader has since been corrected to the verified Build Tools 37.0.0 archive names and checksums. The corresponding CI run is pending.
- No compile, package, install, decode/build round-trip or signing smoke test has passed yet.

## Remaining work
1. Inspect the latest GitHub Actions run and correct any Android tool download or smoke-test failures.
2. Build Windows MSI/ZIP, Linux AppImage and macOS APP/DMG.
3. Fix compiler/linker/packaging errors and repeat CI.
4. Test official in-app Apktool update, password-safe key creation/alias listing, sign+verify, v4 sidecar handling and failure-safe zipalign.
5. Perform a real APK decode → edit → build → align → sign → verify round-trip.
6. Finalize version/changelog and update HANDOFF.md with exact test results and artifact links.

See HANDOFF.md for the full execution record and exact next action.
