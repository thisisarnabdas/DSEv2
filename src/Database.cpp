#include "Database.h"
#include <QHash>
#include <algorithm>
#include <limits>
#include <mutex>

namespace {

std::optional<Money::Paisa> colToPaisa(sqlite3_stmt* s, int col)
{
    const int t = FastDb::colType(s, col);
    if (t == SQLITE_NULL) return std::nullopt;
    if (t == SQLITE_FLOAT) {
        return Money::parseTaka(QString::number(FastDb::colDouble(s, col), 'f', 2));
    }
    return Money::parseTaka(FastDb::colText(s, col));
}

struct CompanySeed {
    int id;
    const char* name;
    const char* ticker;
    const char* sector;
    double price;
    const char* marketCap;
    double peRatio;
    double dividendYield;
    const char* description;
};

static const CompanySeed kCompanySeeds[] = {
    {1, "WALTON", "WALTON", "Engineering", 1050.0, "BDT 318.0B", 22.4, 3.2,
     "Walton Hi-Tech Industries PLC is Bangladesh's largest consumer electronics and home appliance manufacturer."},
    {2, "Grameenphone Ltd", "GP", "Telecom", 285.0, "BDT 384.8B", 11.8, 7.6,
     "Grameenphone Ltd is the leading telecommunications operator in Bangladesh providing mobile voice and data services."},
    {3, "ACI Limited", "ACI", "Pharmaceuticals & Chemicals", 260.0, "BDT 20.4B", 29.5, 2.4,
     "Advanced Chemical Industries (ACI) operates across pharmaceuticals, agribusiness, consumer brands, and retail."},
    {4, "DUTCHBANGLA Bank", "DBBL", "Banking", 68.0, "BDT 50.9B", 7.4, 4.1,
     "Dutch-Bangla Bank PLC is a prominent private commercial bank known for Rocket mobile financial services and ATM networks."},
    {5, "LankaBangla Finance", "LANKABANGLA", "Financial Institutions", 26.0, "BDT 14.0B", 14.2, 3.8,
     "LankaBangla Finance PLC provides corporate financing, retail credit, credit cards, and capital market services."},
    {6, "Square Pharmaceuticals PLC", "SQURPHARMA", "Pharmaceuticals & Chemicals", 218.5, "BDT 193.7B", 9.6, 5.0,
     "Square Pharmaceuticals PLC is Bangladesh's largest pharmaceutical manufacturer with expanding international exports."},
    {7, "BRAC Bank PLC", "BRACBANK", "Banking", 48.2, "BDT 85.3B", 8.9, 4.2,
     "BRAC Bank PLC focuses on SME banking, digital retail banking, and owns bKash, the country's largest MFS platform."},
    {8, "BEXIMCO Limited", "BEXIMCO", "Miscellaneous", 115.6, "BDT 103.5B", 18.7, 1.5,
     "Bangladesh Export Import Company Limited is a diversified industrial conglomerate spanning textiles, energy, and ceramics."},
    {9, "Robi Axiata PLC", "ROBI", "Telecom", 29.8, "BDT 156.1B", 31.2, 3.4,
     "Robi Axiata PLC is the second-largest mobile network operator in Bangladesh with nationwide 4.5G broadband coverage."},
    {10, "BAT Bangladesh", "BATBC", "Food & Allied", 395.0, "BDT 213.3B", 12.1, 4.8,
     "British American Tobacco Bangladesh Company Ltd is one of the highest market-cap consumer goods issuers on the DSE."},
    {11, "Renata PLC", "RENATA", "Pharmaceuticals & Chemicals", 742.0, "BDT 85.1B", 24.8, 1.8,
     "Renata PLC manufactures human pharmaceuticals and animal health products with strong specialty therapeutics leadership."},
    {12, "Marico Bangladesh Ltd", "MARICO", "Pharmaceuticals & Chemicals", 2410.0, "BDT 75.9B", 16.5, 6.2,
     "Marico Bangladesh Limited markets leading FMCG personal care and hair nourishment brands across Bangladesh."}
};

} // namespace

bool Database::isAdminCredentials(const QString& id, const QString& password)
{
    return id.trimmed().compare(QString::fromLatin1(kAdminUsername), Qt::CaseInsensitive) == 0
        && password == QString::fromLatin1(kAdminPassword);
}

bool Database::isDemoCredentials(const QString& id, const QString& password)
{
    return id.trimmed().compare(QString::fromLatin1(kDemoUsername), Qt::CaseInsensitive) == 0
        && password == QString::fromLatin1(kDemoPassword);
}

void Database::resetDemoSession()
{
    std::unique_lock lock(m_rw);
    m_demo.balance = 25000000; // ৳ 250,000.00 sandbox balance
    m_demo.shares = {
        {1, 25}, // WALTON
        {2, 40}, // GP
        {6, 30}, // SQURPHARMA
        {7, 50}  // BRACBANK
    };
}

Database::Database(QObject* parent) : QObject(parent) { resetDemoSession(); }
Database::~Database() { close(); }

bool Database::open(const QString& path, QString* error)
{
    {
        std::unique_lock lock(m_rw);
        m_users.clear();
        m_phoneIndex.clear();
        m_companies.clear();
        m_companyOrder.clear();
        m_shares.clear();

        if (!m_sql.open(path, error)) return false;
        if (!ensureSchema(error) || !loadCache()) {
            m_sql.close();
            return false;
        }
    }
    resetDemoSession();
    return true;
}

void Database::close()
{
    std::unique_lock lock(m_rw);
    m_sql.close();
    m_users.clear();
    m_phoneIndex.clear();
    m_companies.clear();
    m_companyOrder.clear();
    m_shares.clear();
}

bool Database::hasColumn(const char* table, const char* column) const
{
    bool found = false;
    const QString sql = QString("PRAGMA table_info(%1)").arg(table);
    m_sql.query(sql.toUtf8().constData(), [&](sqlite3_stmt* s) {
        if (FastDb::colText(s, 1).compare(QLatin1String(column), Qt::CaseInsensitive) == 0) {
            found = true;
            return false;
        }
        return true;
    });
    return found;
}

bool Database::ensureSchema(QString* error)
{
    const char* ddl =
        "CREATE TABLE IF NOT EXISTS users ("
        " user_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " full_name TEXT NOT NULL, nid_number TEXT NOT NULL,"
        " phone_number TEXT NOT NULL UNIQUE, password TEXT NOT NULL,"
        " card_number TEXT NOT NULL DEFAULT '', status TEXT NOT NULL DEFAULT 'pending');"
        "CREATE TABLE IF NOT EXISTS wallets ("
        " user_id INTEGER PRIMARY KEY REFERENCES users(user_id), balance TEXT NOT NULL);"
        "CREATE TABLE IF NOT EXISTS companies ("
        " company_id INTEGER PRIMARY KEY, company_name TEXT NOT NULL,"
        " ticker TEXT NOT NULL DEFAULT '', sector TEXT NOT NULL DEFAULT '',"
        " stock_price REAL NOT NULL, market_cap TEXT NOT NULL DEFAULT '',"
        " pe_ratio REAL NOT NULL DEFAULT 0.0, dividend_yield REAL NOT NULL DEFAULT 0.0,"
        " description TEXT NOT NULL DEFAULT '');"
        "CREATE TABLE IF NOT EXISTS shares ("
        " user_id INTEGER NOT NULL REFERENCES users(user_id),"
        " company_id INTEGER NOT NULL REFERENCES companies(company_id),"
        " shares_owned INTEGER NOT NULL, PRIMARY KEY(user_id, company_id));";
    if (!m_sql.exec(ddl, error)) return false;

    struct Mig { const char* table; const char* col; const char* sql; };
    const Mig migrations[] = {
        {"users",     "card_number",    "ALTER TABLE users ADD COLUMN card_number TEXT NOT NULL DEFAULT ''"},
        {"users",     "status",         "ALTER TABLE users ADD COLUMN status TEXT NOT NULL DEFAULT 'approved'"},
        {"companies", "ticker",         "ALTER TABLE companies ADD COLUMN ticker TEXT NOT NULL DEFAULT ''"},
        {"companies", "sector",         "ALTER TABLE companies ADD COLUMN sector TEXT NOT NULL DEFAULT ''"},
        {"companies", "market_cap",     "ALTER TABLE companies ADD COLUMN market_cap TEXT NOT NULL DEFAULT ''"},
        {"companies", "pe_ratio",       "ALTER TABLE companies ADD COLUMN pe_ratio REAL NOT NULL DEFAULT 0.0"},
        {"companies", "dividend_yield", "ALTER TABLE companies ADD COLUMN dividend_yield REAL NOT NULL DEFAULT 0.0"},
        {"companies", "description",    "ALTER TABLE companies ADD COLUMN description TEXT NOT NULL DEFAULT ''"}
    };
    for (const auto& m : migrations) {
        if (!hasColumn(m.table, m.col) && !m_sql.exec(m.sql, error)) return false;
    }

    return m_sql.tx([&] {
        for (const CompanySeed& s : kCompanySeeds) {
            if (!m_sql.run(
                    "INSERT OR IGNORE INTO companies "
                    "(company_id, company_name, ticker, sector, stock_price, market_cap, pe_ratio, dividend_yield, description) "
                    "VALUES (?,?,?,?,?,?,?,?,?)",
                    error, s.id, s.name, s.ticker, s.sector, s.price, s.marketCap, s.peRatio, s.dividendYield, s.description))
                return false;

            if (!m_sql.run(
                    "UPDATE companies SET "
                    "ticker = CASE WHEN ticker = '' THEN ? ELSE ticker END, "
                    "sector = CASE WHEN sector = '' THEN ? ELSE sector END, "
                    "market_cap = CASE WHEN market_cap = '' THEN ? ELSE market_cap END, "
                    "pe_ratio = CASE WHEN pe_ratio = 0.0 THEN ? ELSE pe_ratio END, "
                    "dividend_yield = CASE WHEN dividend_yield = 0.0 THEN ? ELSE dividend_yield END, "
                    "description = CASE WHEN description = '' THEN ? ELSE description END "
                    "WHERE company_id = ?",
                    error, s.ticker, s.sector, s.marketCap, s.peRatio, s.dividendYield, s.description, s.id))
                return false;
        }
        return true;
    }, error);
}

bool Database::loadCache()
{
    bool ok = m_sql.query(
        "SELECT u.user_id, u.full_name, u.nid_number, u.phone_number, u.password, "
        "COALESCE(w.balance, '0.00'), u.card_number, u.status "
        "FROM users u LEFT JOIN wallets w ON w.user_id = u.user_id",
        [&](sqlite3_stmt* s) {
            UserRow row;
            row.rec.id = static_cast<int>(FastDb::colInt64(s, 0));
            row.rec.fullName = FastDb::colText(s, 1);
            row.rec.nid = FastDb::colText(s, 2);
            row.rec.phone = FastDb::colText(s, 3);
            row.password = FastDb::colText(s, 4);
            row.rec.balance = colToPaisa(s, 5).value_or(0);
            row.rec.cardMasked = FastDb::colText(s, 6);
            row.rec.status = FastDb::colText(s, 7);
            if (row.rec.status.isEmpty()) row.rec.status = QStringLiteral("approved");
            m_phoneIndex[row.rec.phone.toStdString()] = row.rec.id;
            m_users.emplace(row.rec.id, std::move(row));
            return true;
        });
    if (!ok) return false;

    ok = m_sql.query(
        "SELECT company_id, company_name, ticker, sector, stock_price, "
        "market_cap, pe_ratio, dividend_yield, description "
        "FROM companies ORDER BY company_id",
        [&](sqlite3_stmt* s) {
            Company c;
            c.id = static_cast<int>(FastDb::colInt64(s, 0));
            c.name = FastDb::colText(s, 1);
            const QString t = FastDb::colText(s, 2).trimmed();
            c.ticker = t.isEmpty() ? tickerFor(c.name) : t;
            c.sector = FastDb::colText(s, 3);
            c.price = colToPaisa(s, 4).value_or(0);
            c.marketCap = FastDb::colText(s, 5);
            c.peRatio = FastDb::colDouble(s, 6);
            c.dividendYield = FastDb::colDouble(s, 7);
            c.description = FastDb::colText(s, 8);
            m_companyOrder.push_back(c.id);
            m_companies.emplace(c.id, std::move(c));
            return true;
        });
    if (!ok) return false;

    return m_sql.query(
        "SELECT user_id, company_id, SUM(shares_owned) FROM shares "
        "GROUP BY user_id, company_id HAVING SUM(shares_owned) > 0",
        [&](sqlite3_stmt* s) {
            const int uid = static_cast<int>(FastDb::colInt64(s, 0));
            const int cid = static_cast<int>(FastDb::colInt64(s, 1));
            m_shares[uid][cid] = FastDb::colInt64(s, 2);
            return true;
        });
}

QString Database::tickerFor(const QString& name)
{
    static const QHash<QString, QString> map = {
        {"WALTON", "WALTON"}, {"Grameenphone Ltd", "GP"}, {"ACI Limited", "ACI"},
        {"DUTCHBANGLA Bank", "DBBL"}, {"LankaBangla Finance", "LANKABANGLA"},
        {"Square Pharmaceuticals PLC", "SQURPHARMA"}, {"BRAC Bank PLC", "BRACBANK"},
        {"BEXIMCO Limited", "BEXIMCO"}, {"Robi Axiata PLC", "ROBI"},
        {"BAT Bangladesh", "BATBC"}, {"Renata PLC", "RENATA"},
        {"Marico Bangladesh Ltd", "MARICO"}
    };
    return map.value(name, name);
}

std::optional<int> Database::login(const QString& phone, const QString& password) const
{
    std::shared_lock lock(m_rw);
    const auto pIt = m_phoneIndex.find(phone.toStdString());
    if (pIt == m_phoneIndex.end()) return std::nullopt;
    const auto uIt = m_users.find(pIt->second);
    if (uIt != m_users.end() && uIt->second.password == password) return uIt->first;
    return std::nullopt;
}

bool Database::registerUser(const QString& fullName, const QString& nid, const QString& phone,
                            const QString& password, Money::Paisa initialBalance,
                            QString* error, const QString& cardMasked)
{
    std::unique_lock lock(m_rw);
    if (m_phoneIndex.count(phone.toStdString())) {
        if (error) *error = "Phone number already registered";
        return false;
    }

    int newId = 0;
    const bool committed = m_sql.tx([&] {
        if (!m_sql.run("INSERT INTO users (full_name, nid_number, phone_number, password, card_number, status) "
                       "VALUES (?,?,?,?,?,'pending')",
                       error, fullName, nid, phone, password, cardMasked)) {
            if (error && error->contains("UNIQUE")) {
                *error = error->contains("nid_number") ? "NID number already registered"
                                                       : "Phone number already registered";
            }
            return false;
        }
        newId = static_cast<int>(m_sql.lastInsertId());
        return m_sql.run("INSERT INTO wallets (user_id, balance) VALUES (?, ?)",
                         error, newId, Money::toTakaString(initialBalance));
    }, error);
    if (!committed) return false;

    UserRow row{{newId, fullName, nid, phone, initialBalance, cardMasked, QStringLiteral("pending")}, password};
    m_phoneIndex[phone.toStdString()] = newId;
    m_users.emplace(newId, std::move(row));
    return true;
}

QString Database::userStatus(int userId) const
{
    if (isDemoUser(userId)) return QStringLiteral("approved");
    std::shared_lock lock(m_rw);
    const auto it = m_users.find(userId);
    return it == m_users.end() ? QStringLiteral("unknown") : it->second.rec.status;
}

bool Database::isUserApproved(int userId) const
{
    return userStatus(userId).compare(QStringLiteral("approved"), Qt::CaseInsensitive) == 0;
}

bool Database::setUserStatus(int userId, const QString& status, QString* error)
{
    if (isDemoUser(userId)) {
        if (error) *error = "Demo user cannot be modified.";
        return false;
    }
    if (status != "pending" && status != "approved" && status != "rejected") {
        if (error) *error = "Invalid account status.";
        return false;
    }
    std::unique_lock lock(m_rw);
    auto it = m_users.find(userId);
    if (it == m_users.end()) {
        if (error) *error = "User not found.";
        return false;
    }
    if (!m_sql.run("UPDATE users SET status = ? WHERE user_id = ?", error, status, userId)) return false;
    it->second.rec.status = status;
    return true;
}

QVector<UserRecord> Database::users(const QString& statusFilter) const
{
    std::shared_lock lock(m_rw);
    QVector<UserRecord> out;
    out.reserve(static_cast<qsizetype>(m_users.size()));
    for (const auto& kv : m_users) {
        if (statusFilter.isEmpty() || kv.second.rec.status == statusFilter) {
            out.push_back(kv.second.rec);
        }
    }
    std::sort(out.begin(), out.end(), [](const UserRecord& a, const UserRecord& b) { return a.id > b.id; });
    return out;
}

std::optional<Money::Paisa> Database::walletBalance(int userId) const
{
    std::shared_lock lock(m_rw);
    if (isDemoUser(userId)) return m_demo.balance;
    const auto it = m_users.find(userId);
    if (it == m_users.end()) return std::nullopt;
    return it->second.rec.balance;
}

bool Database::addFunds(int userId, Money::Paisa amount, QString* error)
{
    if (amount <= 0) { if (error) *error = "Amount must be positive."; return false; }

    std::unique_lock lock(m_rw);
    if (isDemoUser(userId)) {
        if (m_demo.balance > std::numeric_limits<Money::Paisa>::max() - amount) {
            if (error) *error = "Wallet balance overflow.";
            return false;
        }
        m_demo.balance += amount;
        return true;
    }
    auto it = m_users.find(userId);
    if (it == m_users.end()) { if (error) *error = "User wallet not found."; return false; }
    if (it->second.rec.status.compare(QStringLiteral("approved"), Qt::CaseInsensitive) != 0) {
        if (error) *error = "Account is pending admin approval. Transactions are disabled until approved.";
        return false;
    }
    if (it->second.rec.balance > std::numeric_limits<Money::Paisa>::max() - amount) {
        if (error) *error = "Wallet balance overflow.";
        return false;
    }
    const Money::Paisa nextBal = it->second.rec.balance + amount;
    if (!m_sql.run("UPDATE wallets SET balance = ? WHERE user_id = ?",
                   error, Money::toTakaString(nextBal), userId)) {
        return false;
    }
    it->second.rec.balance = nextBal;
    return true;
}

QVector<Company> Database::companies() const
{
    std::shared_lock lock(m_rw);
    QVector<Company> out;
    out.reserve(m_companyOrder.size());
    for (int id : m_companyOrder) {
        const auto it = m_companies.find(id);
        if (it != m_companies.end()) out.push_back(it->second);
    }
    return out;
}

std::optional<Company> Database::company(int companyId) const
{
    std::shared_lock lock(m_rw);
    const auto it = m_companies.find(companyId);
    if (it == m_companies.end()) return std::nullopt;
    return it->second;
}

bool Database::updateCompanyPrices(const QVector<QPair<int, Money::Paisa>>& updates)
{
    if (updates.isEmpty()) return true;
    std::unique_lock lock(m_rw);
    const bool ok = m_sql.tx([&] {
        for (const auto& u : updates) {
            if (!m_sql.run("UPDATE companies SET stock_price = ? WHERE company_id = ?",
                           nullptr, static_cast<double>(u.second) / 100.0, u.first))
                return false;
        }
        return true;
    });
    if (!ok) return false;
    for (const auto& u : updates) {
        if (auto it = m_companies.find(u.first); it != m_companies.end()) it->second.price = u.second;
    }
    return true;
}

bool Database::updateCompanyFundamentals(int companyId, const QString& marketCap,
                                         double peRatio, double dividendYield)
{
    std::unique_lock lock(m_rw);
    auto it = m_companies.find(companyId);
    if (it == m_companies.end()) return false;

    const QString cap = marketCap.isEmpty() ? it->second.marketCap : marketCap;
    const double pe   = peRatio > 0.0 ? peRatio : it->second.peRatio;
    const double div  = dividendYield > 0.0 ? dividendYield : it->second.dividendYield;

    if (!m_sql.run("UPDATE companies SET market_cap = ?, pe_ratio = ?, dividend_yield = ? WHERE company_id = ?",
                   nullptr, cap, pe, div, companyId)) {
        return false;
    }
    it->second.marketCap = cap;
    it->second.peRatio = pe;
    it->second.dividendYield = div;
    return true;
}

QVector<Holding> Database::holdings(int userId) const
{
    std::shared_lock lock(m_rw);
    QVector<Holding> out;
    const auto* shareMap = &m_demo.shares;
    if (!isDemoUser(userId)) {
        const auto uIt = m_shares.find(userId);
        if (uIt == m_shares.end()) return out;
        shareMap = &uIt->second;
    }
    for (const auto& kv : *shareMap) {
        if (kv.second <= 0) continue;
        const auto cIt = m_companies.find(kv.first);
        if (cIt != m_companies.end()) {
            out.push_back({cIt->second.id, cIt->second.name, cIt->second.ticker, kv.second});
        }
    }
    std::sort(out.begin(), out.end(), [](const Holding& a, const Holding& b) { return a.companyId < b.companyId; });
    return out;
}

qint64 Database::sharesOwned(int userId, int companyId) const
{
    std::shared_lock lock(m_rw);
    const auto* shareMap = &m_demo.shares;
    if (!isDemoUser(userId)) {
        const auto uIt = m_shares.find(userId);
        if (uIt == m_shares.end()) return 0;
        shareMap = &uIt->second;
    }
    const auto cIt = shareMap->find(companyId);
    return cIt == shareMap->end() ? 0 : cIt->second;
}

bool Database::setSharesSql(int userId, int companyId, qint64 shares, QString* error)
{
    if (!m_sql.run("UPDATE shares SET shares_owned = ? WHERE user_id = ? AND company_id = ?",
                   error, shares, userId, companyId))
        return false;
    const int n = m_sql.changes();
    if (n == 1) return true;
    if (n > 1 && !m_sql.run("DELETE FROM shares WHERE user_id = ? AND company_id = ?", error, userId, companyId))
        return false;
    return m_sql.run("INSERT INTO shares (user_id, company_id, shares_owned) VALUES (?,?,?)",
                     error, userId, companyId, shares);
}

Database::TradeResult Database::buy(int userId, int companyId, qint64 qty, QString* error)
{
    if (qty <= 0) { if (error) *error = "Quantity must be positive."; return TradeResult::DbError; }

    std::unique_lock lock(m_rw);
    auto cIt = m_companies.find(companyId);
    if (cIt == m_companies.end()) {
        if (error) *error = "Company or wallet not found.";
        return TradeResult::DbError;
    }

    const Money::Paisa price = cIt->second.price;
    if (price > 0 && qty > std::numeric_limits<Money::Paisa>::max() / price) return TradeResult::InsufficientFunds;
    const Money::Paisa cost = price * qty;

    if (isDemoUser(userId)) {
        if (m_demo.balance < cost) return TradeResult::InsufficientFunds;
        const qint64 owned = m_demo.shares[companyId];
        if (owned > std::numeric_limits<qint64>::max() - qty) {
            if (error) *error = "Share count overflow.";
            return TradeResult::DbError;
        }
        m_demo.balance -= cost;
        m_demo.shares[companyId] = owned + qty;
        return TradeResult::Ok;
    }

    auto uIt = m_users.find(userId);
    if (uIt == m_users.end()) {
        if (error) *error = "Company or wallet not found.";
        return TradeResult::DbError;
    }
    if (uIt->second.rec.status.compare(QStringLiteral("approved"), Qt::CaseInsensitive) != 0) {
        if (error) *error = "Account is not approved for trading.";
        return TradeResult::AccountNotApproved;
    }
    if (uIt->second.rec.balance < cost) return TradeResult::InsufficientFunds;

    const qint64 owned = m_shares[userId][companyId];
    if (owned > std::numeric_limits<qint64>::max() - qty) {
        if (error) *error = "Share count overflow.";
        return TradeResult::DbError;
    }

    const Money::Paisa nextBal = uIt->second.rec.balance - cost;
    const qint64 nextShares = owned + qty;
    const bool ok = m_sql.tx([&] {
        return m_sql.run("UPDATE wallets SET balance = ? WHERE user_id = ?", error, Money::toTakaString(nextBal), userId)
            && setSharesSql(userId, companyId, nextShares, error);
    }, error);
    if (!ok) return TradeResult::DbError;

    uIt->second.rec.balance = nextBal;
    m_shares[userId][companyId] = nextShares;
    return TradeResult::Ok;
}

Database::TradeResult Database::sell(int userId, int companyId, qint64 qty, QString* error)
{
    if (qty <= 0) { if (error) *error = "Quantity must be positive."; return TradeResult::DbError; }

    std::unique_lock lock(m_rw);
    auto cIt = m_companies.find(companyId);
    if (cIt == m_companies.end()) {
        if (error) *error = "Company or wallet not found.";
        return TradeResult::DbError;
    }

    const Money::Paisa price = cIt->second.price;
    if (price > 0 && qty > std::numeric_limits<Money::Paisa>::max() / price) {
        if (error) *error = "Sale proceeds overflow.";
        return TradeResult::DbError;
    }
    const Money::Paisa proceeds = price * qty;

    if (isDemoUser(userId)) {
        const qint64 owned = m_demo.shares[companyId];
        if (owned < qty) return TradeResult::InsufficientShares;
        if (m_demo.balance > std::numeric_limits<Money::Paisa>::max() - proceeds) {
            if (error) *error = "Wallet balance overflow.";
            return TradeResult::DbError;
        }
        m_demo.balance += proceeds;
        m_demo.shares[companyId] = owned - qty;
        return TradeResult::Ok;
    }

    auto uIt = m_users.find(userId);
    if (uIt == m_users.end()) {
        if (error) *error = "Company or wallet not found.";
        return TradeResult::DbError;
    }
    if (uIt->second.rec.status.compare(QStringLiteral("approved"), Qt::CaseInsensitive) != 0) {
        if (error) *error = "Account is not approved for trading.";
        return TradeResult::AccountNotApproved;
    }

    const qint64 owned = m_shares[userId][companyId];
    if (owned < qty) return TradeResult::InsufficientShares;
    if (uIt->second.rec.balance > std::numeric_limits<Money::Paisa>::max() - proceeds) {
        if (error) *error = "Wallet balance overflow.";
        return TradeResult::DbError;
    }

    const Money::Paisa nextBal = uIt->second.rec.balance + proceeds;
    const qint64 nextShares = owned - qty;
    const bool ok = m_sql.tx([&] {
        return m_sql.run("UPDATE wallets SET balance = ? WHERE user_id = ?", error, Money::toTakaString(nextBal), userId)
            && setSharesSql(userId, companyId, nextShares, error);
    }, error);
    if (!ok) return TradeResult::DbError;

    uIt->second.rec.balance = nextBal;
    m_shares[userId][companyId] = nextShares;
    return TradeResult::Ok;
}
