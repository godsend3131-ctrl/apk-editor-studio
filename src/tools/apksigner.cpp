#include "tools/apksigner.h"
#include "base/jarprocess.h"
#include "base/application.h"
#include "base/settings.h"
#include "base/utils.h"
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTemporaryFile>

namespace
{
    QTemporaryFile *createPasswordFile(const QString &password, QObject *parent)
    {
        auto file = new QTemporaryFile(parent);
        file->setAutoRemove(true);
        if (!file->open()) {
            delete file;
            return nullptr;
        }
        if (!file->setPermissions(QFile::ReadOwner | QFile::WriteOwner)) {
            delete file;
            return nullptr;
        }
        const QByteArray secret = password.toUtf8();
        if (file->write(secret) != secret.size() || !file->flush()) {
            delete file;
            return nullptr;
        }
        // Close before launching the child process so Windows can reopen it.
        file->close();
        return file;
    }

    bool copyFileAtomically(const QString &sourcePath, const QString &destinationPath, QString &error)
    {
        QFile source(sourcePath);
        if (!source.open(QIODevice::ReadOnly)) {
            error = source.errorString();
            return false;
        }

        QSaveFile destination(destinationPath);
        if (!destination.open(QIODevice::WriteOnly)) {
            error = destination.errorString();
            return false;
        }

        char buffer[64 * 1024];
        qint64 bytesRead = 0;
        while ((bytesRead = source.read(buffer, sizeof(buffer))) > 0) {
            if (destination.write(buffer, bytesRead) != bytesRead) {
                error = destination.errorString();
                destination.cancelWriting();
                source.close();
                return false;
            }
        }
        if (source.error() != QFile::NoError) {
            error = source.errorString();
            destination.cancelWriting();
            source.close();
            return false;
        }
        source.close();

        if (!destination.commit()) {
            error = destination.errorString();
            destination.cancelWriting();
            return false;
        }
        return true;
    }

    bool saveBytesAtomically(const QString &destinationPath, const QByteArray &data, QString &error)
    {
        QSaveFile destination(destinationPath);
        if (!destination.open(QIODevice::WriteOnly)) {
            error = destination.errorString();
            return false;
        }
        if (destination.write(data) != data.size() || !destination.commit()) {
            error = destination.errorString();
            destination.cancelWriting();
            return false;
        }
        return true;
    }
}

void Apksigner::Sign::run()
{
    emit started();

    // Never put signing secrets in command-line arguments. apksigner supports
    // password sources backed by short-lived files; QTemporaryFile removes
    // them automatically when the process has finished.
    auto keystorePasswordFile = createPasswordFile(keystorePassword, this);
    auto keyPasswordFile = createPasswordFile(keyPassword, this);
    if (!keystorePasswordFile || !keyPasswordFile) {
        delete keystorePasswordFile;
        delete keyPasswordFile;
        resultOutput = "Could not create secure temporary password files.";
        emit finished(false);
        return;
    }

    // Use a unique temporary path rather than a predictable sibling filename;
    // never overwrite or delete a user-owned file such as "original.apk.signed".
    auto signedApkFile = new QTemporaryFile(QDir::tempPath() + "/apk-editor-studio-signed-XXXXXX.apk", this);
    signedApkFile->setAutoRemove(true);
    if (!signedApkFile->open()) {
        delete signedApkFile;
        keystorePasswordFile->deleteLater();
        keyPasswordFile->deleteLater();
        resultOutput = "Could not create a temporary output APK.";
        emit finished(false);
        return;
    }
    const QString signedPath = signedApkFile->fileName();
    signedApkFile->close();
    QFile::remove(signedPath);
    const QString signedIdsigPath = signedPath + ".idsig";

    const bool v4Required = app->settings->getApksignerPath().isEmpty();
    QStringList arguments;
    arguments << "sign";
    arguments << "--out" << signedPath;
    arguments << "--ks" << keystorePath;
    arguments << "--ks-key-alias" << keyAlias;
    arguments << "--ks-pass" << QString("file:%1").arg(keystorePasswordFile->fileName());
    arguments << "--key-pass" << QString("file:%1").arg(keyPasswordFile->fileName());
    if (v4Required) {
        arguments << "--v4-signing-enabled" << "true";
    }
    arguments << target;

    auto process = new JarProcess(this);
    connect(process, &JarProcess::finished, this, [=](bool success, const QString &output) {
        keystorePasswordFile->deleteLater();
        keyPasswordFile->deleteLater();
        process->deleteLater();
        if (!success) {
            QFile::remove(signedPath);
            QFile::remove(signedIdsigPath);
            signedApkFile->deleteLater();
            resultOutput = output;
            emit finished(false);
            return;
        }

        // Verify the staged APK before touching the original file.
        auto verification = new Apksigner::Verify(signedPath, this);
        connect(verification, &Command::finished, this, [=](bool verified) {
            const bool signatureValid = verified && (!v4Required || verification->hasV4Scheme());
            if (!signatureValid) {
                resultOutput = output + "\nSignature verification failed; the original APK was preserved.";
                QFile::remove(signedPath);
                QFile::remove(signedIdsigPath);
                signedApkFile->deleteLater();
                emit finished(false);
                verification->deleteLater();
                return;
            }

            QString fileError;
            bool replaced = false;
            const QString targetIdsigPath = target + ".idsig";
            if (v4Required) {
                QFile newIdsig(signedIdsigPath);
                if (!newIdsig.open(QIODevice::ReadOnly)) {
                    fileError = "Could not read the generated v4 signature file: " + newIdsig.errorString();
                } else {
                    const QByteArray newIdsigData = newIdsig.readAll();
                    const bool idsigRead = newIdsig.error() == QFile::NoError && !newIdsigData.isEmpty();
                    newIdsig.close();

                    bool hadOldIdsig = QFile::exists(targetIdsigPath);
                    QByteArray oldIdsigData;
                    if (idsigRead && hadOldIdsig) {
                        QFile oldIdsig(targetIdsigPath);
                        if (!oldIdsig.open(QIODevice::ReadOnly)) {
                            fileError = "Could not preserve the previous v4 signature file: " + oldIdsig.errorString();
                        } else {
                            oldIdsigData = oldIdsig.readAll();
                            if (oldIdsig.error() != QFile::NoError) {
                                fileError = "Could not read the previous v4 signature file: " + oldIdsig.errorString();
                            }
                            oldIdsig.close();
                        }
                    }

                    if (!idsigRead && fileError.isEmpty()) {
                        fileError = "The generated v4 signature file is empty or unreadable.";
                    }

                    if (fileError.isEmpty() && copyFileAtomically(signedIdsigPath, targetIdsigPath, fileError)) {
                        if (copyFileAtomically(signedPath, target, fileError)) {
                            replaced = true;
                        } else {
                            QString restoreError;
                            if (hadOldIdsig) {
                                if (!saveBytesAtomically(targetIdsigPath, oldIdsigData, restoreError)) {
                                    QFile::remove(targetIdsigPath);
                                    fileError += "\nCould not restore the previous .idsig file; removed the mismatched sidecar: " + restoreError;
                                }
                            } else {
                                QFile::remove(targetIdsigPath);
                            }
                        }
                    }
                }
            } else if (copyFileAtomically(signedPath, target, fileError)) {
                // A custom signer may not produce v4; remove any stale sidecar
                // only after the new APK has been committed successfully.
                QFile::remove(targetIdsigPath);
                replaced = true;
            }

            resultOutput = output;
            if (replaced) {
                resultOutput += "\nSignature verification passed.";
            } else {
                resultOutput += "\nThe signed APK could not safely replace the original: " + fileError;
            }
            QFile::remove(signedPath);
            QFile::remove(signedIdsigPath);
            signedApkFile->deleteLater();
            emit finished(replaced);
            verification->deleteLater();
        });
        verification->run();
    });
    process->run(getPath(), arguments);
}

const QString &Apksigner::Sign::output() const
{
    return resultOutput;
}

void Apksigner::Verify::run()
{
    emit started();

    QStringList arguments;
    arguments << "verify";
    arguments << "--print-certs";
    arguments << "--verbose";
    if (app->settings->getApksignerPath().isEmpty() && QFile::exists(apkPath + ".idsig")) {
        arguments << "--v4-signature-file" << (apkPath + ".idsig");
    }
    arguments << apkPath;

    auto process = new JarProcess(this);
    connect(process, &JarProcess::finished, this, [=](bool success, const QString &output) {
        resultSignersInfo.clear();
        QRegularExpression signerCountRegex("^Number of signers: (\\d+)$");
        signerCountRegex.setPatternOptions(QRegularExpression::MultilineOption);
        const int signerCount = signerCountRegex.match(output).captured(1).toInt();
        for (int i = 1; i <= signerCount; ++i) {
            QString signerInfo;
            QRegularExpression signerInfoRegex(QString("^Signer #%1 .+$").arg(i));
            signerInfoRegex.setPatternOptions(QRegularExpression::MultilineOption);
            auto it = signerInfoRegex.globalMatch(output);
            while (it.hasNext()) {
                auto match = it.next();
                signerInfo.append(match.captured(0) + '\n');
            }
            resultSignersInfo.append(signerInfo);
        }
        QRegularExpression v1SchemeRegex("^Verified using v1 scheme \\(JAR signing\\): true$");
        v1SchemeRegex.setPatternOptions(QRegularExpression::MultilineOption);
        QRegularExpression v2SchemeRegex("^Verified using v2 scheme \\(APK Signature Scheme v2\\): true$");
        v2SchemeRegex.setPatternOptions(QRegularExpression::MultilineOption);
        QRegularExpression v3SchemeRegex("^Verified using v3 scheme \\(APK Signature Scheme v3\\): true$");
        v3SchemeRegex.setPatternOptions(QRegularExpression::MultilineOption);
        QRegularExpression v4SchemeRegex("^Verified using v4 scheme \\(APK Signature Scheme v4\\): true$");
        v4SchemeRegex.setPatternOptions(QRegularExpression::MultilineOption);
        resultV1Scheme = output.contains(v1SchemeRegex);
        resultV2Scheme = output.contains(v2SchemeRegex);
        resultV3Scheme = output.contains(v3SchemeRegex);
        resultV4Scheme = output.contains(v4SchemeRegex);
        emit finished(success);
        process->deleteLater();
    });
    process->run(getPath(), arguments);
}

bool Apksigner::Verify::hasV1Scheme() const
{
    return resultV1Scheme;
}

bool Apksigner::Verify::hasV2Scheme() const
{
    return resultV2Scheme;
}

bool Apksigner::Verify::hasV3Scheme() const
{
    return resultV3Scheme;
}

bool Apksigner::Verify::hasV4Scheme() const
{
    return resultV4Scheme;
}

const QStringList &Apksigner::Verify::signersInfo() const
{
    return resultSignersInfo;
}

void Apksigner::Version::run()
{
    emit started();
    auto process = new JarProcess(this);
    connect(process, &JarProcess::finished, this, [=](bool success, const QString &output) {
        if (success) {
            resultVersion = output;
        }
        emit finished(success);
        process->deleteLater();
    });
    process->run(getPath(), {"--version"});
}

const QString &Apksigner::Version::version() const
{
    return resultVersion;
}

QString Apksigner::getPath()
{
    const QString path = Utils::toAbsolutePath(app->settings->getApksignerPath());
    return !path.isEmpty() ? path : getDefaultPath();
}

QString Apksigner::getDefaultPath()
{
    return Utils::getSharedPath("tools/apksigner.jar");
}
