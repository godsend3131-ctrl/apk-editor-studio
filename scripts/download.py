#!/usr/bin/env python3

import hashlib
import os
import sys
from urllib.request import urlretrieve
from zipfile import ZipFile

APKTOOL_VERSION = '3.0.3'
APKTOOL_SHA256 = 'dbf930b076c6b9be08d57c449cacefc3bdd6b71ebd59b3066fc0e1f5b14f9423'
BUILD_TOOLS_VERSION = '36.0.0'


def unzip(z, src, dst, binary=False):
    # Only extract known files from the trusted Android SDK archive.
    if src.startswith('/') or '..' in src.split('/'):
        raise ValueError('Unsafe archive path: ' + src)
    dst = os.path.join(dst, os.path.basename(src))
    with open(dst, 'wb') as f:
        f.write(z.read(src))
    if binary and sys.platform != 'win32':
        os.chmod(dst, 0o755)


def resolveExecutableName(path):
    return path if sys.platform != 'win32' else path + '.exe'


def resolvePath(path):
    return os.path.join(os.path.dirname(__file__), path)


def resolvePlatformPath():
    path = resolvePath('../dist')
    if sys.platform == 'win32':
        return os.path.join(path, 'windows/tools')
    elif sys.platform == 'linux':
        return os.path.join(path, 'linux/bin')
    elif sys.platform == 'darwin':
        return os.path.join(path, 'macos/app/Contents/MacOS')
    raise RuntimeError('Unsupported platform: ' + sys.platform)


def progress(blocknum, blocksize, totalsize):
    if totalsize <= 0:
        return
    bytesdone = min(blocknum * blocksize, totalsize)
    percent = bytesdone * 1e2 / totalsize
    s = '\r%5.1f%% %*d / %d KB' % (percent, len(str(totalsize)), bytesdone / 1024, totalsize / 1024)
    sys.stderr.write(s)
    if bytesdone >= totalsize:
        sys.stderr.write('\n')


def sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def download(url, destination, expected_sha256=None):
    temporary = destination + '.download'
    try:
        urlretrieve(url, temporary, progress)
        if expected_sha256 and sha256(temporary).lower() != expected_sha256.lower():
            raise RuntimeError('SHA-256 verification failed for ' + os.path.basename(destination))
        os.replace(temporary, destination)
    finally:
        if os.path.exists(temporary):
            os.remove(temporary)


# Prepare
os.makedirs(resolvePath('../dist/all/tools'), exist_ok=True)
os.makedirs(resolvePlatformPath(), exist_ok=True)

# Download the official, signed Apktool release from iBotPeaches/Apktool.
print('(1/3) Downloading and verifying Apktool...')
apktoolUrl = 'https://github.com/iBotPeaches/Apktool/releases/download/v{0}/apktool_{0}.jar'.format(APKTOOL_VERSION)
download(apktoolUrl, resolvePath('../dist/all/tools/apktool.jar'), APKTOOL_SHA256)

# Download Android SDK Build Tools (contains apksigner and zipalign).
print('(2/3) Downloading Android Build Tools...')
buildToolsUrl = 'https://dl.google.com/android/repository/build-tools_r{0}-{{}}.zip'.format(BUILD_TOOLS_VERSION)
if sys.platform == 'win32':
    buildToolsUrl = buildToolsUrl.format('windows')
elif sys.platform == 'linux':
    buildToolsUrl = buildToolsUrl.format('linux')
elif sys.platform == 'darwin':
    buildToolsUrl = buildToolsUrl.format('macosx')
download(buildToolsUrl, 'build-tools.zip')

with ZipFile('build-tools.zip') as z:
    badFile = z.testzip()
    if badFile:
        raise RuntimeError('Corrupt Android Build Tools archive: ' + badFile)
    required = ['android-16/lib/apksigner.jar',
                resolveExecutableName('android-16/zipalign')]
    for member in required:
        if member not in z.namelist():
            raise RuntimeError('Missing required Android Build Tools file: ' + member)
    unzip(z, 'android-16/lib/apksigner.jar', resolvePath('../dist/all/tools/'))
    unzip(z, resolveExecutableName('android-16/zipalign'), resolvePlatformPath(), True)
    if sys.platform == 'win32':
        pthread = 'android-16/libwinpthread-1.dll'
        if pthread in z.namelist():
            unzip(z, pthread, resolvePlatformPath())
os.remove('build-tools.zip')

# Download Android SDK Platform Tools (ADB).
print('(3/3) Downloading Android SDK Platform Tools...')
platformToolsUrl = 'https://dl.google.com/android/repository/platform-tools-latest-{}.zip'
if sys.platform == 'win32':
    platformToolsUrl = platformToolsUrl.format('windows')
elif sys.platform == 'linux':
    platformToolsUrl = platformToolsUrl.format('linux')
elif sys.platform == 'darwin':
    platformToolsUrl = platformToolsUrl.format('darwin')
download(platformToolsUrl, 'platform-tools.zip')

with ZipFile('platform-tools.zip') as z:
    badFile = z.testzip()
    if badFile:
        raise RuntimeError('Corrupt Android Platform Tools archive: ' + badFile)
    unzip(z, resolveExecutableName('platform-tools/adb'), resolvePlatformPath(), True)
    if sys.platform == 'win32':
        unzip(z, 'platform-tools/AdbWinApi.dll', resolvePlatformPath())
        unzip(z, 'platform-tools/AdbWinUsbApi.dll', resolvePlatformPath())
os.remove('platform-tools.zip')
