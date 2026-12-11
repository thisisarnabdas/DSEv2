# 📈 DSEv2 — Dhaka Stock Exchange (Qt 6 C++17 Desktop App)

[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus)](https://isocpp.org/)
[![Qt 6](https://img.shields.io/badge/Qt-6.5%2B%20Widgets%20%26%20Charts-41CD52?style=for-the-badge&logo=qt)](https://www.qt.io/)
[![GNU GSL](https://img.shields.io/badge/GNU%20GSL-2.x-blue?style=for-the-badge)](https://www.gnu.org/software/gsl/)
[![SQLite3](https://img.shields.io/badge/SQLite-3-003B57?style=for-the-badge&logo=sqlite)](https://www.sqlite.org/)
[![CMake](https://img.shields.io/badge/CMake-3.21%2B-064F8C?style=for-the-badge&logo=cmake)](https://cmake.org/)
[![License: GPLv3](https://img.shields.io/badge/License-GPLv3-blue.svg?style=for-the-badge)](LICENSE)

A native **C++17 / Qt 6 Widgets** desktop trading simulator (**DSEv2**) for the **Dhaka Stock Exchange (DSE)**, featuring live Geometric Brownian Motion OHLC candlestick charts, GNU Scientific Library (GSL) quantitative analytics, a concurrent SQLite3 storage engine, Luhn credit card verification, and an admin approval workflow.

---

## ✨ Features

- **100% Native Qt Widgets UI** — Pure `QWidget` / `Fusion` palette rendering (no QML, no HTML, no QSS stylesheets) with a native menu bar (**View → Theme: Light / Dark / Automatic** following the OS theme, and **Help → About / Report a Bug / View Repository / License**).
- **Live DSE Market Feed & Simulation (`Qt6::Network` + `Qt6::Charts` + `GNU GSL`)**:
  - **Live Dhaka Stock Exchange (`dsebd.org`) Feed** via native `Qt6::Network` (`QNetworkAccessManager`, zero API key): fetches real-time quotes (`LTP`, `% change`, `delta`) across all **12 listed DSE companies**, plus real daily OHLC candles, volume, market cap, P/E, and dividend yield per company — with automatic offline fallback and a **View → Market Data** toggle (`Live DSE` / `Simulated (GSL)` / `Refresh (F5)`).
  - Real-time **OHLC Candlestick Chart** (`QCandlestickSeries`) with a **5-period SMA** (`QLineSeries`) overlay and horizontal rubber-band zoom (double-click or right-click to reset).
  - **Portfolio Allocation Donut Chart** (`QPieSeries`) showing live holdings breakdown.
  - **Live Volume Bar Chart** (`QBarSeries`) across all **12 listed DSE companies** in the Admin Market tab.
  - **GSL Analytics**: Geometric Brownian Motion (`gsl_ran_gaussian` / `gsl_rng_mt19937`), volatility $\sigma$ (`gsl_stats_sd`), SMA-5 (`gsl_stats_mean`), linear trend slope (`gsl_fit_linear`), and max drawdown %.
- **One-Click Isolated Demo Sandbox (`Try Demo Account`)**:
  - Instant showcase login (`demo` / `demo123`) with a pre-funded approved account and starter portfolio — all deposits, buys, and sells stay isolated in memory without affecting real users, shares, or the Admin Panel.
- **Admin Review & Approval Workflow**:
  - New user registrations start in `pending` status with an *"Application successful and under review"* confirmation.
  - Wallet deposits and buy/sell trades are disabled at both the UI and database layers until an administrator manually inspects and approves the application.
- **Luhn Credit Card Verification**:
  - ISO/IEC 7812 Luhn (Mod-10) validation with brand detection (`Visa`, `Mastercard`, `Amex`, `Discover`) during sign-up and wallet top-ups.
- **Fast Concurrent SQLite3 Engine (`FastDb`)**:
  - Integer `qint64` paisa arithmetic (`1 Taka = 100 Paisa`) in `Money.h` to prevent floating-point drift.
  - O(1) in-memory cache guarded by `std::shared_mutex` backed by WAL-mode `SQLite3` (`BEGIN IMMEDIATE` transactions) — compatible with legacy `stock_market.db` files.
- **Cross-Platform & Wayland-Ready**:
  - Proper `desktopFileName` (`bd.dsev2.app`), `QStackedWidget` navigation, transient parent dialogs, and DPR-aware image scaling for Linux (Wayland/X11), Windows, and macOS.

---

## 🛠️ Tech Stack & Component Licenses

| Component | Purpose | License |
|---|---|---|
| **C++17 / STL** | Core application & concurrency (`std::shared_mutex`) | — |
| **Qt 6 Widgets / Core / Gui** | Native cross-platform UI | LGPLv3 |
| **Qt 6 Charts** | Candlestick, SMA, Donut & Bar charts | **GPLv3** |
| **GNU Scientific Library (GSL)** | GBM simulation & statistical analytics | **GPLv3+** |
| **SQLite3** | Embedded ACID relational storage | Public Domain |

---

## 📁 Project Structure

```text
DSEv2/
├── CMakeLists.txt           # CMake build, install & CTest configuration
├── resources.qrc            # Embedded image assets
├── bd.dsev2.app.desktop     # Linux/Wayland desktop entry
├── LICENSE                  # GNU General Public License v3.0
├── images/                  # App & company logos (embedded via qrc)
├── src/
│   ├── main.cpp             # Entry point, DPI/Wayland setup, DB path discovery
│   ├── Money.h              # Exact integer paisa currency arithmetic
│   ├── CardValidator.h      # Luhn (Mod-10) credit card validator & masker
│   ├── FastDb.h             # Lightweight RAII C++17 SQLite3 wrapper
│   ├── Database.h/.cpp      # Thread-safe in-memory + SQLite3 CRUD & schema migration
│   ├── DseLiveFeed.h/.cpp   # Native Qt6::Network live dsebd.org quote & OHLC parser
│   ├── MarketSimulator.h/.cpp # Live DSE / GNU GSL GBM price ticks & technical analytics
│   ├── PriceChartWidget.h/.cpp    # Qt6 Charts OHLC candlestick + SMA-5 widget
│   ├── PortfolioChartWidget.h/.cpp# Qt6 Charts portfolio allocation donut widget
│   ├── MarketBarChartWidget.h/.cpp# Qt6 Charts volume bar chart widget
│   ├── Theme.h/.cpp         # Light/Dark/Automatic QPalette manager (Fusion style)
│   ├── MainWindow.h/.cpp    # Native menu bar (View/Help) & persistent splash/page stack
│   ├── LandingPage.h/.cpp   # Hero image & entry navigation
│   ├── LoginPage.h/.cpp     # User & admin authentication
│   ├── SignupPage.h/.cpp    # User registration with NID/phone/card validation
│   ├── DashboardPage.h/.cpp # Account status, wallet, portfolio & live watchlist
│   ├── AddFundsDialog.h/.cpp# Wallet deposit dialog with Luhn card validation
│   ├── CompanyDialog.h/.cpp # Detailed company fundamentals, live chart & buy/sell
│   └── AdminPage.h/.cpp     # Pending user review & live market overview
└── tests/
    └── verify.cpp           # Automated unit, legacy DB, GUI & concurrency stress tests
```

---

## 📦 Building from Source

### Prerequisites
- CMake `3.21+` & Ninja (or Make)
- C++17 compiler (`GCC`, `Clang`, or `MSVC`)
- **Qt 6.5+** (`Widgets` and `Charts` modules)
- **SQLite3** development library
- **GNU GSL** (`gsl` and `gslcblas`)

### Clone
```bash
git clone https://github.com/thisisarnabdas/DSEv2.git
cd DSEv2
```

### Windows (MSYS2 UCRT64)

1. Install dependencies in MSYS2 UCRT64:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-charts mingw-w64-ucrt-x86_64-sqlite3 mingw-w64-ucrt-x86_64-gsl
   ```
2. Configure, build, and test (PowerShell):
   ```powershell
   $env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/msys64/ucrt64"
   cmake --build build --parallel
   ctest --test-dir build --output-on-failure
   ```
3. Run `./build/DSEv2.exe` (or deploy to `dist/` with `cmake --install build --prefix dist`).

### Linux (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build qt6-base-dev qt6-charts-dev libsqlite3-dev libgsl-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/DSEv2
```

### Linux (Arch Linux)

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-charts sqlite gsl
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/DSEv2
```

### macOS (Homebrew)

```bash
brew install cmake ninja qt@6 sqlite gsl
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
open build/DSEv2.app
```

---

## 🧪 Demo Testing Credentials

- **Isolated Demo Sandbox (One-Click or Login):**
  - Click **Try Demo Account** on the landing screen, or log in with **`demo`** / **`demo123`** *(approved in-memory sandbox; changes never affect real users, shares, or SQLite)*.
- **Admin Panel Login:**
  - **Admin ID:** `admin`
  - **Password:** `admin123`
- **Sample Sign-Up Inputs:**
  - **NID:** 12 digits (e.g. `123456789012`)
  - **Phone:** 11 digits starting with `01` (e.g. `01711111111`)
  - **Valid Luhn Test Cards:** `4532 0151 1283 0366` (Visa), `5500 0000 0000 0004` (Mastercard), `3782 822463 10005` (Amex)

**Database Location:** On startup, `DSEv2` uses `stock_market.db` next to the executable if present; otherwise it creates one in the per-user `AppDataLocation` (e.g. `%APPDATA%\DSEv2\DSEv2\` on Windows or `~/.local/share/DSEv2/DSEv2/` on Linux).

---

## 🤝 Contributing

Contributions, issues, and feature requests are welcome! Feel free to open a Pull Request.

---

## 📄 License

This project is licensed under the **GNU General Public License v3.0 (GPLv3)** — see the [LICENSE](LICENSE) file for the full license text.

---

## 📞 Contact

**Arnab Das** — `arnab.das@g.bracu.ac.bd`
Repository: https://github.com/thisisarnabdas/DSEv2
Original Python Project (v1): https://github.com/thisisarnabdas/CSE370
