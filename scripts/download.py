#!/usr/bin/env python3

import hashlib
import os
import sys
from urllib.request import urlretrieve
from zipfile import ZipFile

APKTOOL_VERSION = '3.0.3'
APKTOOL_SHA256 = 'dbf930b076c6b9be08d57c449cacefc3bdd6b71ebd59b3066fc0e1f5b14f9423'
BUILD_TOOLS_VERSION = '37.0.0'
BUILD_TOOLS_SHA1 = {
    'windows': 'e9c97e26b5b5678002e9d3fed632c841ae62d99f',
    'linux': '70954e99f4c3d9d46ee70fa32624672fe7cd6ebe',
    'macosx': 'eb080751b2b2028eb3604f571027d6f7b3c46321',
}


def unzip(z, src, dst, binary=False):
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
    s = '\\r%5.1f%% %*d / %d KB' % (percent, len(str(totalsize)), bytesdone / 1024, totalsize / 1024)
    sys.stderr.write(s)
    if bytesdone >= totalsize:
        sys.stderr.write('\\n')


def file_digest(path, algorithm):
    digest = hashlib.new(algorithm)
    with open(path, 'rb') as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def download(url, destination, expected_sha256=None, expected_sha1=None):
    temporary = destination + '.download'
    try:
        urlretrieve(url, temporary, progress)
        if expected_sha256 and file_digest(temporary, 'sha256').lower() != expected_sha256.lower():
            raise RuntimeError('SHA-256 verification failed for ' + os.path.basename(destination))
        if expected_sha1 and file_digest(temporary, 'sha1').lower() != expected_sha1.lower():
            raise RuntimeError('SHA-1 verification failed for ' + os.path.basename(destination))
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
download(apktoolUrl, resolvePath('../dist/all/tools/apktool.jar'), expected_sha256=APKTOOL_SHA256)

# Download the latest stable Android SDK Build Tools from Google's repository.
print('(2/3) Downloading and verifying Android Build Tools...')
if sys.platform == 'win32':
    buildToolsPlatform = 'windows'
elif sys.platform == 'linux':
    buildToolsPlatform = 'linux'
elif sys.platform == 'darwin':
    buildToolsPlatform = 'macosx'
else:
    raise RuntimeError('Unsupported platform: ' + sys.platform)

buildToolsMajor = BUILD_TOOLS_VERSION.split('.')[0]
buildToolsArchive = 'build-tools_r{0}_{1}.zip'.format(buildToolsMajor, buildToolsPlatform)
buildToolsUrl = 'https://dl.google.com/android/repository/' + buildToolsArchive
download(buildToolsUrl, 'build-tools.zip', expected_sha1=BUILD_TOOLS_SHA1[buildToolsPlatform])

with ZipFile('build-tools.zip') as z:
    badFile = z.testzip()
    if badFile:
        raise RuntimeError('Corrupt Android Build Tools archive: ' + badFile)

    apksignerCandidates = [name for name in z.namelist() if name.endswith('/lib/apksigner.jar')]
    if len(apksignerCandidates) != 1:
        raise RuntimeError('Could not uniquely locate apksigner.jar in Android Build Tools archive')
    buildToolsRoot = apksignerCandidates[0].rsplit('/lib/apksigner.jar', 1)[0]
    apksignerMember = apksignerCandidates[0]
    zipalignMember = buildToolsRoot + '/' + resolveExecutableName('zipalign')
    if zipalignMember not in z.namelist():
        raise RuntimeError('Missing required Android Build Tools file: ' + zipalignMember)

    unzip(z, apksignerMember, resolvePath('../dist/all/tools/'))
    unzip(z, zipalignMember, resolvePlatformPath(), True)
    if sys.platform == 'win32':
        pthreadMembers = [
            name for name in z.namelist()
            if name.startswith(buildToolsRoot + '/') and os.path.basename(name).lower() == 'libwinpthread-1.dll'
        ]
        for pthread in pthreadMembers:
            unzip(z, pthread, resolvePlatformPath())
    elif sys.platform == 'linux':
        # zipalign is dynamically linked against libc++. Keep the library beside
        # the bundled binary so its $ORIGIN/lib64 RUNPATH works in the AppImage.
        libcxxMembers = [
            name for name in z.namelist()
            if name.startswith(buildToolsRoot + '/lib64/')
            and os.path.basename(name) in ('libc++.so', 'libc++.so.1')
        ]
        if not any(os.path.basename(name) == 'libc++.so' for name in libcxxMembers):
            raise RuntimeError('Missing required Android Build Tools library: lib64/libc++.so')
        lib64Directory = os.path.join(resolvePlatformPath(), 'lib64')
        os.makedirs(lib64Directory, exist_ok=True)
        for library in libcxxMembers:
            unzip(z, library, lib64Directory, True)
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
