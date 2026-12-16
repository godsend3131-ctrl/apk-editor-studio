#include "tools/zipalign.h"
#include "base/application.h"
#include "base/process.h"
#include "base/settings.h"
#include "base/utils.h"
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QTemporaryFile>

void Zipalign::Align::run()
{
    emit started();

    // Use a unique temporary path so an existing user file is never overwritten.
    auto alignedFile = new QTemporaryFile(QDir::tempPath() + "/apk-editor-studio-aligned-XXXXXX", this);
    alignedFile->setAutoRemove(true);
    if (!alignedFile->open()) {
        resultOutput = "Could not create a temporary output file for zipalign.";
        delete alignedFile;
        emit finished(false);
        return;
    }
    const QString tempApk = alignedFile->fileName();
    alignedFile->close();
    QFile::remove(tempApk);

    QStringList arguments;
    // The bundled modern zipalign supports 16 KB page alignment for native
    // libraries. Preserve compatibility with older user-supplied binaries.
    if (app->settings->getZipalignPath().isEmpty()) {
        arguments << "-P" << "16";
    } else {
        arguments << "-p";
    }
    arguments << "-f";
    arguments << "4";
    arguments << apk;
    arguments << tempApk;

    auto process = new Process(this);
    connect(process, &Process::finished, this, [=](bool success, const QString &output) {
        bool operationSuccess = success;
        resultOutput = output;

        QFile aligned(tempApk);
        if (operationSuccess) {
            QSaveFile replacement(apk);
            if (!aligned.open(QIODevice::ReadOnly)) {
                operationSuccess = false;
                resultOutput += "\nCould not read the aligned temporary APK: " + aligned.errorString();
            } else if (!replacement.open(QIODevice::WriteOnly)) {
                operationSuccess = false;
                resultOutput += "\nCould not safely replace the APK: " + replacement.errorString();
            } else {
                char buffer[64 * 1024];
                qint64 bytesRead = 0;
                while ((bytesRead = aligned.read(buffer, sizeof(buffer))) > 0) {
                    if (replacement.write(buffer, bytesRead) != bytesRead) {
                        operationSuccess = false;
                        resultOutput += "\nCould not write the aligned APK: " + replacement.errorString();
                        break;
                    }
                }
                if (aligned.error() != QFile::NoError) {
                    operationSuccess = false;
                    resultOutput += "\nCould not read the aligned APK: " + aligned.errorString();
                }
                if (operationSuccess && !replacement.commit()) {
                    operationSuccess = false;
                    resultOutput += "\nCould not commit the aligned APK: " + replacement.errorString();
                }
                if (!operationSuccess) {
                    replacement.cancelWriting();
                }
            }
        }

        aligned.close();
        QFile::remove(tempApk);
        alignedFile->deleteLater();
        emit finished(operationSuccess);
        process->deleteLater();
    });
    process->run(getPath(), arguments);
}

const QString &Zipalign::Align::output() const
{
    return resultOutput;
}

QString Zipalign::getPath()
{
    const QString path = Utils::toAbsolutePath(app->settings->getZipalignPath());
    return !path.isEmpty() ? path : getDefaultPath();
}

QString Zipalign::getDefaultPath()
{
    return Utils::getBinaryPath("zipalign");
}
