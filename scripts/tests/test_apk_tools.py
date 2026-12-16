#!/usr/bin/env python3
"""Smoke-test the bundled Android toolchain without requiring a device."""

import pathlib
import subprocess
import tempfile
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
TOOLS = ROOT / "dist" / "all" / "tools"
ZIPALIGN = ROOT / "dist" / "linux" / "bin" / "zipalign"
APKTOOL = TOOLS / "apktool.jar"
APKSIGNER = TOOLS / "apksigner.jar"
DEMO_KEYSTORE = TOOLS / "demo.jks"


def run(command):
    result = subprocess.run(command, text=True, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, check=False)
    print("$ " + " ".join(map(str, command)))
    print(result.stdout)
    if result.returncode:
        raise RuntimeError("Command failed with exit code {}".format(result.returncode))
    return result.stdout


def main():
    for path in (ZIPALIGN, APKTOOL, APKSIGNER, DEMO_KEYSTORE):
        if not path.is_file():
            raise RuntimeError("Required tool or fixture is missing: {}".format(path))

    version = run(["java", "-jar", str(APKTOOL), "-version"]).strip()
    if version != "3.0.3":
        raise RuntimeError("Unexpected Apktool version: {}".format(version))

    with tempfile.TemporaryDirectory(prefix="apk-editor-studio-ci-") as directory:
        directory = pathlib.Path(directory)
        source = directory / "source.apk"
        aligned = directory / "aligned.apk"
        signed = directory / "signed.apk"

        # This smoke test targets the ZIP alignment and signing toolchain.
        with zipfile.ZipFile(source, "w", zipfile.ZIP_DEFLATED) as archive:
            archive.writestr("AndroidManifest.xml", b"APK Editor Studio CI signing smoke test")
            archive.writestr("assets/smoke-test.txt", b"alignment and signing test")

        run([str(ZIPALIGN), "-P", "16", "-f", "4", str(source), str(aligned)])
        run([str(ZIPALIGN), "-c", "-P", "16", "4", str(aligned)])

        run([
            "java", "-jar", str(APKSIGNER), "sign",
            "--ks", str(DEMO_KEYSTORE),
            "--ks-key-alias", "demo",
            "--ks-pass", "pass:123456",
            "--key-pass", "pass:123456",
            "--v4-signing-enabled", "true",
            "--out", str(signed),
            str(aligned),
        ])

        idsig = pathlib.Path(str(signed) + ".idsig")
        if not idsig.is_file() or idsig.stat().st_size == 0:
            raise RuntimeError("Apksigner did not produce a non-empty v4 .idsig file")

        verification = run([
            "java", "-jar", str(APKSIGNER), "verify",
            "--print-certs", "--verbose",
            "--v4-signature-file", str(idsig),
            str(signed),
        ])
        if "Verified using v4 scheme (APK Signature Scheme v4): true" not in verification:
            raise RuntimeError("APK v4 signature verification was not reported as successful")

    print("APK toolchain smoke tests passed.")


if __name__ == "__main__":
    main()
