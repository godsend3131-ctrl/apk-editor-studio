# Compilation

## Requirements

- CMake 3.20.0 or later
- C++11 or later compiler
- Qt 5.14 or later
- Java 17 or later for the bundled Apktool 3.x, apksigner and secure keytool password handling
- 64-bit operating system for the bundled Apktool 3.x and Android SDK Build Tools 37.0.0

On Linux, install the libsecret-1 development package.

## Bundled Android tools

At build time, scripts/download.py retrieves:
- Official Apktool 3.0.3 from iBotPeaches/Apktool, verified against the GitHub release SHA-256 digest.
- Android SDK Build Tools 37.0.0 from Google's official repository, verified against its published SHA-1 checksum. This supplies apksigner and zipalign.
- Android SDK Platform Tools (ADB).

The in-app Apktool updater checks the latest stable release directly through the official GitHub Releases API and verifies the downloaded JAR against the release asset SHA-256 digest before saving it atomically.

Apktool 3.x uses AAPT2 only. The Windows application binary remains 32-bit in this branch, but the bundled tools require 64-bit Windows.

## Setting Up

During run-time, APK Editor Studio uses apktool to decode and rebuild APKs, apksigner to sign and verify APKs, zipalign to align APKs, and adb to install APKs and manage Android devices.

Run scripts/download.py to download the required tools for the current platform.

## Building

Run CMake with a Release build directory and the Qt installation as CMAKE_PREFIX_PATH, then build that directory in Release configuration. Qt Creator can also be used.

### Windows notes

To automatically deploy the OpenSSL DLL files on Windows, pass the -DOPENSSL_ROOT_DIR argument with the OpenSSL installation directory.

## Packaging

The packaging scripts are located under scripts/platform/packages. Refer to the README in the corresponding platform directory for details.
