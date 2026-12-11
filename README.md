<div align="center">

# 📈 DSEv2 — Dhaka Stock Exchange Simulator

### *Explore real Dhaka Stock Exchange prices, practice buying & selling shares, and track your portfolio — risk-free.*

[![Live DSE Prices](https://img.shields.io/badge/Live%20Prices-DSE%20Market%20Feed-00C853?style=for-the-badge)](https://www.dsebd.org/)
[![Practice Trading](https://img.shields.io/badge/Practice%20Trading-100%25%20Risk%20Free-FF6D00?style=for-the-badge)](#-quick-start--try-it-out)
[![Light & Dark Mode](https://img.shields.io/badge/Themes-Light%20%E2%80%A2%20Dark%20%E2%80%A2%20Auto-8E24AA?style=for-the-badge)](#-what-you-can-do)
[![Platforms](https://img.shields.io/badge/Desktop-Windows%20%E2%80%A2%20Linux%20%E2%80%A2%20macOS-0288D1?style=for-the-badge)](#-building-from-source)
[![License: GPLv3](https://img.shields.io/badge/License-GPLv3-1E88E5?style=for-the-badge)](LICENSE)

</div>

---

Welcome to **DSEv2**! 🎉 Whether you are curious about how the Bangladeshi stock market moves or want a safe place to practice trading without spending real taka, **DSEv2** gives you a clean, fast desktop app with real Dhaka Stock Exchange quotes, interactive charts, a practice wallet, and a built-in admin review panel.

> [!TIP]
> **Want to explore in 2 seconds?** Click the **Try Demo Account** button right on the welcome screen! You'll get an instant practice account with play money and starter shares — and nothing you do touches real user data.

---

## 🌈 What You Can Do

| | Feature | What It Does for You |
|---|---|---|
| 📡 | **Live DSE Prices** | See real-time stock prices and daily changes for **12 popular Bangladeshi companies** straight from `dsebd.org`, or switch to **Offline Practice Mode** anytime from **View → Market Data**. |
| 🎮 | **One-Click Demo Sandbox** | Jump straight in with **Try Demo Account** (`demo` / `demo123`). Buy, sell, and add play funds freely without affecting any real accounts or the Admin Panel. |
| 📊 | **Interactive Price & Donut Charts** | Watch each company's price chart (drag to zoom, double-click or right-click to reset) and view your portfolio split across companies in a colorful allocation chart with hover details. |
| 💳 | **Practice Wallet & Card Check** | Add funds to your practice wallet anytime — built-in card number verification catches typos and recognizes **Visa**, **Mastercard**, **Amex**, and **Discover** test cards. |
| 🛡️ | **Admin Approval Workflow** | New sign-ups wait for approval in the **Admin Panel** before trading unlocks, so you can try both the investor experience and the admin review flow. |
| 🌗 | **Light, Dark & Auto Themes** | Pick **Light**, **Dark**, or **Automatic** (matches your computer's theme) right from the **View → Theme** menu at the top. |
| 💻 | **Runs Anywhere** | Smooth native desktop app built for **Windows**, **Linux**, and **macOS**. |

---

## 🚀 Quick Start — Try It Out!

Ready to take **DSEv2** for a spin? Use any of these built-in accounts and sample details:

| Role | How to Log In | What It's For |
|---|---|---|
| 🎮 **Demo Investor** | Click **Try Demo Account** *(or use `demo` / `demo123`)* | Instant pre-approved showcase account with starter shares & play balance. Completely isolated! |
| 🛡️ **Admin Panel** | Log in with `admin` / `admin123` | Review pending sign-ups, approve/reject new investors, and view overall market activity. |
| 📝 **New Sign-Up** | Fill out the **Sign-Up** page | Try registering a new investor account using the sample details below, then approve it from the Admin Panel! |

**Sample Sign-Up Details:**
- 🪪 **NID Number:** Any 12 digits *(example: `123456789012`)*
- 📱 **Phone Number:** Any 11-digit Bangladeshi number starting with `01` *(example: `01711111111`)*
- 💳 **Test Card Numbers:**
  - **Visa:** `4532 0151 1283 0366`
  - **Mastercard:** `5500 0000 0000 0004`
  - **Amex:** `3782 822463 10005`

> [!NOTE]
> Your saved accounts, wallets, and shares are stored automatically on your own computer (next to the app if a `stock_market.db` file already exists there, or in your system's user app data folder).

---

## 📥 Ready-to-Run Downloads

Want to skip compiling and jump straight in? Automated builds run on **GitHub Actions**:

- 🐧 **Linux (Any Distro, x86_64 & ARM64):** Portable **AnyLinux AppImage** — download, `chmod +x *.AppImage`, and double-click or run it directly (works on Wayland, X11, and even very old or musl distros with zero extra setup).
- 🪟 **Windows (64-bit):** **Windows Setup Installer (`*-setup.exe`)** and a **Portable Zip** bundle.

Check the [**Actions**](https://github.com/thisisarnabdas/DSEv2/actions) or [**Releases**](https://github.com/thisisarnabdas/DSEv2/releases) tab!

---

## 📁 Project Structure

```text
DSEv2/
├── .github/
│   └── workflows/
│       └── build-and-release.yml  # CI build for AnyLinux AppImage & Windows Setup
├── packaging/
│   ├── linux/
│   │   └── build-appimage.sh      # AnyLinux-AppImages (quick-sharun) packager
│   └── windows/
│       ├── DSEv2.iss              # Inno Setup 6 Windows installer script
│       └── build-installer.ps1    # MSYS2 UCRT64 + Inno Setup packager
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
sudo apt install -y build-essential cmake ninja-build qt6-base-dev qt6-charts-dev qt6-wayland libsqlite3-dev libgsl-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/DSEv2
```

### Linux (Arch Linux)

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-charts qt6-wayland sqlite gsl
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

## 🤝 Contributing

Ideas, bug reports, and pull requests are always welcome! Feel free to open an issue or send a PR if you'd like to make **DSEv2** even better.

---

## 📄 License

**DSEv2** is free and open-source software licensed under the **GNU General Public License v3.0 (GPLv3)** — see the [LICENSE](LICENSE) file for details.

---

## 💌 Contact & Links

<div align="center">

Created by **Arnab Das** — `arnab.das@g.bracu.ac.bd`

[![GitHub Repo](https://img.shields.io/badge/GitHub-DSEv2-181717?style=for-the-badge&logo=github)](https://github.com/thisisarnabdas/DSEv2)
[![Report a Bug](https://img.shields.io/badge/Issues-Report%20a%20Bug-E53935?style=for-the-badge&logo=github)](https://github.com/thisisarnabdas/DSEv2/issues)
[![Original v1](https://img.shields.io/badge/Original%20Python%20App-CSE370-3776AB?style=for-the-badge&logo=python&logoColor=white)](https://github.com/thisisarnabdas/CSE370)

</div>
