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
    if (!check(camera.initialize()))
        return 1;
    auto *media = camera.media();
    if (!media)
        return fail("Media v1 service unavailable");
    const auto profiles = media->getProfiles();
    if (!check(profiles))
        return 1;
    for (const auto &profile : profiles.data)
    {
        qInfo() << "Profile:" << profile.name << profile.token;
        if (!check(media->getStreamUri(profile.token)) || !check(media->getSnapshotUri(profile.token)))
            return 1;
    }
    return 0;
}
