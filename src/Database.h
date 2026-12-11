#pragma once
#include "FastDb.h"
#include "Money.h"
#include <QObject>
#include <QPair>
#include <QString>
#include <QVector>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>

struct Holding {
    int     companyId;
    QString companyName;
    QString ticker;
    qint64  shares;
};

struct Company {
    int          id;
    QString      name;
    QString      ticker;
    QString      sector;
    Money::Paisa price;
    QString      marketCap;
    double       peRatio = 0.0;
    double       dividendYield = 0.0;
    QString      description;
};

struct UserRecord {
    int          id;
    QString      fullName;
    QString      nid;
    QString      phone;
    Money::Paisa balance;
    QString      cardMasked;
    QString      status;
};

class Database : public QObject {
    Q_OBJECT
public:
    static constexpr const char* kAdminUsername = "admin";
    static constexpr const char* kAdminPassword = "admin123";
    static constexpr int         kDemoUserId    = 0;
    static constexpr const char* kDemoUsername  = "demo";
    static constexpr const char* kDemoPassword  = "demo123";

    static bool isAdminCredentials(const QString& id, const QString& password);
    static bool isDemoCredentials(const QString& id, const QString& password);
    static bool isDemoUser(int userId) { return userId == kDemoUserId; }

    void resetDemoSession();

    explicit Database(QObject* parent = nullptr);
    ~Database() override;

    bool open(const QString& path, QString* error = nullptr);
    void close();

    // Users & Admin Review
    std::optional<int> login(const QString& phone, const QString& password) const;
    bool registerUser(const QString& fullName, const QString& nid, const QString& phone,
                      const QString& password, Money::Paisa initialBalance,
                      QString* error, const QString& cardMasked = QString());

    QString userStatus(int userId) const;
    bool isUserApproved(int userId) const;
    bool setUserStatus(int userId, const QString& status, QString* error = nullptr);
    QVector<UserRecord> users(const QString& statusFilter = QString()) const;

    // Wallet
    std::optional<Money::Paisa> walletBalance(int userId) const;
    bool addFunds(int userId, Money::Paisa amount, QString* error);

    // Companies & shares
    QVector<Company> companies() const;
    std::optional<Company> company(int companyId) const;
    bool updateCompanyPrices(const QVector<QPair<int, Money::Paisa>>& updates);
    bool updateCompanyFundamentals(int companyId, const QString& marketCap,
                                   double peRatio, double dividendYield);
    QVector<Holding> holdings(int userId) const;
    qint64 sharesOwned(int userId, int companyId) const;

    enum class TradeResult { Ok, InsufficientFunds, InsufficientShares, AccountNotApproved, DbError };
    TradeResult buy(int userId, int companyId, qint64 qty, QString* error);
    TradeResult sell(int userId, int companyId, qint64 qty, QString* error);

    static QString tickerFor(const QString& companyName);

private:
    struct UserRow {
        UserRecord rec;
        QString    password;
    };

    struct DemoSession {
        Money::Paisa                      balance = 25000000;
        std::unordered_map<int, qint64>   shares;
    };

    bool hasColumn(const char* table, const char* column) const;
    bool ensureSchema(QString* error);
    bool loadCache();
    bool setSharesSql(int userId, int companyId, qint64 shares, QString* error);

    mutable std::shared_mutex m_rw;
    FastDb m_sql;
    std::unordered_map<int, UserRow> m_users;
    std::unordered_map<std::string, int> m_phoneIndex;
    std::unordered_map<int, Company> m_companies;
    QVector<int> m_companyOrder;
    std::unordered_map<int, std::unordered_map<int, qint64>> m_shares;
    DemoSession m_demo;
};
