#pragma once
#include <QUrl>

namespace QtOnvif {

struct CameraConfig
{
    QUrl deviceUrl;
    QString username;
    QString password;
    int connectTimeout = 5;
    int sendTimeout = 5;
    int receiveTimeout = 5;
};

} // namespace QtOnvif
