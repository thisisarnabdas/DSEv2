#include "Money.h"
#include "CardValidator.h"
#include "Database.h"
#include "DseLiveFeed.h"
#include "MarketSimulator.h"
#include "PriceChartWidget.h"
#include "PortfolioChartWidget.h"
#include "MarketBarChartWidget.h"
#include "Theme.h"
#include "MainWindow.h"
#include "AddFundsDialog.h"
#include "CompanyDialog.h"

#include <QAction>
#include <QApplication>
#include <QChart>
#include <QChartView>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPieSeries>
#include <QPieSlice>
#include <QPixmap>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <atomic>
#include <cmath>
#include <iostream>
#include <thread>
#include <vector>

namespace {

int g_failures = 0;

void check(bool cond, const char* expr, int line)
{
    if (!cond) {
        std::cerr << "FAIL line " << line << ": " << expr << '\n';
        ++g_failures;
    }
}

#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

void testResources()
{
    const char* paths[] = {
        ":/images/login.jpg",
        ":/images/logo.png",
        ":/images/loginImg.png",
        ":/images/signup.png",
        ":/images/dark.png",
        ":/images/light.png",
        ":/images/bagw.png",
        ":/images/bagb.png",
        ":/images/eye.png",
        ":/images/logout.png",
        ":/images/WALTON.png",
        ":/images/GP.png",
        ":/images/ACI.png",
        ":/images/DBBL.png",
        ":/images/LANKABANGLA.png",
    };
    for (const char* p : paths) {
        QPixmap pm(p);
        if (pm.isNull()) {
            std::cerr << "FAIL missing/invalid resource pixmap: " << p << '\n';
            ++g_failures;
        }
    }
}

void testMoney()
{
    CHECK(Money::parseTaka("1500") == 150000);
    CHECK(Money::parseTaka("1500.50") == 150050);
    CHECK(Money::parseTaka(" .5 ") == 50);
    CHECK(Money::parseTaka("-25.05") == -2505);
    CHECK(Money::parseTaka("12.349") == 1234);

    CHECK(!Money::parseTaka("").has_value());
    CHECK(!Money::parseTaka("-").has_value());
    CHECK(!Money::parseTaka(".").has_value());
    CHECK(!Money::parseTaka("-.").has_value());
    CHECK(!Money::parseTaka("12.34.5").has_value());
    CHECK(!Money::parseTaka("12.34abc").has_value());
    CHECK(!Money::parseTaka("abc").has_value());

    CHECK(Money::toTakaString(95000) == "950.00");
    CHECK(Money::toTakaString(-2505) == "-25.05");
    CHECK(Money::toCompact(95000) == "950.00");
    CHECK(Money::toCompact(955000) == "9.55 K");
    CHECK(Money::toCompact(150000000) == "1.50 M");
}

void testCardValidator()
{
    CHECK(CardValidator::isValidLuhn("4532015112830366"));
    CHECK(CardValidator::isValidLuhn("4532 0151 1283 0366"));
    CHECK(CardValidator::isValidLuhn("5500-0000-0000-0004"));
    CHECK(CardValidator::isValidLuhn("378282246310005"));

    CHECK(!CardValidator::isValidLuhn("4532015112830367"));
    CHECK(!CardValidator::isValidLuhn("0000000000000000"));
    CHECK(!CardValidator::isValidLuhn("411111111111")); // 12 digits
    CHECK(!CardValidator::isValidLuhn("453201511283036a"));
    CHECK(!CardValidator::isValidLuhn(""));

    CHECK(CardValidator::cardBrand("4532015112830366") == "Visa");
    CHECK(CardValidator::cardBrand("5500000000000004") == "Mastercard");
    CHECK(CardValidator::cardBrand("378282246310005") == "Amex");
    CHECK(CardValidator::maskCard("4532 0151 1283 0366") == "Visa **** 0366");
}

void testFreshDatabaseAndAdminFlow()
{
    CHECK(Database::isAdminCredentials("admin", "admin123"));
    CHECK(!Database::isAdminCredentials("admin", "wrong"));
    CHECK(!Database::isAdminCredentials("user", "admin123"));

    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QString dbPath = tmp.filePath("fresh.db");

    Database db;
    QString err;
    CHECK(db.open(dbPath, &err));

    const auto comps = db.companies();
    CHECK(comps.size() == 12);
    CHECK(comps[0].ticker == "WALTON");
    CHECK(comps[5].ticker == "SQURPHARMA");
    CHECK(comps[11].ticker == "MARICO");
    for (const Company& c : comps) {
        CHECK(!c.sector.isEmpty());
        CHECK(!c.marketCap.isEmpty());
        CHECK(c.peRatio > 0.0);
        CHECK(!c.description.isEmpty());
    }

    CHECK(db.registerUser("Test User", "123456789012", "01711111111", "secret", 500000,
                          &err, "Visa **** 0366"));
    CHECK(!db.registerUser("Dup User", "999999999999", "01711111111", "secret", 100, &err));

    const auto uid = db.login("01711111111", "secret");
    CHECK(uid.has_value());
    CHECK(!db.login("01711111111", "wrong").has_value());

    // Pending by default -> transactions blocked until admin approves
    CHECK(db.userStatus(*uid) == "pending");
    CHECK(!db.isUserApproved(*uid));
    CHECK(!db.addFunds(*uid, 100000, &err));
    CHECK(db.buy(*uid, 1, 1, &err) == Database::TradeResult::AccountNotApproved);
    CHECK(db.sell(*uid, 1, 1, &err) == Database::TradeResult::AccountNotApproved);

    const auto pendingList = db.users("pending");
    CHECK(pendingList.size() == 1);
    CHECK(pendingList[0].cardMasked == "Visa **** 0366");

    // Admin approves
    CHECK(db.setUserStatus(*uid, "approved", &err));
    CHECK(db.isUserApproved(*uid));

    CHECK(db.walletBalance(*uid) == 500000);
    CHECK(db.addFunds(*uid, 100000, &err));
    CHECK(db.walletBalance(*uid) == 600000);

    // Buy 2 WALTON @ 1050.00 = 2100.00 (210000 paisa)
    CHECK(db.buy(*uid, 1, 2, &err) == Database::TradeResult::Ok);
    CHECK(db.walletBalance(*uid) == 390000);
    CHECK(db.sharesOwned(*uid, 1) == 2);

    // Insufficient funds
    CHECK(db.buy(*uid, 1, 100, &err) == Database::TradeResult::InsufficientFunds);
    CHECK(db.sharesOwned(*uid, 1) == 2);

    // Sell 1 WALTON
    CHECK(db.sell(*uid, 1, 1, &err) == Database::TradeResult::Ok);
    CHECK(db.walletBalance(*uid) == 495000);
    CHECK(db.sharesOwned(*uid, 1) == 1);

    // Insufficient shares
    CHECK(db.sell(*uid, 1, 5, &err) == Database::TradeResult::InsufficientShares);

    const auto h = db.holdings(*uid);
    CHECK(h.size() == 1);
    CHECK(h[0].ticker == "WALTON");
    CHECK(h[0].shares == 1);

    // Admin rejects -> transactions blocked again
    CHECK(db.setUserStatus(*uid, "rejected", &err));
    CHECK(!db.isUserApproved(*uid));
    CHECK(db.buy(*uid, 1, 1, &err) == Database::TradeResult::AccountNotApproved);
    CHECK(!db.addFunds(*uid, 10000, &err));

    db.close();
}

void testLegacyDatabase()
{
    const QString legacySrc = QStringLiteral("C:/Users/DAS/Downloads/DSE-main/stock_market.db");
    if (!QFileInfo::exists(legacySrc)) {
        std::cout << "Skipping legacy DB test (source file not found).\n";
        return;
    }

    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QString copyPath = tmp.filePath("legacy_copy.db");
    CHECK(QFile::copy(legacySrc, copyPath));

    Database db;
    QString err;
    CHECK(db.open(copyPath, &err));
    if (!err.isEmpty()) {
        std::cerr << "Legacy DB open error: " << err.toStdString() << '\n';
    }

    const auto comps = db.companies();
    CHECK(comps.size() == 12);
    CHECK(comps[0].price == 10000); // Preserves legacy WALTON price 100.00
    CHECK(!comps[0].description.isEmpty());

    const auto uid = db.login("01516592382", "password1");
    CHECK(uid == 1);
    CHECK(db.isUserApproved(1)); // Legacy users migrate as approved
    const auto bal = db.walletBalance(1);
    CHECK(bal.has_value());
    CHECK(*bal == 955000); // 9550.00

    const qint64 beforeWalton = db.sharesOwned(1, 1);
    CHECK(beforeWalton == 35);
    CHECK(db.buy(1, 1, 5, &err) == Database::TradeResult::Ok);
    CHECK(db.sharesOwned(1, 1) == 40);
    CHECK(db.sell(1, 1, 5, &err) == Database::TradeResult::Ok);
    CHECK(db.sharesOwned(1, 1) == 35);
    CHECK(db.walletBalance(1) == 955000);

    // Verify large REAL balance (>= 1,000,000 Taka) does not fail due to scientific notation
    CHECK(db.addFunds(1, 150000000, &err)); // +1,500,000.00
    CHECK(db.walletBalance(1) == 150955000);

    db.close();
}

void testMarketAndGuiWalk()
{
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    Database db;
    QString err;
    CHECK(db.open(tmp.filePath("gui.db"), &err));
    CHECK(db.registerUser("GUI User", "123456789012", "01722222222", "pw", 250000,
                          &err, "Visa **** 0366"));
    const auto uid = db.login("01722222222", "pw");
    CHECK(uid.has_value());
    CHECK(db.setUserStatus(*uid, "approved", &err));

    Theme::instance().setMode(Theme::Mode::Dark);
    CHECK(qApp->styleSheet().isEmpty());

    MainWindow w(&db);
    w.show();
    QApplication::processEvents();

    auto* dataMenu    = w.findChild<QMenu*>("marketDataMenu");
    auto* liveAct     = w.findChild<QAction*>("marketLiveAction");
    auto* simAct      = w.findChild<QAction*>("marketSimAction");
    auto* refreshAct  = w.findChild<QAction*>("marketRefreshAction");
    CHECK(dataMenu != nullptr && liveAct != nullptr && simAct != nullptr && refreshAct != nullptr);

    auto* sim = w.findChild<MarketSimulator*>();
    CHECK(sim != nullptr);
    if (sim && simAct && liveAct) {
        CHECK(sim->dataSource() == MarketSimulator::DataSource::LiveDse);
        CHECK(liveAct->isChecked() && !simAct->isChecked());
        // Switch to deterministic Simulated mode for unit assertions
        simAct->trigger();
        QApplication::processEvents();
        CHECK(sim->dataSource() == MarketSimulator::DataSource::Simulated);
        CHECK(!liveAct->isChecked() && simAct->isChecked());

        const auto before = sim->series(1);
        CHECK(before.history.size() == 30);
        CHECK(before.candles.size() == 30);
        for (const Candle& cd : before.candles) {
            CHECK(cd.high >= std::max(cd.open, cd.close));
            CHECK(cd.low <= std::min(cd.open, cd.close));
        }
        CHECK(before.volatilityPct >= 0.0);
        CHECK(before.sma5 > 0.0);
        CHECK(before.maxDrawdownPct >= 0.0);

        sim->tick();
        const auto after = sim->series(1);
        CHECK(after.history.size() == 31);
        CHECK(after.candles.size() == 31);
        CHECK(after.volume > before.volume);
        const auto dbComp = db.company(1);
        CHECK(dbComp.has_value());
        CHECK(dbComp->price == after.currentPrice);
    }

    const auto windowButtons = w.findChildren<QPushButton*>();
    CHECK(windowButtons.size() >= 10);
    for (const QPushButton* btn : windowButtons) {
        CHECK(btn->styleSheet().isEmpty());
        CHECK(btn->text() != "Close App");
    }

    CHECK(w.findChild<QPushButton*>("themeToggleButton") == nullptr);
    auto* demoBtn = w.findChild<QPushButton*>("demoButton");
    CHECK(demoBtn != nullptr && demoBtn->styleSheet().isEmpty());

    auto* menuBar   = w.menuBar();
    auto* viewMenu  = w.findChild<QMenu*>("viewMenu");
    auto* themeMenu = w.findChild<QMenu*>("themeMenu");
    auto* helpMenu  = w.findChild<QMenu*>("helpMenu");
    auto* lightAct  = w.findChild<QAction*>("themeLightAction");
    auto* darkAct   = w.findChild<QAction*>("themeDarkAction");
    auto* autoAct   = w.findChild<QAction*>("themeAutoAction");
    auto* aboutAct  = w.findChild<QAction*>("aboutAction");
    auto* bugAct    = w.findChild<QAction*>("reportBugAction");
    auto* repoAct   = w.findChild<QAction*>("viewRepoAction");
    auto* licAct    = w.findChild<QAction*>("licenseAction");
    CHECK(menuBar != nullptr && menuBar->isVisible());
    CHECK(viewMenu != nullptr && themeMenu != nullptr && helpMenu != nullptr);
    CHECK(lightAct != nullptr && darkAct != nullptr && autoAct != nullptr);
    CHECK(aboutAct != nullptr && bugAct != nullptr && repoAct != nullptr && licAct != nullptr);

    auto* mainStack = w.findChild<QStackedWidget*>("mainStack");
    auto* authStack = w.findChild<QStackedWidget*>("authStack");
    auto* hero      = w.findChild<QLabel*>("splashHero");
    CHECK(mainStack != nullptr);
    CHECK(authStack != nullptr);
    CHECK(hero != nullptr);
    if (mainStack && authStack && hero && menuBar) {
        CHECK(mainStack->count() == 3);
        CHECK(authStack->count() == 3);
        // Verify splash hero and menu bar stay visible across Landing, Login, and Sign-Up
        for (int i = 0; i < authStack->count(); ++i) {
            authStack->setCurrentIndex(i);
            QApplication::processEvents();
            CHECK(hero->isVisible());
            CHECK(!hero->pixmap().isNull());
            CHECK(menuBar->isVisible());
        }
        // Verify menu bar stays visible on Dashboard and Admin
        for (int i = 1; i < mainStack->count(); ++i) {
            mainStack->setCurrentIndex(i);
            QApplication::processEvents();
            CHECK(menuBar->isVisible());
        }
        mainStack->setCurrentIndex(0);
        authStack->setCurrentIndex(0);
        QApplication::processEvents();
    }

    w.resize(1200, 800);
    QApplication::processEvents();
    w.resize(500, 400);
    QApplication::processEvents();
    CHECK(w.width() >= 500 && w.height() >= 400);

    // Verify all three QtCharts widgets render cleanly across Light, Dark, and Automatic modes
    PriceChartWidget chart;
    chart.resize(400, 200);
    if (sim) {
        chart.setSeries("WALTON", sim->series(1));
    }
    PortfolioChartWidget portChart;
    portChart.resize(235, 255);
    portChart.setHoldings({});
    QApplication::processEvents();
    auto* emptyLbl = portChart.findChild<QLabel*>("allocationLegendEmpty");
    CHECK(emptyLbl != nullptr && emptyLbl->text() == "No holdings yet");

    portChart.setHoldings({
        {"WALTON", 7997.50},
        {"GP", 9284.00},
        {"SQURPHARMA", 6399.00},
        {"BRACBANK", 3370.00}
    });
    QApplication::processEvents();
    CHECK(portChart.styleSheet().isEmpty());
    for (const QWidget* child : portChart.findChildren<QWidget*>()) {
        CHECK(child->styleSheet().isEmpty());
    }

    auto* pieView = portChart.findChild<QChartView*>();
    CHECK(pieView != nullptr && pieView->chart() != nullptr);
    QPieSeries* pieSeries = nullptr;
    if (pieView && pieView->chart() && !pieView->chart()->series().isEmpty()) {
        pieSeries = qobject_cast<QPieSeries*>(pieView->chart()->series().first());
    }
    CHECK(pieSeries != nullptr);
    if (pieSeries) {
        const auto slices = pieSeries->slices();
        CHECK(slices.size() == 4);
        for (const QPieSlice* sl : slices) {
            CHECK(!sl->isLabelVisible());
        }
    }

    const auto nameLabels = portChart.findChildren<QLabel*>("allocationLegendName");
    const auto pctLabels  = portChart.findChildren<QLabel*>("allocationLegendPct");
    CHECK(nameLabels.size() == 4);
    CHECK(pctLabels.size() == 4);
    if (nameLabels.size() == 4) {
        CHECK(nameLabels[0]->text() == "GP");
        CHECK(nameLabels[1]->text() == "WALTON");
        CHECK(nameLabels[2]->text() == "SQURPHARMA");
        CHECK(nameLabels[3]->text() == "BRACBANK");
    }
    if (pctLabels.size() == 4) {
        double pctSum = 0.0;
        for (const QLabel* pl : pctLabels) {
            CHECK(pl->text().endsWith('%'));
            bool ok = false;
            const double val = pl->text().left(pl->text().size() - 1).toDouble(&ok);
            CHECK(ok && val > 0.0);
            pctSum += val;
        }
        CHECK(std::abs(pctSum - 100.0) <= 0.5);
    }

    MarketBarChartWidget barChart;
    barChart.resize(480, 200);
    barChart.setVolumes({"WALTON", "GP"}, {45.2, 31.8});

    CHECK(!chart.grab().isNull());
    CHECK(!portChart.grab().isNull());
    CHECK(!barChart.grab().isNull());

    auto captureSliceColors = [&]() {
        QList<QColor> colors;
        if (pieSeries) {
            for (QPieSlice* sl : pieSeries->slices()) {
                colors.push_back(sl->color());
            }
        }
        return colors;
    };
    const QList<QColor> initialSliceColors = captureSliceColors();
    CHECK(initialSliceColors.size() == 4);

    if (lightAct && darkAct && autoAct) {
        lightAct->trigger();
        QApplication::processEvents();
        CHECK(Theme::instance().preference() == Theme::Preference::Light);
        CHECK(Theme::instance().mode() == Theme::Mode::Light);
        CHECK(qApp->styleSheet().isEmpty());
        CHECK(lightAct->isChecked() && !darkAct->isChecked() && !autoAct->isChecked());
        CHECK(captureSliceColors() == initialSliceColors);

        CHECK(!chart.grab().isNull());
        CHECK(!portChart.grab().isNull());
        CHECK(!barChart.grab().isNull());

        darkAct->trigger();
        QApplication::processEvents();
        CHECK(Theme::instance().preference() == Theme::Preference::Dark);
        CHECK(Theme::instance().mode() == Theme::Mode::Dark);
        CHECK(qApp->styleSheet().isEmpty());
        CHECK(!lightAct->isChecked() && darkAct->isChecked() && !autoAct->isChecked());
        CHECK(captureSliceColors() == initialSliceColors);

        autoAct->trigger();
        QApplication::processEvents();
        CHECK(Theme::instance().preference() == Theme::Preference::Automatic);
        CHECK(Theme::instance().mode() == Theme::systemMode());
        CHECK(qApp->styleSheet().isEmpty());
        CHECK(!lightAct->isChecked() && !darkAct->isChecked() && autoAct->isChecked());
        CHECK(captureSliceColors() == initialSliceColors);
    }

    AddFundsDialog afDlg(&w);
    const auto afButtons = afDlg.findChildren<QPushButton*>();
    CHECK(afButtons.size() >= 2);
    for (const QPushButton* btn : afButtons) {
        CHECK(btn->styleSheet().isEmpty());
    }

    CompanyDialog dlg(&db, sim, *uid, 6, &w); // SQURPHARMA (no PNG, tests native badge)
    dlg.show();
    QApplication::processEvents();
    const auto dialogButtons = dlg.findChildren<QPushButton*>();
    CHECK(dialogButtons.size() == 2);
    for (const QPushButton* btn : dialogButtons) {
        CHECK(btn->styleSheet().isEmpty());
    }
    dlg.close();
    QApplication::processEvents();

    w.close();
    QApplication::processEvents();
    db.close();
}

void testConcurrentStress()
{
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QString dbPath = tmp.filePath("stress.db");

    Database db;
    QString err;
    CHECK(db.open(dbPath, &err));

    constexpr int kInitialUsers = 200;
    std::vector<int> userIds;
    userIds.reserve(kInitialUsers);
    for (int i = 0; i < kInitialUsers; ++i) {
        const QString nid   = QString("12345678%1").arg(i, 4, 10, QChar('0'));
        const QString phone = QString("0170000%1").arg(i, 4, 10, QChar('0'));
        CHECK(db.registerUser("User " + QString::number(i), nid, phone, "pw", 10000000, &err, "Visa **** 0366"));
        const auto uid = db.login(phone, "pw");
        CHECK(uid.has_value());
        if (uid) {
            CHECK(db.setUserStatus(*uid, "approved", &err));
            userIds.push_back(*uid);
        }
    }
    CHECK(static_cast<int>(userIds.size()) == kInitialUsers);

    std::atomic<int> errors{0};
    constexpr int kThreads = 8;
    constexpr int kOpsPerThread = 250;

    std::vector<std::thread> workers;
    workers.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t) {
        workers.emplace_back([&, t] {
            for (int i = 0; i < kOpsPerThread; ++i) {
                const int idx = (t * kOpsPerThread + i) % kInitialUsers;
                const int uid = userIds[idx];
                const int cid = ((t + i) % 12) + 1;
                const QString phone = QString("0170000%1").arg(idx, 4, 10, QChar('0'));

                QString localErr;
                switch (i % 6) {
                case 0:
                    if (!db.addFunds(uid, 5000, &localErr)) ++errors;
                    break;
                case 1: {
                    const auto res = db.buy(uid, cid, 1, &localErr);
                    if (res != Database::TradeResult::Ok && res != Database::TradeResult::InsufficientFunds) ++errors;
                    break;
                }
                case 2: {
                    const auto res = db.sell(uid, cid, 1, &localErr);
                    if (res != Database::TradeResult::Ok && res != Database::TradeResult::InsufficientShares) ++errors;
                    break;
                }
                case 3:
                    if (!db.login(phone, "pw").has_value() || !db.walletBalance(uid).has_value()) ++errors;
                    break;
                case 4:
                    if (db.companies().size() != 12) ++errors;
                    (void)db.holdings(uid);
                    break;
                case 5:
                    if (i % 30 == 5) {
                        const int seq = t * kOpsPerThread + i;
                        const QString newNid   = QString("9999%1").arg(seq, 8, 10, QChar('0'));
                        const QString newPhone = QString("018%1").arg(seq, 8, 10, QChar('0'));
                        if (!db.registerUser("Dyn " + QString::number(seq), newNid, newPhone, "pw", 50000, &localErr)) {
                            ++errors;
                        } else if (const auto newUid = db.login(newPhone, "pw")) {
                            if (!db.setUserStatus(*newUid, "approved", &localErr)) ++errors;
                        } else {
                            ++errors;
                        }
                    } else if (!db.updateCompanyPrices({{cid, 10000 + (i % 50) * 100}})) {
                        ++errors;
                    }
                    break;
                }
            }
        });
    }
    for (auto& th : workers) th.join();

    CHECK(errors.load() == 0);

    const auto expectedUsers = db.users();
    const auto expectedComps = db.companies();
    QVector<Money::Paisa> expectedBalances;
    QVector<qint64> expectedWaltonShares;
    for (int uid : userIds) {
        expectedBalances.push_back(db.walletBalance(uid).value_or(-1));
        expectedWaltonShares.push_back(db.sharesOwned(uid, 1));
    }
    db.close();

    // Reopen in a fresh Database instance and verify exact persistence from SQLite on disk
    Database reloaded;
    CHECK(reloaded.open(dbPath, &err));
    CHECK(reloaded.users().size() == expectedUsers.size());
    CHECK(reloaded.companies().size() == expectedComps.size());
    for (int i = 0; i < expectedComps.size(); ++i) {
        CHECK(reloaded.companies()[i].price == expectedComps[i].price);
    }
    for (int i = 0; i < kInitialUsers; ++i) {
        CHECK(reloaded.walletBalance(userIds[i]).value_or(-1) == expectedBalances[i]);
        CHECK(reloaded.sharesOwned(userIds[i], 1) == expectedWaltonShares[i]);
    }
    reloaded.close();
}

void testDseLiveFeedParser()
{
    CHECK(DseLiveFeed::dseCodeForTicker("WALTON") == "WALTONHIL");
    CHECK(DseLiveFeed::dseCodeForTicker("DBBL") == "DUTCHBANGL");
    CHECK(DseLiveFeed::dseCodeForTicker("LANKABANGLA") == "LANKABAFIN");
    CHECK(DseLiveFeed::dseCodeForTicker("MARICO") == "MARICO");

    const QByteArray quotesPayload =
        R"([{\"code\":\"WALTONHIL\",\"price\":\"319.90\",\"change\":0.4711,\"delta\":1.5},)"
        R"({\"code\":\"MARICO\",\"price\":\"2,542.80\",\"change\":-0.12,\"delta\":-3.1}])";
    const auto quotes = DseLiveFeed::parseTickerQuotes(quotesPayload);
    CHECK(quotes.size() == 2);
    CHECK(quotes.value("WALTONHIL").price == 31990);
    CHECK(quotes.value("WALTONHIL").delta == 150);
    CHECK(quotes.value("MARICO").price == 254280);
    CHECK(quotes.value("MARICO").delta == -310);

    const QByteArray detailPayload =
        R"({\"high\":322.5,\"low\":318,\"volume\":36282,\"trades\":584,\"marketCap\":116707384809.6,)"
        R"(\"pe\":9.48,\"dividendYield\":4.49,\"marketLastUpdate\":\"2026-12-10 14:29:59\",)"
        R"(\"series\":[{\"t\":\"13 Nov\",\"date\":\"2025-11-13\",\"price\":363.7,\"open\":370.9,\"high\":372.9,\"low\":360.1,\"trades\":871,\"volume\":33011},)"
        R"({\"t\":\"16 Nov\",\"date\":\"2025-11-16\",\"price\":367.2,\"open\":373.4,\"high\":375.0,\"low\":366.0,\"trades\":725,\"volume\":25062}]})";
    const auto detail = DseLiveFeed::parseCompanyDetail("WALTONHIL", detailPayload);
    CHECK(detail.has_value());
    if (detail) {
        CHECK(detail->dayHigh == 32250);
        CHECK(detail->dayLow == 31800);
        CHECK(detail->volume == 36282);
        CHECK(detail->marketCap == "BDT 116.7B");
        CHECK(detail->peRatio > 9.4 && detail->peRatio < 9.6);
        CHECK(detail->dividendYield > 4.4 && detail->dividendYield < 4.6);
        CHECK(detail->lastUpdate == "2026-12-10 14:29:59");
        CHECK(detail->candles.size() == 2);
        CHECK(detail->candles[0].open == 37090);
        CHECK(detail->candles[0].close == 36370);
        CHECK(detail->candles[1].close == 36720);
    }
}

void testIsolatedDemoUser()
{
    CHECK(Database::isDemoCredentials("demo", "demo123"));
    CHECK(!Database::isDemoCredentials("demo", "wrong"));

    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QString dbPath = tmp.filePath("demo_iso.db");

    Database db;
    QString err;
    CHECK(db.open(dbPath, &err));

    // Create one real user so we can verify real data & SQLite rows stay untouched
    CHECK(db.registerUser("Real User", "123456789012", "01711111111", "pw", 500000, &err));
    const auto realUid = db.login("01711111111", "pw");
    CHECK(realUid.has_value());
    CHECK(db.setUserStatus(*realUid, "approved", &err));
    CHECK(db.buy(*realUid, 1, 1, &err) == Database::TradeResult::Ok); // 500000 - 105000 = 395000
    const Money::Paisa realBalBefore = db.walletBalance(*realUid).value_or(-1);
    const qint64 realSharesBefore    = db.sharesOwned(*realUid, 1);

    // Demo user is always approved, hidden from admin list, and starts with sandbox holdings
    CHECK(db.isUserApproved(Database::kDemoUserId));
    CHECK(db.userStatus(Database::kDemoUserId) == "approved");
    CHECK(!db.setUserStatus(Database::kDemoUserId, "rejected", &err));
    CHECK(db.users().size() == 1);
    CHECK(db.users()[0].id == *realUid);

    CHECK(db.walletBalance(Database::kDemoUserId) == 25000000);
    CHECK(db.holdings(Database::kDemoUserId).size() == 4);
    CHECK(db.sharesOwned(Database::kDemoUserId, 1) == 25);

    // Demo user can add funds, buy, and sell just like an approved customer
    CHECK(db.addFunds(Database::kDemoUserId, 100000, &err));
    CHECK(db.walletBalance(Database::kDemoUserId) == 25100000);
    CHECK(db.buy(Database::kDemoUserId, 1, 5, &err) == Database::TradeResult::Ok);
    CHECK(db.sharesOwned(Database::kDemoUserId, 1) == 30);
    CHECK(db.sell(Database::kDemoUserId, 1, 10, &err) == Database::TradeResult::Ok);
    CHECK(db.sharesOwned(Database::kDemoUserId, 1) == 20);
    CHECK(db.buy(Database::kDemoUserId, 1, 100000, &err) == Database::TradeResult::InsufficientFunds);
    CHECK(db.sell(Database::kDemoUserId, 1, 1000, &err) == Database::TradeResult::InsufficientShares);

    // Real user and admin table remain completely unaffected
    CHECK(db.walletBalance(*realUid) == realBalBefore);
    CHECK(db.sharesOwned(*realUid, 1) == realSharesBefore);
    CHECK(db.users().size() == 1);

    // Reopening from disk proves demo actions never persisted to SQLite
    db.close();
    Database reopened;
    CHECK(reopened.open(dbPath, &err));
    CHECK(reopened.users().size() == 1);
    CHECK(reopened.walletBalance(*realUid) == realBalBefore);
    CHECK(reopened.sharesOwned(*realUid, 1) == realSharesBefore);
    CHECK(reopened.walletBalance(Database::kDemoUserId) == 25000000);
    CHECK(reopened.sharesOwned(Database::kDemoUserId, 1) == 25);
    reopened.close();
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    testResources();
    testMoney();
    testCardValidator();
    testDseLiveFeedParser();
    testFreshDatabaseAndAdminFlow();
    testIsolatedDemoUser();
    testLegacyDatabase();
    testMarketAndGuiWalk();
    testConcurrentStress();

    if (g_failures > 0) {
        std::cerr << g_failures << " check(s) failed.\n";
        return 1;
    }
    std::cout << "All DSEv2 verification checks passed.\n";
    return 0;
}
