#include "presetbrowser.h"
#include "presetcollection.h"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>

namespace
{
void expect(bool condition, const char *message)
{
    if (!condition) {
        qFatal("%s", message);
    }
}

void addPreset(const QDir &library, const QString &path)
{
    expect(library.mkpath(path.section(u'/', 0, -2)), "Cannot create the collection.");
    QFile file(library.filePath(path));
    expect(file.open(QIODevice::WriteOnly), "Cannot create the preset file.");
}

void waitForRows(PresetBrowser &browser)
{
    QEventLoop loop;
    QObject::connect(&browser, &PresetBrowser::busyChanged, &loop, [&] {
        if (!browser.busy()) {
            loop.quit();
        }
    });
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    if (browser.busy()) {
        loop.exec();
    }
    expect(!browser.busy(), "The preset list did not finish loading.");
}

void expectRows(PresetBrowser &browser, const QStringList &keys)
{
    waitForRows(browser);
    expect(browser.rowCount() == keys.size(), "The row count is incorrect.");
    for (int i = 0; i < keys.size(); ++i) {
        expect(browser.keyAt(i) == keys[i], "The preset key is incorrect.");
    }
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    expect(directory.isValid(), "Cannot create the test library.");
    const QDir library(directory.path());
    addPreset(library, QStringLiteral("Crop/Fractal/Blue Echo.milk"));
    addPreset(library, QStringLiteral("Crop/Fractal/Red Echo.milk2"));
    addPreset(library, QStringLiteral("Other/Wave/Blue Echo.milk"));
    addPreset(library, QStringLiteral("Third/Hidden.milk"));

    PresetBrowser browser;
    const QStringList builtIns{QStringLiteral("Blue Sky")};
    const QString builtinKey = QStringLiteral("builtin:Blue Sky");
    const QString cropKey = QStringLiteral("file:Crop/Fractal/Blue Echo.milk");
    const QString otherKey = QStringLiteral("file:Other/Wave/Blue Echo.milk");

    browser.scan(QUrl::fromLocalFile(library.path()));
    browser.show({}, {}, builtIns, {});
    expectRows(browser, {QStringLiteral("builtin:"), QStringLiteral("folder:Crop"), QStringLiteral("folder:Other"),
                         QStringLiteral("folder:Third")});

    browser.show(QStringLiteral("folder:Crop"), {}, builtIns, {});
    expectRows(browser, {QStringLiteral("folder:Crop/Fractal")});
    browser.show(QStringLiteral("folder:Crop/Fractal"), {}, builtIns, {});
    expectRows(browser, {cropKey, QStringLiteral("file:Crop/Fractal/Red Echo.milk2")});

    browser.show({}, QStringLiteral("red"), builtIns, {});
    browser.show(QStringLiteral("folder:Crop"), QStringLiteral("ECHO  blue"), builtIns, {});
    expectRows(browser, {cropKey, otherKey});

    browser.show(QStringLiteral("favorites:"), {}, builtIns, {otherKey, QStringLiteral("file:Deleted.milk"), builtinKey});
    expectRows(browser, {otherKey, builtinKey});
    browser.scan({});
    expectRows(browser, {builtinKey});

    QFile rootPreset(library.filePath(QStringLiteral("Loose.milk")));
    expect(rootPreset.open(QIODevice::WriteOnly), "Cannot create a preset in the library.");
    rootPreset.close();
    browser.scan(QUrl::fromLocalFile(library.path()));
    browser.show(QStringLiteral("collections:"), {}, builtIns, {});
    expectRows(browser, {QStringLiteral("folder:Crop"), QStringLiteral("folder:Other"), QStringLiteral("folder:Third")});

    const auto selected = PresetCollection::scanPacks(library.path(),
        {QStringLiteral("Other"), QStringLiteral("Crop"), QStringLiteral("..")});
    expect(selected == QStringList{QStringLiteral("Crop/Fractal/Blue Echo.milk"),
                                   QStringLiteral("Crop/Fractal/Red Echo.milk2"),
                                   QStringLiteral("Other/Wave/Blue Echo.milk")},
           "Rotation includes a preset outside the selected collections.");
}
