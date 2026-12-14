#include "ConfigLoader.h"
#include <QtOnvif/Discovery.h>
#include <QCoreApplication>
#include <QDebug>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto settings = loadSettings(app.arguments());
    if (!check(settings))
        return 1;
    QtOnvif::Discovery discovery;
    const auto result = discovery.discover(settings.data.localIPv4);
    if (!check(result))
        return 1;
    qInfo() << "Devices found:" << result.data.size();
    return 0;
}
