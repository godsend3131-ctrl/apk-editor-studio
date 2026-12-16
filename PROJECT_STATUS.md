# Project Status — APK Editor Studio

**Status:** Audit in progress; no product changes or build artifacts have been validated yet.  
**Working branch:** `agent/apktool-signing-hardening`  
**Baseline:** branch `1.8.0`, VERSION file `1.7.2`.

## Verified findings
- Qt/C++11 desktop APK editing application.
- Apktool download pinned to 2.11.0; Android Build Tools pinned to 33.0.1.
- apksigner currently receives keystore and key passwords as process arguments.
- Signature viewer parses v1/v2/v3, not v4.
- zipalign deletes the source before confirming replacement succeeds.
- Existing GitHub Actions workflow publishes prerelease assets on every push.

## Current priorities
1. Complete source audit and preserve compatibility.
2. Harden signing and APK file replacement.
3. Update Apktool/Android tools with verified versions and compatible CLI behavior.
4. Make CI safe for feature branches and reproducible for tagged releases.
5. Build and test using GitHub Actions; do not claim runtime success without evidence.

See [HANDOFF.md](HANDOFF.md) for the full roadmap, audit details, constraints, and exact resume point.
