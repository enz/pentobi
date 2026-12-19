//-----------------------------------------------------------------------------
/** @file pentobi/Main.cpp
    @author Markus Enzenberger
    @copyright GNU General Public License version 3 or later */
//-----------------------------------------------------------------------------

#include <QCommandLineParser>
#include <QIcon>
#include <QLibraryInfo>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtGlobal>
#include <QTranslator>
#include "ImageProvider.h"
#include "PlayerModel.h"
#include "libboardgame_base/Log.h"

#if PENTOBI_USE_QAPPLICATION
#include <QApplication>
#else
#include <QGuiApplication>
#endif

using namespace Qt::StringLiterals;

//-----------------------------------------------------------------------------

namespace {

bool isSmallScreen()
{
    if (qApp->screens().empty())
    {
        LIBBOARDGAME_LOG("No screens found");
        return false;
    }
    auto size = qApp->screens().at(0)->physicalSize();
    auto width = size.width();
    auto height = size.height();
    auto inches = sqrt(width * width + height * height) / 25.4;
    LIBBOARDGAME_LOG("Main screen ", width, " mm x ", height, " mm, diag ",
                     round(inches * 10) / 10, " in");
    return inches < 11;
}

bool hasTouchInput()
{
    auto devices = QInputDevice::devices();
    if (devices.empty())
        return false;
    return devices.at(0)->type() == QInputDevice::DeviceType::TouchScreen;
}

} // namespace

//-----------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    libboardgame_base::LogInitializer log_initializer;
    QCoreApplication::setOrganizationName("Pentobi"_L1);
    QCoreApplication::setApplicationName("Pentobi"_L1);
#ifdef VERSION
    QCoreApplication::setApplicationVersion(QStringLiteral(VERSION));
#endif
#if PENTOBI_USE_QAPPLICATION
    // Native file dialogs with KDE theme plugin need QApplication
    QApplication app(argc, argv);
#else
    QGuiApplication app(argc, argv);
#endif
    QLocale locale;
    QTranslator qtTranslator;
    if (qtTranslator.load(locale, "qt"_L1, "_"_L1,
                          QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QCoreApplication::installTranslator(&qtTranslator);
    QTranslator translator;
    if (translator.load(locale, ":/i18n/pentobi"_L1, "_"_L1, ":/i18n"_L1))
        QCoreApplication::installTranslator(&translator);
    QIcon icon(":/qt/qml/PentobiGui/icon/pentobi-128.svg"_L1);
    app.setWindowIcon(icon);
    app.setDesktopFileName("io.sourceforge.pentobi"_L1);
    QCommandLineParser parser;
    parser.setApplicationDescription(
        app.translate("main", "computer opponent for the board game Blokus"));
    QCommandLineOption optionDesktop(
        "desktop"_L1,
        //: Description for command line option --desktop
        app.translate("main",
                      "Assume desktop (large screen, mouse/keyboard input)."));
    parser.addOption(optionDesktop);
    QCommandLineOption optionMaxLevel(
        "maxlevel"_L1,
        //: Description for command line option --maxlevel
        app.translate(
            "main", "Set maximum level to <n>."),
        "n"_L1,
        QString::number(Player::max_supported_level));
    parser.addOption(optionMaxLevel);
    QCommandLineOption optionNoBook(
        "nobook"_L1,
        //: Description for command line option --nobook
        app.translate("main", "Do not use opening books."));
    QCommandLineOption optionMobile(
        "mobile"_L1,
        //: Description for command line option --mobile
        app.translate(
            "main",
            "Assume phone (small screen, touch input, limited maximum level)."));
    parser.addOption(optionMobile);
    parser.addOption(optionNoBook);
    QCommandLineOption optionNoDelay(
        "nodelay"_L1,
        //: Description for command line option --nodelay
        app.translate("main", "Do not delay fast computer moves."));
    parser.addOption(optionNoDelay);
    QCommandLineOption optionSeed(
        "seed"_L1,
        //: Description for command line option --seed
        app.translate("main", "Set random seed to <n>."), "n"_L1);
    parser.addOption(optionSeed);
    QCommandLineOption optionThreads(
        "threads"_L1,
        //: Description for command line option --threads
        app.translate("main", "Use <n> threads (0=auto)."), "n"_L1);
    parser.addOption(optionThreads);
#ifndef LIBBOARDGAME_DISABLE_LOG
    QCommandLineOption optionVerbose(
        "verbose"_L1,
        //: Description for command line option --verbose
        app.translate("main", "Print logging information to standard error."));
    parser.addOption(optionVerbose);
#endif
    parser.addPositionalArgument(
        //: Name of command line argument.
        app.translate("main", "file.blksgf"),
        //: Description of command line argument.
        app.translate("main", "Blokus SGF file to open (optional)."));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(*app.instance());
    try
    {
#ifndef LIBBOARDGAME_DISABLE_LOG
        if (! parser.isSet(optionVerbose))
            libboardgame_base::disable_logging();
#endif
        if (parser.isSet(optionNoBook))
            PlayerModel::noBook = true;
        if (parser.isSet(optionNoDelay))
            PlayerModel::noDelay = true;
        bool ok;
        if (parser.isSet(optionSeed))
        {
            auto seed = parser.value(optionSeed).toUInt(&ok);
            if (! ok)
                throw app.translate(
                    "main", "--seed must be a positive number");
            libboardgame_base::RandomGenerator::set_global_seed(seed);
        }
        if (parser.isSet(optionThreads))
        {
            auto nuThreads = parser.value(optionThreads).toUInt(&ok);
            if (! ok)
                throw app.translate(
                    "main", "--threads must be a positive number");
            PlayerModel::nuThreads = nuThreads;
        }
        bool isMobile;
        if (parser.isSet(optionMobile) && parser.isSet(optionDesktop))
            throw app.translate("main",
                                "--mobile and --desktop cannot be used both");
        else if (parser.isSet(optionMobile))
            isMobile = true;
        else if (parser.isSet(optionDesktop))
            isMobile = false;
        else if (qEnvironmentVariableIsSet("PENTOBI_MOBILE"))
            isMobile = (qEnvironmentVariable("PENTOBI_MOBILE") != "0");
        else
#ifdef Q_OS_ANDROID
            isMobile = true;
#else
            isMobile = isSmallScreen() && hasTouchInput();
#endif
#ifdef Q_OS_WINDOWS
        if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
            qputenv("QT_QUICK_CONTROLS_STYLE", "FluentWinUI3");
#elif defined(Q_OS_LINUX)
        if (isMobile)
            // Enforce Material since Fusion has small touch targets on mobile
            // and setting the minimum content width as in PentobiDialog
            // doesn't always work on org.kde.breeze. Also, phones usually have
            // brighter screens and the light mode of Fusion and org.kde.breeze
            // doesn't look good and org.kde.breeze and Fusion (Qt >6.12) would
            // show keyboard shortcuts in the menu.
            QQuickStyle::setStyle("Material");
#endif
        unsigned maxLevel = isMobile ? 7 : 9;
        if (parser.isSet(optionMaxLevel))
        {
            maxLevel = parser.value(optionMaxLevel).toUInt(&ok);
            if (! ok || maxLevel < 1 || maxLevel > Player::max_supported_level)
                throw app.translate(
                             "main", "--maxlevel must be between 1 and %1")
                    .arg(Player::max_supported_level);
        }
        PlayerModel::maxLevel = maxLevel;
        QString initialFile;
        auto args = parser.positionalArguments();
        if (args.size() > 1)
            throw app.translate("main", "Too many arguments");
        if (! args.empty())
            initialFile = args.at(0);
        QQmlApplicationEngine engine;
        engine.addImageProvider("pentobi"_L1, new ImageProvider);
        LIBBOARDGAME_LOG("Qt ", qVersion(), " ",
                         QQuickStyle::name().toLocal8Bit().constData(),
                         " style");
        auto ctx = engine.rootContext();
        ctx->setContextProperty("initialFile"_L1, initialFile);
        ctx->setContextProperty("isMobile"_L1, QVariant(isMobile));
#ifdef QT_DEBUG
        ctx->setContextProperty("isDebug"_L1, QVariant(true));
#else
        ctx->setContextProperty("isDebug"_L1, QVariant(false));
#endif
        QObject::connect(&engine,
                         &QQmlApplicationEngine::objectCreationFailed,
                         &app, []() { QCoreApplication::exit(1); },
                         Qt::QueuedConnection);
        engine.loadFromModule("PentobiGui"_L1, "Main"_L1);
        return app.exec();
    }
    catch (const QString& s)
    {
        cerr << s.toLocal8Bit().constData() << '\n';
        return 1;
    }
    catch (const exception& e)
    {
        cerr << e.what() << '\n';
        return 1;
    }
}

//-----------------------------------------------------------------------------
