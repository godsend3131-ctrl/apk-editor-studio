#include "tools/apksigner.h"
#include "base/jarprocess.h"
#include "base/application.h"
#include "base/settings.h"
#include "base/utils.h"
#include <QFile>
#include <QRegularExpression>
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

    QStringList arguments;
    arguments << "sign";
    arguments << "--ks" << keystorePath;
    arguments << "--ks-key-alias" << keyAlias;
    arguments << "--ks-pass" << QString("file:%1").arg(keystorePasswordFile->fileName());
    arguments << "--key-pass" << QString("file:%1").arg(keyPasswordFile->fileName());
    // The bundled Android Build Tools are kept current and support APK
    // Signature Scheme v4. Do not force this flag for a user-supplied signer.
    if (app->settings->getApksignerPath().isEmpty()) {
        arguments << "--v4-signing-enabled" << "true";
    }
    arguments << target;

    auto process = new JarProcess(this);
    connect(process, &JarProcess::finished, this, [=](bool success, const QString &output) {
        keystorePasswordFile->deleteLater();
        keyPasswordFile->deleteLater();
        process->deleteLater();
        if (!success) {
            resultOutput = output;
            emit finished(false);
            return;
        }

        // Verify the produced APK before reporting a successful signing operation.
        auto verification = new Apksigner::Verify(target, this);
        connect(verification, &Command::finished, this, [=](bool verified) {
            const bool v4Required = app->settings->getApksignerPath().isEmpty();
            const bool valid = verified && (!v4Required || verification->hasV4Scheme());
            resultOutput = output;
            if (valid) {
                resultOutput += "\nSignature verification passed.";
            } else if (verified && v4Required) {
                resultOutput += "\nSignature verification did not confirm the expected v4 .idsig signature.";
            } else {
                resultOutput += "\nSignature verification failed.";
            }
            emit finished(valid);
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
