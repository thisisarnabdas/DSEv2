#include "MainWindow.h"
#include "Database.h"
#include "Theme.h"
#include <QApplication>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QTextStream>

static const char* kStartBanner = R"BANNER(
 $$$$$$\    $$\                          $$\     $$\                            $$$$$$\                      $$\ $$\                     $$\     $$\
$$  __$$\   $$ |                         $$ |    \__|                          $$  __$$\                     $$ |\__|                    $$ |    \__|
$$ /  \__|$$$$$$\    $$$$$$\   $$$$$$\ $$$$$$\   $$\ $$$$$$$\   $$$$$$\        $$ /  $$ | $$$$$$\   $$$$$$\  $$ |$$\  $$$$$$$\ $$$$$$\ $$$$$$\   $$\  $$$$$$\  $$$$$$$\
\$$$$$$\  \_$$  _|   \____$$\ $$  __$$\\_$$  _|  $$ |$$  __$$\ $$  __$$\       $$$$$$$$ |$$  __$$\ $$  __$$\ $$ |$$ |$$  _____|\____$$\\_$$  _|  $$ |$$  __$$\ $$  __$$\
 \____$$\   $$ |     $$$$$$$ |$$ |  \__| $$ |    $$ |$$ |  $$ |$$ /  $$ |      $$  __$$ |$$ /  $$ |$$ /  $$ |$$ |$$ |$$ /      $$$$$$$ | $$ |    $$ |$$ /  $$ |$$ |  $$ |
$$\   $$ |  $$ |$$\ $$  __$$ |$$ |       $$ |$$\ $$ |$$ |  $$ |$$ |  $$ |      $$ |  $$ |$$ |  $$ |$$ |  $$ |$$ |$$ |$$ |     $$  __$$ | $$ |$$\ $$ |$$ |  $$ |$$ |  $$ |
\$$$$$$  |  \$$$$  |\$$$$$$$ |$$ |       \$$$$  |$$ |$$ |  $$ |\$$$$$$$ |      $$ |  $$ |$$$$$$$  |$$$$$$$  |$$ |$$ |\$$$$$$$\\$$$$$$$ | \$$$$  |$$ |\$$$$$$  |$$ |  $$ |
 \______/    \____/  \_______|\__|        \____/ \__|\__|  \__| \____$$ |      \__|  \__|$$  ____/ $$  ____/ \__|\__| \_______|\_______|  \____/ \__| \______/ \__|  \__|
                                                               $$\   $$ |                $$ |      $$ |
                                                               \$$$$$$  |                $$ |      $$ |
                                                                \______/                 \__|      \__|
)BANNER";

static const char* kEndBanner = R"BANNER(
 $$$$$$\                      $$\ $$\                     $$\     $$\                            $$$$$$\  $$\                                     $$\
$$  __$$\                     $$ |\__|                    $$ |    \__|                          $$  __$$\ $$ |                                    $$ |
$$ /  $$ | $$$$$$\   $$$$$$\  $$ |$$\  $$$$$$$\ $$$$$$\ $$$$$$\   $$\  $$$$$$\  $$$$$$$\        $$ /  \__|$$ | $$$$$$\   $$$$$$$\  $$$$$$\   $$$$$$$ |
$$$$$$$$ |$$  __$$\ $$  __$$\ $$ |$$ |$$  _____|\____$$\\_$$  _|  $$ |$$  __$$\ $$  __$$\       $$ |      $$ |$$  __$$\ $$  _____|$$  __$$\ $$  __$$ |
$$  __$$ |$$ /  $$ |$$ /  $$ |$$ |$$ |$$ /      $$$$$$$ | $$ |    $$ |$$ /  $$ |$$ |  $$ |      $$ |      $$ |$$ /  $$ |\$$$$$$\  $$$$$$$$ |$$ /  $$ |
$$ |  $$ |$$ |  $$ |$$ |  $$ |$$ |$$ |$$ |     $$  __$$ | $$ |$$\ $$ |$$ |  $$ |$$ |  $$ |      $$ |  $$\ $$ |$$ |  $$ | \____$$\ $$   ____|$$ |  $$ |
$$ |  $$ |$$$$$$$  |$$$$$$$  |$$ |$$ |\$$$$$$$\\$$$$$$$ | \$$$$  |$$ |\$$$$$$  |$$ |  $$ |      \$$$$$$  |$$ |\$$$$$$  |$$$$$$$  |\$$$$$$$\ \$$$$$$$ |
\__|  \__|$$  ____/ $$  ____/ \__|\__| \_______|\_______|  \____/ \__| \______/ \__|  \__|       \______/ \__| \______/ \_______/  \_______| \_______|
          $$ |      $$ |
          $$ |      $$ |
          \__|      \__|
)BANNER";

int main(int argc, char* argv[])
{
    // Wayland: app_id must equal the .desktop file basename for icon/taskbar grouping.
    // Qt derives app_id from desktopFileName (Qt 6.5+), so set it before QApplication.
    QGuiApplication::setDesktopFileName("bd.dsev2.app");
    QCoreApplication::setOrganizationName("DSEv2");
    QCoreApplication::setApplicationName("DSEv2");
    QCoreApplication::setApplicationVersion("2.0");

    // Qt 6 is per-monitor DPI aware everywhere; keep fractional scaling crisp on
    // Wayland/Windows rather than rounding to integers.
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    QTextStream(stdout) << kStartBanner << Qt::endl;

    Theme::instance().setPreference(Theme::Preference::Automatic);

    // Put the DB next to the executable if one already exists there (legacy
    // behaviour); otherwise use the per-user writable location so the app also
    // works when installed read-only (/usr, Program Files, .app bundle).
    QString dbPath = QDir(QCoreApplication::applicationDirPath()).filePath("stock_market.db");
    if (!QFileInfo::exists(dbPath)) {
        const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dataDir);
        dbPath = QDir(dataDir).filePath("stock_market.db");
    }

    Database db;
    QString err;
    if (!db.open(dbPath, &err)) {
        QMessageBox::critical(nullptr, "Database", "Failed to open database:\n" + err);
        return 1;
    }

    MainWindow w(&db);
    w.show();
    const int rc = app.exec();

    db.close();
    QTextStream(stdout) << kEndBanner << Qt::endl;
    return rc;
}
