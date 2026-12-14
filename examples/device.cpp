#include "ConfigLoader.h"
#include <QtOnvif/Camera.h>
#include <QCoreApplication>
#include <QDebug>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto settings = loadSettings(app.arguments());
    if (!check(settings))
        return 1;
    QtOnvif::Camera camera(settings.data.camera);
    auto *device = camera.device();
    if (!check(device->getSystemDateAndTime()))
        return 1;
    if (app.arguments().contains("--set-time"))
    {
        if (!check(device->setSystemDateAndTime()) || !check(device->getSystemDateAndTime()))
            return 1;
    }
    if (!check(device->getDeviceInformation()) || !check(device->getCapabilities()))
        return 1;
    return check(camera.initialize()) ? 0 : 1;
}
