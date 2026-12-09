#pragma once
#include <QByteArray>
#include <QString>
#include <sqlite3.h>

// Minimal, beginner-friendly SQLite3 C++ wrapper with WAL concurrency and RAII statements.
class FastDb {
public:
    ~FastDb() { close(); }

    bool open(const QString& path, QString* err = nullptr)
    {
        close();
        const int rc = sqlite3_open_v2(
            path.toUtf8().constData(), &m_db,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
        if (rc != SQLITE_OK) {
            if (err) *err = lastError();
            close();
            return false;
        }
        return exec("PRAGMA foreign_keys = ON;"
                    "PRAGMA journal_mode = WAL;"
                    "PRAGMA synchronous = NORMAL;"
                    "PRAGMA temp_store = MEMORY;"
                    "PRAGMA busy_timeout = 5000;", err);
    }

    void close()
    {
        if (m_db) { sqlite3_close_v2(m_db); m_db = nullptr; }
    }

    bool exec(const char* sql, QString* err = nullptr)
    {
        char* msg = nullptr;
        const int rc = sqlite3_exec(m_db, sql, nullptr, nullptr, &msg);
        if (rc != SQLITE_OK) {
            if (err) *err = msg ? QString::fromUtf8(msg) : lastError();
            sqlite3_free(msg);
            return false;
        }
        return true;
    }

    template <typename... Args>
    bool run(const char* sql, QString* err, const Args&... args)
    {
        Stmt st(m_db, sql, err);
        if (!st.s) return false;
        if (!bindAll(st.s, 1, args...)) { if (err) *err = lastError(); return false; }
        const int rc = sqlite3_step(st.s);
        if (rc != SQLITE_DONE && rc != SQLITE_ROW) { if (err) *err = lastError(); return false; }
        return true;
    }

    template <typename Fn, typename... Args>
    bool query(const char* sql, Fn&& fn, const Args&... args) const
    {
        Stmt st(m_db, sql, nullptr);
        if (!st.s || !bindAll(st.s, 1, args...)) return false;
        int rc = SQLITE_OK;
        while ((rc = sqlite3_step(st.s)) == SQLITE_ROW) {
            if (!fn(st.s)) break;
        }
        return rc == SQLITE_DONE || rc == SQLITE_ROW;
    }

    template <typename Fn>
    bool tx(Fn&& fn, QString* err = nullptr)
    {
        if (!exec("BEGIN IMMEDIATE;", err)) return false;
        if (!fn()) { exec("ROLLBACK;"); return false; }
        return exec("COMMIT;", err);
    }

    qint64  lastInsertId() const { return m_db ? sqlite3_last_insert_rowid(m_db) : 0; }
    int     changes()      const { return m_db ? sqlite3_changes(m_db) : 0; }
    QString lastError()    const { return m_db ? QString::fromUtf8(sqlite3_errmsg(m_db)) : "DB closed"; }

    static QString colText(sqlite3_stmt* s, int c)
    {
        const auto* txt = reinterpret_cast<const char*>(sqlite3_column_text(s, c));
        return txt ? QString::fromUtf8(txt, sqlite3_column_bytes(s, c)) : QString();
    }
    static qint64 colInt64(sqlite3_stmt* s, int c)  { return sqlite3_column_int64(s, c); }
    static double colDouble(sqlite3_stmt* s, int c) { return sqlite3_column_double(s, c); }
    static int    colType(sqlite3_stmt* s, int c)   { return sqlite3_column_type(s, c); }

private:
    struct Stmt {
        sqlite3_stmt* s = nullptr;
        Stmt(sqlite3* db, const char* sql, QString* err)
        {
            if (!db || sqlite3_prepare_v2(db, sql, -1, &s, nullptr) != SQLITE_OK) {
                if (err) *err = db ? QString::fromUtf8(sqlite3_errmsg(db)) : "DB closed";
                s = nullptr;
            }
        }
        ~Stmt() { if (s) sqlite3_finalize(s); }
    };

    static bool bindOne(sqlite3_stmt* s, int i, int v)            { return sqlite3_bind_int(s, i, v) == SQLITE_OK; }
    static bool bindOne(sqlite3_stmt* s, int i, qint64 v)         { return sqlite3_bind_int64(s, i, v) == SQLITE_OK; }
    static bool bindOne(sqlite3_stmt* s, int i, double v)         { return sqlite3_bind_double(s, i, v) == SQLITE_OK; }
    static bool bindOne(sqlite3_stmt* s, int i, const char* v)    { return sqlite3_bind_text(s, i, v, -1, SQLITE_TRANSIENT) == SQLITE_OK; }
    static bool bindOne(sqlite3_stmt* s, int i, const QString& v) {
        const QByteArray u = v.toUtf8();
        return sqlite3_bind_text(s, i, u.constData(), u.size(), SQLITE_TRANSIENT) == SQLITE_OK;
    }

    static bool bindAll(sqlite3_stmt*, int) { return true; }
    template <typename T, typename... Rest>
    static bool bindAll(sqlite3_stmt* s, int idx, const T& first, const Rest&... rest)
    {
        return bindOne(s, idx, first) && bindAll(s, idx + 1, rest...);
    }

    sqlite3* m_db = nullptr;
};
