// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "idle.h"
#include "translations.h"

#include <KAboutData>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        qputenv("QT_QUICK_CONTROLS_STYLE", "org.kde.desktop");
    }

    QGuiApplication application(argc, argv);

    KLocalizedString::setApplicationDomain("planksaver");
    // Dropped-in translations and the chosen language, before anything is translated
    Translations::setup("planksaver");
    KAboutData aboutData(u"planksaver"_s,
                         i18n("PlankSaver"),
                         QStringLiteral(PROJECT_VERSION),
                         i18n("A screen saver for Plasma Bigscreen"),
                         KAboutLicense::GPL_V2,
                         i18n("© 2026 PlankSaver contributors"),
                         i18n("Not made by KDE."),
                         u"https://github.com/plankstream/planksaver"_s);
    aboutData.setBugAddress("https://github.com/plankstream/planksaver/issues");
    aboutData.setLicense(KAboutLicense::GPL_V2, KAboutLicense::OrLaterVersions);
    aboutData.setDesktopFileName(u"io.github.plankstream.PlankSaver"_s);
    KAboutData::setApplicationData(aboutData);
    QGuiApplication::setWindowIcon(QIcon::fromTheme(u"io.github.plankstream.PlankSaver"_s, QIcon(u":/io.github.plankstream.PlankSaver.svg"_s)));

    QCommandLineParser parser;
    aboutData.setupCommandLine(&parser);
    const QCommandLineOption background(u"background"_s, i18n("Run in the background, showing the screen saver when nothing is pressed for a while"));
    parser.addOption(background);
    const QCommandLineOption anySession(u"any-session"_s, i18n("Also outside Plasma Bigscreen"));
    parser.addOption(anySession);
    parser.process(application);
    aboutData.processCommandLine(&parser);

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    if (parser.isSet(background)) {
        // Plasma's desktop has its own screen locking; this is for Plasma Bigscreen
        if (!qEnvironmentVariable("PLASMA_PLATFORM").contains(u"mediacenter"_s) && !parser.isSet(anySession)) {
            return 0;
        }
        // No window until it's time, so closing nothing mustn't end it
        application.setQuitOnLastWindowClosed(false);
        engine.loadFromModule("io.github.plankstream.planksaver", "Saver");
    } else {
        engine.loadFromModule("io.github.plankstream.planksaver", "Main");
    }

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    return application.exec();
}
