#pragma once
#include <QtOnvif/CameraConfig.h>
#include <QtOnvif/Result.h>
#include <QLoggingCategory>
#include <functional>
#include "soapH.h"

namespace QtOnvif {

QUrl logUrl(const QUrl &url);
bool trustedEndpoint(const CameraConfig &config, const QUrl &url);

Status invoke(struct soap *ctx, const CameraConfig &config, const QUrl &endpoint,
              const char *operation, const std::function<int()> &request);

} // namespace QtOnvif
