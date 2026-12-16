#include "windows/downloader.h"
#include "base/utils.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QNetworkReply>
#include <QSaveFile>

Downloader::Downloader(const QString &title, const QUrl &downloadUrl, const QString &outputDirectory,
                       QWidget *parent, const QString &expectedSha256)
    : ProgressDialog(parent)
{
    setWindowTitle(tr("Downloading"));

    //: "%1" will be replaced with a title of the downloaded file.
    setPrimaryText(tr("Downloading %1...").arg(title));
    setProgressMaximum(1);

    QNetworkRequest request;
    request.setUrl(downloadUrl);
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);

    auto reply = http.get(request);

    connect(reply, &QNetworkReply::finished, this, [=]() {
        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray data = reply->readAll();
            if (!expectedSha256.isEmpty()) {
                const QByteArray actual = QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
                if (actual.compare(expectedSha256.toLatin1(), Qt::CaseInsensitive) != 0) {
                    const QString message = tr("The downloaded file failed SHA-256 integrity verification.");
                    QMessageBox::warning(parent, {}, message);
                    emit error(message);
                    reply->deleteLater();
                    close();
                    return;
                }
            }

            QDir().mkpath(outputDirectory);
            const QString outputPath = QString("%1/%2").arg(outputDirectory, downloadUrl.fileName());
            QSaveFile output(outputPath);
            if (output.open(QFile::WriteOnly) && output.write(data) == data.size() && output.commit()) {
                emit success(outputPath);
            } else {
                output.cancelWriting();
                //: "%1" will be replaced with a title of the downloaded file.
                const QString message(tr("Could not save %1:"));
                const QString details = output.errorString();
                QMessageBox::warning(parent, {}, QString("%1\n%2").arg(message.arg(title), details));
                emit error(details);
            }
        } else {
            //: "%1" will be replaced with a title of the downloaded file.
            const QString message(tr("Could not download %1:"));
            QMessageBox::warning(parent, {}, QString("%1\n%2").arg(message.arg(title), reply->errorString()));
            emit error(reply->errorString());
        }
        reply->deleteLater();
        close();
    });

    connect(reply, &QNetworkReply::downloadProgress, this, [=](qint64 bytesReceived, qint64 bytesTotal) {
        setProgressMaximum(bytesTotal);
        setProgressValue(bytesReceived);
    });

    adjustSize();
    resize(Utils::scale(400, 0));
}
