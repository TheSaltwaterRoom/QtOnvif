#pragma once
#include <QtOnvif/CameraConfig.h>
#include <QtOnvif/Result.h>

struct Settings
{
    QtOnvif::CameraConfig camera;
    QString localIPv4;
};

QtOnvif::Result<Settings> loadSettings(const QStringList &arguments);
bool check(const QtOnvif::Status &result);
int fail(const QString &message);
