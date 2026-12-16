# Project Status — APK Editor Studio

**Status:** Source changes committed to the working branch; remote CI and functional smoke tests are pending.  
**Working branch:** agent/apktool-signing-hardening  
**Baseline:** branch 1.8.0, project version 1.7.2.

## Implemented (not yet build-verified)
- Switched the bundled Apktool download to official iBotPeaches release v3.0.3 and added SHA-256 verification.
- Updated Android Build Tools download from 33.0.1 to 36.0.0; added archive integrity and required-file checks.
- Added in-app Apktool update lookup through the official GitHub Releases API; verifies the official asset digest before atomically saving.
- Added Apktool 2.x/3.x command-line compatibility for changed options (all-src, debuggable, and removal of AAPT1).
- Moved apksigner keystore/key passwords from process arguments into short-lived owner-only temporary files.
- Enabled v4 signing for the bundled apksigner and added v4 verification display when the matching .idsig file exists.
- Reworked zipalign replacement to stream through QSaveFile so a failed align/replace does not delete the original APK.
- Changed CI so normal branch pushes upload workflow artifacts rather than updating a public prerelease; version tags publish release assets.
- Added a CI smoke test for Apktool version, zipalign, APK signing, and v4 verification.

## Pending verification
- Compile all platforms and fix any CI errors.
- Run the new APK toolchain smoke test; the minimal APK fixture may need refinement if apksigner requires a fully valid binary manifest.
- Verify official updater behavior against live GitHub release metadata.
- Verify the v4 .idsig workflow and regression behavior with user-supplied signer paths.
- Perform a full decode/edit/build/sign/verify round trip with a real APK fixture.
- Update HANDOFF.md with exact CI run IDs, outcomes, and remaining limitations.

See HANDOFF.md for the full execution history and resume point.
