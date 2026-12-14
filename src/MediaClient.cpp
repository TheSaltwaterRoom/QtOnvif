#include <QtOnvif/MediaClient.h>
#include "SoapClient.h"
#include "soapMediaBindingProxy.h"
#include <QAuthenticator>
#include <QEventLoop>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSaveFile>

namespace QtOnvif {

Q_LOGGING_CATEGORY(mediaLog, "qtonvif.media")

Result<QList<MediaProfile>> MediaClient::getProfiles() const
{
    const auto url = m_endpoint.toEncoded();
    MediaBindingProxy proxy(url.constData());
    _trt__GetProfiles request{};
    _trt__GetProfilesResponse response{};
    const auto status = invoke(proxy.soap, m_config, m_endpoint, "GetProfiles", [&] {
        return proxy.GetProfiles(&request, response);
    });
    if (!status.success)
        return status;
    QList<MediaProfile> profiles;
    qCDebug(mediaLog) << "Profile count:" << response.Profiles.size();
    for (const auto *entry : response.Profiles)
    {
        if (!entry)
            continue;

        MediaProfile profile;
        profile.name = QString::fromStdString(entry->Name);
        profile.token = QString::fromStdString(entry->token);
        qCDebug(mediaLog) << "Profile:" << profile.name << "Token:" << profile.token;
        if (const auto *source = entry->VideoSourceConfiguration)
        {
            profile.videoSourceToken = QString::fromStdString(source->SourceToken);
            qCDebug(mediaLog) << "VideoSourceConfiguration:" << source->Name << source->token
                              << "SourceToken:" << profile.videoSourceToken;
        }
        if (const auto *encoder = entry->VideoEncoderConfiguration)
        {
            profile.videoEncoderToken = QString::fromStdString(encoder->token);
            profile.encoding = QString::fromUtf8(soap_tt__VideoEncoding2s(proxy.soap, encoder->Encoding));
            if (encoder->Resolution)
                profile.resolution = QSize(encoder->Resolution->Width, encoder->Resolution->Height);
            qCDebug(mediaLog) << "Encoder:" << encoder->Name << profile.videoEncoderToken
                              << profile.encoding << profile.resolution << "Quality:" << encoder->Quality;
            if (const auto *rate = encoder->RateControl)
                qCDebug(mediaLog) << "FrameRateLimit:" << rate->FrameRateLimit
                                  << "EncodingInterval:" << rate->EncodingInterval
                                  << "BitrateLimit (kbps):" << rate->BitrateLimit;
        }
        if (const auto *ptz = entry->PTZConfiguration)
        {
            profile.ptzConfigurationToken = QString::fromStdString(ptz->token);
            profile.ptzNodeToken = QString::fromStdString(ptz->NodeToken);
            qCDebug(mediaLog) << "PTZConfiguration:" << ptz->Name << profile.ptzConfigurationToken
                              << "NodeToken:" << profile.ptzNodeToken;
            if (ptz->DefaultContinuousPanTiltVelocitySpace)
                qCDebug(mediaLog) << "VelocitySpace:" << *ptz->DefaultContinuousPanTiltVelocitySpace;
        }
        profiles.append(profile);
    }
    return profiles;
}

static Result<QUrl> mediaUrl(const tt__MediaUri *uri)
{
    if (!uri)
        return Status::failure("Missing MediaUri");
    const QUrl result(QString::fromStdString(uri->Uri));
    if (!result.isValid() || result.host().isEmpty())
        return Status::failure("Invalid MediaUri");
    qCDebug(mediaLog) << "URI:" << logUrl(result)
                      << "InvalidAfterConnect:" << uri->InvalidAfterConnect
                      << "InvalidAfterReboot:" << uri->InvalidAfterReboot << "Timeout:" << uri->Timeout;
    return result;
}

Result<QUrl> MediaClient::getStreamUri(const QString &profileToken) const
{
    const auto url = m_endpoint.toEncoded();
    MediaBindingProxy proxy(url.constData());
    _trt__GetStreamUri request{};
    _trt__GetStreamUriResponse response{};
    tt__Transport transport{};
    transport.Protocol = tt__TransportProtocol__RTSP;
    tt__StreamSetup setup{};
    setup.Stream = tt__StreamType__RTP_Unicast;
    setup.Transport = &transport;
    request.StreamSetup = &setup;
    request.ProfileToken = profileToken.toStdString();
    const auto status = invoke(proxy.soap, m_config, m_endpoint, "GetStreamUri", [&] {
        return proxy.GetStreamUri(&request, response);
    });
    if (!status.success)
        return status;
    return mediaUrl(response.MediaUri);
}

Result<QUrl> MediaClient::getSnapshotUri(const QString &profileToken) const
{
    const auto url = m_endpoint.toEncoded();
    MediaBindingProxy proxy(url.constData());
    _trt__GetSnapshotUri request{};
    _trt__GetSnapshotUriResponse response{};
    request.ProfileToken = profileToken.toStdString();
    const auto status = invoke(proxy.soap, m_config, m_endpoint, "GetSnapshotUri", [&] {
        return proxy.GetSnapshotUri(&request, response);
    });
    if (!status.success)
        return status;
    return mediaUrl(response.MediaUri);
}

Result<> MediaClient::downloadSnapshot(const QUrl &url, const QString &path) const
{
    if (!trustedEndpoint(m_config, url))
        return Status::failure("Invalid or untrusted snapshot URL");
    QNetworkAccessManager manager;
    bool attempted = false;
    QObject::connect(&manager, &QNetworkAccessManager::authenticationRequired,
                     &manager, [&](QNetworkReply *, QAuthenticator *auth) {
        if (!attempted)
        {
            attempted = true;
            auth->setUser(m_config.username);
            auth->setPassword(m_config.password);
        }
    });

    QNetworkRequest request(url);
    request.setTransferTimeout(5000);
    request.setRawHeader("Accept", "image/jpeg");
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    QEventLoop loop;
    auto *reply = manager.get(request);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    if (!reply->isFinished())
        loop.exec();

    const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    qCDebug(mediaLog) << "DownloadSnapshot:" << logUrl(url) << "HTTP:" << http;
    if (reply->error() != QNetworkReply::NoError || http != 200)
        return Status::failure("Snapshot download failed", http ? http : -1);

    const auto bytes = reply->readAll();
    if (!bytes.startsWith(QByteArray::fromHex("FFD8")))
        return Status::failure("Expected JPEG data");

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return Status::failure(file.errorString());
    qCDebug(mediaLog) << "Saved:" << path << bytes.size() << "bytes";
    return {};
}

} // namespace QtOnvif
