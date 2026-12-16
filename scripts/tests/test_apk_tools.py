#!/usr/bin/env python3
"""Exercise the bundled Android tools using a pinned, real APK fixture."""

import hashlib
import os
import pathlib
import subprocess
import sys
import tempfile
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parents[2]
TOOLS = ROOT / "dist" / "all" / "tools"
if sys.platform == "win32":
    ZIPALIGN = ROOT / "dist" / "windows" / "tools" / "zipalign.exe"
elif sys.platform == "darwin":
    ZIPALIGN = ROOT / "dist" / "macos" / "app" / "Contents" / "MacOS" / "zipalign"
else:
    ZIPALIGN = ROOT / "dist" / "linux" / "bin" / "zipalign"
APKTOOL = TOOLS / "apktool.jar"
APKSIGNER = TOOLS / "apksigner.jar"
DEMO_KEYSTORE = TOOLS / "demo.jks"

FIXTURE_URL = (
    "https://raw.githubusercontent.com/iBotPeaches/Apktool/v3.0.3/"
    "brut.apktool/apktool-lib/src/test/resources/issue1730/issue1730.apk"
)
FIXTURE_SHA256 = "7edc3946893ee7c7d4798fba089aabfd9b0e8adb00a277d9aaf27bc1de32aa77"


def run(command, env=None, allow_failure=False):
    result = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, check=False)
    print("$ " + " ".join(map(str, command)))
    print(result.stdout)
    if result.returncode and not allow_failure:
        raise RuntimeError("Command failed with exit code {}".format(result.returncode))
    return result.stdout


def main():
    for path in (ZIPALIGN, APKTOOL, APKSIGNER, DEMO_KEYSTORE):
        if not path.is_file():
            raise RuntimeError("Required tool or fixture is missing: {}".format(path))

    version = run(["java", "-jar", str(APKTOOL), "-version"]).strip()
    if version != "3.0.3":
        raise RuntimeError("Unexpected Apktool version: {}".format(version))
    decode_help = run(["java", "-jar", str(APKTOOL), "decode"], allow_failure=True)
    if "--all-src" not in decode_help:
        raise RuntimeError("Apktool 3 decode help does not expose --all-src")
    build_help = run(["java", "-jar", str(APKTOOL), "build"], allow_failure=True)
    if "--debuggable" not in build_help:
        raise RuntimeError("Apktool 3 build help does not expose --debuggable")

    with tempfile.TemporaryDirectory(prefix="apk-editor-studio-ci-") as directory:
        directory = pathlib.Path(directory)
        fixture = directory / "fixture.apk"
        decoded = directory / "decoded"
        rebuilt = directory / "rebuilt.apk"
        aligned = directory / "aligned.apk"
        signed = directory / "signed.apk"
        storepass_file = directory / "storepass.txt"
        keypass_file = directory / "keypass.txt"

        with urllib.request.urlopen(FIXTURE_URL, timeout=30) as response:
            fixture_data = response.read()
        fixture_digest = hashlib.sha256(fixture_data).hexdigest()
        if fixture_digest != FIXTURE_SHA256:
            raise RuntimeError("Pinned Apktool test APK SHA-256 mismatch")
        fixture.write_bytes(fixture_data)

        # Exercise the same Apktool 3 flags used by the desktop application.
        run([
            "java", "-jar", str(APKTOOL), "decode", str(fixture),
            "--force", "--all-src", "--output", str(decoded),
        ])
        if not (decoded / "AndroidManifest.xml").is_file():
            raise RuntimeError("Apktool decode did not produce AndroidManifest.xml")

        run([
            "java", "-jar", str(APKTOOL), "build", str(decoded),
            "--debuggable", "--output", str(rebuilt),
        ])
        if not rebuilt.is_file() or rebuilt.stat().st_size == 0:
            raise RuntimeError("Apktool build did not produce a non-empty APK")

        # Test keytool's environment-backed password syntax on the CI JDK.
        keytool_env = os.environ.copy()
        keytool_env["APK_EDITOR_STUDIO_KEYSTORE_PASSWORD"] = "StoreSecret"
        keytool_env["APK_EDITOR_STUDIO_KEY_PASSWORD"] = "KeySecret"
        generated_keystore = directory / "generated.jks"
        run([
            "keytool", "-genkey", "-keystore", str(generated_keystore),
            "-storepass:env", "APK_EDITOR_STUDIO_KEYSTORE_PASSWORD",
            "-storetype", "jks", "-keyalg", "RSA", "-keysize", "2048",
            "-validity", "365", "-alias", "ci-test",
            "-keypass:env", "APK_EDITOR_STUDIO_KEY_PASSWORD",
            "-dname", "CN=APK Editor Studio CI",
        ], env=keytool_env)
        run([
            "keytool", "-list", "-keystore", str(generated_keystore),
            "-storepass:env", "APK_EDITOR_STUDIO_KEYSTORE_PASSWORD",
        ], env=keytool_env)

        # Test 16 KB native-library alignment and file-backed signing passwords.
        storepass_file.write_text("123456", encoding="utf-8")
        keypass_file.write_text("123456", encoding="utf-8")
        run([str(ZIPALIGN), "-P", "16", "-f", "4", str(rebuilt), str(aligned)])
        run([str(ZIPALIGN), "-c", "-P", "16", "4", str(aligned)])

        run([
            "java", "-jar", str(APKSIGNER), "sign",
            "--ks", str(DEMO_KEYSTORE),
            "--ks-key-alias", "demo",
            "--ks-pass", "file:" + str(storepass_file),
            "--key-pass", "file:" + str(keypass_file),
            "--v4-signing-enabled", "true",
            "--min-sdk-version", "21",
            "--out", str(signed),
            str(aligned),
        ])

        idsig = pathlib.Path(str(signed) + ".idsig")
        if not idsig.is_file() or idsig.stat().st_size == 0:
            raise RuntimeError("Apksigner did not produce a non-empty v4 .idsig file")

        verification = run([
            "java", "-jar", str(APKSIGNER), "verify",
            "--print-certs", "--verbose",
            "--min-sdk-version", "21",
            "--v4-signature-file", str(idsig),
            str(signed),
        ])
        if "Verified using v4 scheme (APK Signature Scheme v4): true" not in verification:
            raise RuntimeError("APK v4 signature verification was not reported as successful")

    print("APK decode/build/align/sign/verify smoke tests passed.")


if __name__ == "__main__":
    main()
