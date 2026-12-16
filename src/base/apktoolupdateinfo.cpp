#include "base/apktoolupdateinfo.h"
#include "windows/downloader.h"
#include "base/application.h"
#include "base/settings.h"
#include "base/utils.h"
#include "tools/apktool.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace
{
    QJsonObject releaseObject(const QByteArray &metadata)
    {
        return QJsonDocument::fromJson(metadata).object();
    }

    QString releaseVersion(const QJsonObject &release)
    {
        QString version = release.value("tag_name").toString();
        if (version.startsWith('v')) {
            version.remove(0, 1);
        }
        return version;
    }
}

ApktoolUpdateInfo::ApktoolUpdateInfo(QObject *parent) : IUpdateInfo(parent)
{
    refresh();
}

QString ApktoolUpdateInfo::getApplicationName() const
{
    return "Apktool";
}

QString ApktoolUpdateInfo::getCurrentVersion() const
{
    return currentVersion;
}

QString ApktoolUpdateInfo::getLatestVersion() const
{
    return releaseVersion(releaseObject(metadata));
}

QString ApktoolUpdateInfo::getWhatsNewUrl() const
{
    return releaseObject(metadata).value("html_url").toString();
}

QIcon ApktoolUpdateInfo::getApplicationIcon() const
{
    return QIcon::fromTheme("apktool");
}

void ApktoolUpdateInfo::download(QWidget *parent)
{
    const QJsonObject release = releaseObject(metadata);
    const QString version = releaseVersion(release);
    const QJsonArray assets = release.value("assets").toArray();
    const QString expectedName = QString("apktool_%1.jar").arg(version);
    QString downloadUrl;
    QString expectedSha256;

    for (const QJsonValue &value : assets) {
        const QJsonObject asset = value.toObject();
        if (asset.value("name").toString() == expectedName) {
            downloadUrl = asset.value("browser_download_url").toString();
            QString digest = asset.value("digest").toString();
            if (digest.startsWith("sha256:")) {
                expectedSha256 = digest.mid(7);
            }
            break;
        }
    }

    const QUrl url(downloadUrl);
    if (version.isEmpty() || url.scheme() != "https" || url.host() != "github.com" ||
        !url.path().startsWith("/iBotPeaches/Apktool/releases/download/") ||
        expectedSha256.size() != 64) {
        QMessageBox::warning(parent, {}, tr("The official Apktool release metadata is invalid or incomplete."));
        return;
    }

    const QString outputPath = Utils::getLocalConfigPath("apktool");

    Downloader downloader(QString("Apktool v%1").arg(version), url, outputPath, parent, expectedSha256);
    connect(&downloader, &Downloader::success, this, [this](const QString &path) {
#ifndef PORTABLE
        const QString newApktoolPath = path;
#else
        const QString newApktoolPath = QDir(app->applicationDirPath()).relativeFilePath(path);
#endif
        app->settings->setApktoolPath(newApktoolPath);
        refresh();
        Apktool::reset();
    });
    downloader.exec();
}

void ApktoolUpdateInfo::refresh()
{
    currentVersion.clear();

    auto apktool = new Apktool::Version(this);
    connect(apktool, &Apktool::Version::finished, this, [=]() {
        currentVersion = apktool->version();
        emit updated();
        apktool->deleteLater();
    });
    apktool->run();

    // Read the latest stable release directly from the official upstream API,
    // rather than relying on a third-party mirror's manually maintained JSON.
    QNetworkRequest request(QUrl("https://api.github.com/repos/iBotPeaches/Apktool/releases/latest"));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setRawHeader("User-Agent", "APK Editor Studio");
    auto reply = http.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray data = reply->readAll();
            const QJsonObject release = releaseObject(data);
            const QString version = releaseVersion(release);
            if (!version.isEmpty() && !release.value("draft").toBool() &&
                !release.value("prerelease").toBool()) {
                metadata = data;
            } else {
                metadata.clear();
            }
        } else {
            metadata.clear();
        }
        emit updated();
        reply->deleteLater();
    });
}

bool ApktoolUpdateInfo::hasUpdates() const
{
    if (getCurrentVersion().isEmpty() && QFile::exists(Apktool::getPath())) {
        return false;
    }

    return IUpdateInfo::hasUpdates();
}
