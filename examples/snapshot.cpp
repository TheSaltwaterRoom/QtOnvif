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
    int index = 0;
    for (const auto &profile : profiles.data)
    {
        const auto uri = media->getSnapshotUri(profile.token);
        if (!check(uri))
            return 1;
        const auto path = QString("snapshot_%1.jpg").arg(++index);
        if (!check(media->downloadSnapshot(uri.data, path)))
            return 1;
    }
    return 0;
}
