#include "SoapClient.h"
#include "httpda.h"

namespace QtOnvif {

Q_LOGGING_CATEGORY(soapLog, "qtonvif.soap")

QUrl logUrl(const QUrl &url)
{
    return url.adjusted(QUrl::RemoveUserInfo | QUrl::RemoveQuery | QUrl::RemoveFragment);
}

bool trustedEndpoint(const CameraConfig &config, const QUrl &url)
{
    // Never forward camera credentials to another host advertised in a response.
    return url.isValid() && !url.host().isEmpty() && url.userInfo().isEmpty()
        && url.host() == config.deviceUrl.host() && url.scheme() == "http"
        && config.deviceUrl.scheme() == "http";
}

Status invoke(struct soap *ctx, const CameraConfig &config, const QUrl &endpoint,
              const char *operation, const std::function<int()> &request)
{
    if (!trustedEndpoint(config, endpoint))
        return Status::failure("Expected an HTTP endpoint on the configured camera host");
    if (config.connectTimeout <= 0 || config.sendTimeout <= 0 || config.receiveTimeout <= 0)
        return Status::failure("Timeouts must be positive seconds");

    soap_set_version(ctx, 2);
    ctx->connect_timeout = config.connectTimeout;
    ctx->send_timeout = config.sendTimeout;
    ctx->recv_timeout = config.receiveTimeout;
    int code = soap_register_plugin(ctx, http_da);
    if (code != SOAP_OK)
        return Status::failure("Cannot register HTTP Digest", code);

    qCDebug(soapLog) << operation << logUrl(endpoint);
    code = request();
    qCDebug(soapLog) << operation << "First request result:" << code;
    if (code == 401 && ctx->authrealm && !config.username.isEmpty())
    {
        const auto user = config.username.toUtf8();
        const auto password = config.password.toUtf8();
        http_da_info auth{};
        http_da_save(ctx, &auth, ctx->authrealm, user.constData(), password.constData());
        if (auth.nonce && *auth.nonce)
        {
            code = request();
            qCDebug(soapLog) << operation << "Digest retry result:" << code;
        }
        http_da_release(ctx, &auth);
    }
    if (code == SOAP_OK)
        return {};

    QString reason = QString::fromUtf8(soap_fault_string(ctx));
    if (reason.isEmpty())
        reason = code == 401 ? "Authentication failed" : "SOAP or transport failure";
    if (!config.password.isEmpty())
        reason.replace(config.password, "***");
    if (!config.username.isEmpty())
        reason.replace(config.username, "***");
    return Status::failure(QString("%1 (%2): %3").arg(operation).arg(code).arg(reason), code);
}

} // namespace QtOnvif
