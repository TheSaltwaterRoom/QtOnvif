#include "ConfigLoader.h"
#include <QFileInfo>
#include <QSettings>
#include <QDebug>

QtOnvif::Result<Settings> loadSettings(const QStringList &arguments)
{
    const int index = arguments.indexOf("--config");
    const auto path = index < 0 ? QStringLiteral(QTONVIF_DEFAULT_CONFIG)
                                : arguments.value(index + 1);
    if (!QFileInfo(path).isFile())
        return QtOnvif::Status::failure("Missing config. Use --config <camera.ini>");

    QSettings ini(path, QSettings::IniFormat);
    Settings settings;
    auto &camera = settings.camera;
    camera.deviceUrl = QUrl(ini.value("Camera/DeviceUrl").toString());
    camera.username = ini.value("Camera/Username").toString();
    camera.password = ini.value("Camera/Password").toString();
    camera.connectTimeout = ini.value("Network/ConnectTimeout", 5).toInt();
    camera.sendTimeout = ini.value("Network/SendTimeout", 5).toInt();
    camera.receiveTimeout = ini.value("Network/ReceiveTimeout", 5).toInt();
    settings.localIPv4 = ini.value("Network/LocalIPv4", "0.0.0.0").toString();
    if (!camera.deviceUrl.userInfo().isEmpty())
        return QtOnvif::Status::failure("Use Username and Password instead of URL credentials");
    if (ini.status() != QSettings::NoError)
        return QtOnvif::Status::failure("Cannot read INI file");
    return settings;
}

bool check(const QtOnvif::Status &result)
{
    if (!result.success)
        qCritical().noquote() << result.errorCode << result.errorMessage;
    return result.success;
}

int fail(const QString &message)
{
    qCritical().noquote() << message;
    return 1;
}
