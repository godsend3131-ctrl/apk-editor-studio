# APK Editor Studio

[![Build Status (GitHub Actions)](https://img.shields.io/github/actions/workflow/status/godsend3131-ctrl/apk-editor-studio/build.yml?branch=1.8.0)](https://github.com/godsend3131-ctrl/apk-editor-studio/actions/workflows/build.yml)
[![License](https://img.shields.io/github/license/godsend3131-ctrl/apk-editor-studio?color=blue)](https://raw.githubusercontent.com/godsend3131-ctrl/apk-editor-studio/1.8.0/LICENSE)

**APK Editor Studio** is a desktop APK reverse-engineering tool written in C++/Qt.

- Resource Manager
- Icon Editor
- Title Editor
- Image Editor
- Code Editor
- Manifest Editor
- Permission Editor
- Android Explorer
- Signature Viewer
- APK Cloner
- APK Signer
- APK Optimizer
- APK Installer

## Downloads

- [Latest stable release](https://github.com/godsend3131-ctrl/apk-editor-studio/releases/latest)
- [Workflow build artifacts](https://github.com/godsend3131-ctrl/apk-editor-studio/actions/workflows/build.yml)

## Toolchain

The bundled build downloads the official Apktool release from iBotPeaches and verifies its SHA-256 digest. The in-app Apktool updater checks the official upstream GitHub Releases API and validates the downloaded JAR against the release asset digest.

The bundled Android SDK Build Tools 37.0.0 provide apksigner and zipalign. APK signing keeps passwords out of process command-line arguments, stages and verifies signed output before replacing the original APK, supports APK Signature Scheme v4 when using the bundled signer, and the Signature Viewer reports v1 through v4 schemes. V4 signatures are stored beside the APK in an .idsig file. The bundled zipalign also applies 16 KB page alignment to native libraries.

Apktool 3.x is a 64-bit toolchain and uses AAPT2 only. The application remains a 32-bit Windows executable in this branch, but the bundled tools require a 64-bit operating system. For custom Apktool 2.x paths, legacy CLI options remain supported.

## Compilation

See [COMPILATION.md](COMPILATION.md) for requirements and build instructions.

## License

GNU General Public License v3.0. Third-party components retain their respective licenses.
