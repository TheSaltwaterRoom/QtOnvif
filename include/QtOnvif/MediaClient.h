#pragma once
#include "CameraConfig.h"
#include "Result.h"
#include <QSize>

namespace QtOnvif {

struct MediaProfile
{
    QString name, token;
    QString videoSourceToken, videoEncoderToken, encoding;
    QSize resolution;
    QString ptzConfigurationToken, ptzNodeToken;
};

class MediaClient
{
public:
    MediaClient(const CameraConfig &config, const QUrl &endpoint)
        : m_config(config), m_endpoint(endpoint) {}
    Result<QList<MediaProfile>> getProfiles() const;
    Result<QUrl> getStreamUri(const QString &profileToken) const;
    Result<QUrl> getSnapshotUri(const QString &profileToken) const;
    Result<> downloadSnapshot(const QUrl &url, const QString &path) const;

private:
    CameraConfig m_config;
    QUrl m_endpoint;
};

} // namespace QtOnvif
