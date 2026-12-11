<div align="center">

<img src="images/logo.png" width="88" height="88" alt="DSEv2 Logo" />

# DSEv2: Dhaka Stock Exchange Simulator

### *Explore real Dhaka Stock Exchange prices, practice buying and selling shares, and track your portfolio without spending real money.*

[![Latest Release](https://img.shields.io/badge/Download-Latest%20Release%20v2.0.0-10B981?style=for-the-badge)](https://github.com/thisisarnabdas/DSEv2/releases/latest)
[![Live DSE Prices](https://img.shields.io/badge/Live%20Prices-DSE%20Market%20Feed-059669?style=for-the-badge)](https://www.dsebd.org/)
[![Practice Trading](https://img.shields.io/badge/Practice%20Trading-100%25%20Risk%20Free-F97316?style=for-the-badge)](#-quick-start-try-it-out)
[![Light & Dark Mode](https://img.shields.io/badge/Themes-Light%20%E2%80%A2%20Dark%20%E2%80%A2%20Auto-8B5CF6?style=for-the-badge)](#-what-you-can-do)
[![Platforms](https://img.shields.io/badge/Desktop-Windows%20%E2%80%A2%20Linux%20%E2%80%A2%20macOS-0284C7?style=for-the-badge)](#-building-from-source)
[![License: GPLv3](https://img.shields.io/badge/License-GPLv3-3B82F6?style=for-the-badge)](LICENSE)

</div>

---

Welcome to **DSEv2**! Whether you want to follow how Bangladesh's stock market moves every day or practice buying and selling shares with zero financial risk, **DSEv2** brings real Dhaka Stock Exchange quotes, clear visual charts, a practice wallet, and an account review workflow into one clean desktop app.

> [!TIP]
> **Want to try it in two seconds?** Click **Try Demo Account** right on the welcome screen! You get an instant practice account loaded with play funds and starter shares, and nothing you do touches real accounts.

---

## <img src="docs/icons/features.svg" width="26" height="26" align="absmiddle" alt="" /> What You Can Do

| | Feature | What It Does for You |
|---|---|---|
| <img src="docs/icons/live-market.svg" width="28" height="28" alt="" /> | **Live DSE Market Prices** | Follow real stock prices and daily changes for **12 popular Bangladeshi companies** straight from `dsebd.org`, or switch to offline practice mode anytime from **View → Market Data**. |
| <img src="docs/icons/demo.svg" width="28" height="28" alt="" /> | **One-Click Demo Account** | Jump straight in with **Try Demo Account** (`demo` / `demo123`). Buy, sell, and top up play money freely without changing any real user data or showing up in the Admin Panel. |
| <img src="docs/icons/charts.svg" width="28" height="28" alt="" /> | **Interactive Price & Portfolio Charts** | Track a company's price movement (drag across the chart to zoom, double-click or right-click to reset) and see how your shares are divided across companies in a color-coded breakdown chart. |
| <img src="docs/icons/wallet.svg" width="28" height="28" alt="" /> | **Practice Wallet & Card Check** | Add play balance anytime with built-in card number checking that catches typos and recognizes **Visa**, **Mastercard**, **Amex**, and **Discover** test cards. |
| <img src="docs/icons/shield.svg" width="28" height="28" alt="" /> | **Admin Approval Flow** | New sign-ups wait for approval inside the **Admin Panel** before buying or selling unlocks, letting you experience both the investor side and the reviewer side. |
| <img src="docs/icons/theme.svg" width="28" height="28" alt="" /> | **Light, Dark & Auto Themes** | Choose **Light**, **Dark**, or **Automatic** (matches your computer's look) from the **View → Theme** menu at the top. |
| <img src="docs/icons/desktop.svg" width="28" height="28" alt="" /> | **Smooth Desktop App** | Runs cleanly on **Windows**, **Linux** (both Wayland and X11), and **macOS** without needing a browser or web server. |

---

## <img src="docs/icons/rocket.svg" width="26" height="26" align="absmiddle" alt="" /> Quick Start: Try It Out

Use these built-in test logins and sample details to explore everything right away:

| | Account / Flow | How to Use It | What Happens |
|---|---|---|---|
| <img src="docs/icons/demo.svg" width="26" height="26" alt="" /> | **Demo Investor** | Click **Try Demo Account** *(or sign in with `demo` / `demo123`)* | Opens a ready-to-trade showcase account with starter shares and play money. Everything resets cleanly and stays isolated. |
| <img src="docs/icons/shield.svg" width="26" height="26" alt="" /> | **Admin Reviewer** | Sign in with `admin` / `admin123` | Lets you inspect newly registered investor applications, approve or reject them, and monitor market volume. |
| <img src="docs/icons/user-card.svg" width="26" height="26" alt="" /> | **New Investor Sign-Up** | Fill out the **Sign-Up** form | Creates a pending investor application using the sample details below, then unlock trading by approving it in the Admin Panel. |

**Sample Sign-Up Details:**
- **NID Number:** Any 12 digits *(example: `123456789012`)*
- **Phone Number:** Any 11-digit Bangladeshi mobile number starting with `01` *(example: `01711111111`)*
- **Test Card Numbers:**
  - **Visa:** `4532 0151 1283 0366`
  - **Mastercard:** `5500 0000 0000 0004`
  - **Amex:** `3782 822463 10005`

> [!NOTE]
> Your saved accounts, wallet balances, and shares stay private on your own computer inside your user app data folder (or next to the program if a `stock_market.db` file already exists there).

---

## <img src="docs/icons/download.svg" width="26" height="26" align="absmiddle" alt="" /> Ready-to-Run Downloads

Prefer to install or launch the app without compiling anything? Automated installers and portable bundles are built on **GitHub Actions**:

| Platform | Package Type | How to Run It |
|---|---|---|
| <img src="docs/icons/windows.svg" width="26" height="26" alt="" /> | **Windows (64-bit) Setup & Portable Zip** | Download `DSEv2-*-windows-x86_64-setup.exe` for a classic Next/Install wizard, or grab the portable `.zip` and run `bin\DSEv2.exe`. |
| <img src="docs/icons/linux.svg" width="26" height="26" alt="" /> | **Linux AnyLinux AppImage (`x86_64` & `aarch64`)** | Download the `.AppImage`, make it executable (`chmod +x *.AppImage`), and launch it directly on practically any Linux distro with zero extra packages. |

Visit the [**Latest Release**](https://github.com/thisisarnabdas/DSEv2/releases/latest) page or [**Actions**](https://github.com/thisisarnabdas/DSEv2/actions) tab to download.

---

## <img src="docs/icons/folder.svg" width="26" height="26" align="absmiddle" alt="" /> Project Structure

```text
DSEv2/
├── .github/
│   └── workflows/
│       └── build-and-release.yml  # CI build for AnyLinux AppImage & Windows Setup
├── docs/
│   └── icons/                     # High-resolution vector SVG icons for documentation
├── packaging/
│   ├── linux/
│   │   └── build-appimage.sh      # AnyLinux-AppImages (quick-sharun) packager
│   └── windows/
│       ├── DSEv2.iss              # Inno Setup 6 Windows installer script
│       └── build-installer.ps1    # MSYS2 UCRT64 + Inno Setup packager
├── CMakeLists.txt                 # CMake build, install & CTest configuration
├── resources.qrc                  # Embedded image assets
├── bd.dsev2.app.desktop           # Linux/Wayland desktop entry
├── LICENSE                        # GNU General Public License v3.0
├── images/                        # App & company logos (embedded via qrc)
├── src/
│   ├── main.cpp                   # Entry point, DPI/Wayland setup, DB path discovery
│   ├── Money.h                    # Exact integer paisa currency arithmetic
│   ├── CardValidator.h            # Luhn (Mod-10) credit card validator & masker
│   ├── FastDb.h                   # Lightweight RAII C++17 SQLite3 wrapper
│   ├── Database.h/.cpp            # Thread-safe in-memory + SQLite3 CRUD & schema migration
│   ├── DseLiveFeed.h/.cpp         # Native Qt6::Network live dsebd.org quote & OHLC parser
│   ├── MarketSimulator.h/.cpp     # Live DSE / GNU GSL GBM price ticks & technical analytics
│   ├── PriceChartWidget.h/.cpp    # Qt6 Charts OHLC candlestick + SMA-5 widget
│   ├── PortfolioChartWidget.h/.cpp# Qt6 Charts portfolio allocation donut widget
│   ├── MarketBarChartWidget.h/.cpp# Qt6 Charts volume bar chart widget
│   ├── Theme.h/.cpp               # Light/Dark/Automatic QPalette manager (Fusion style)
│   ├── MainWindow.h/.cpp          # Native menu bar (View/Help) & persistent splash/page stack
│   ├── LandingPage.h/.cpp         # Hero image & entry navigation
│   ├── LoginPage.h/.cpp           # User & admin authentication
│   ├── SignupPage.h/.cpp          # User registration with NID/phone/card validation
│   ├── DashboardPage.h/.cpp       # Account status, wallet, portfolio & live watchlist
│   ├── AddFundsDialog.h/.cpp      # Wallet deposit dialog with Luhn card validation
│   ├── CompanyDialog.h/.cpp       # Detailed company fundamentals, live chart & buy/sell
│   └── AdminPage.h/.cpp           # Pending user review & live market overview
└── tests/
    └── verify.cpp                 # Automated unit, legacy DB, GUI & concurrency stress tests
```

---

## <img src="docs/icons/build.svg" width="26" height="26" align="absmiddle" alt="" /> Building from Source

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

## <img src="docs/icons/community.svg" width="26" height="26" align="absmiddle" alt="" /> Contributing

Have an idea, spotted a bug, or want to suggest a smoother workflow? Open an issue or send a Pull Request anytime.

---

## <img src="docs/icons/license.svg" width="26" height="26" align="absmiddle" alt="" /> License

**DSEv2** is free and open-source software licensed under the **GNU General Public License v3.0 (GPLv3)**. See the [LICENSE](LICENSE) file for the full terms.

---

## <img src="docs/icons/contact.svg" width="26" height="26" align="absmiddle" alt="" /> Contact & Links

<div align="center">

Created by **Arnab Das** (`arnab.das@g.bracu.ac.bd`)

[![GitHub Repo](https://img.shields.io/badge/GitHub-DSEv2-181717?style=for-the-badge&logo=github)](https://github.com/thisisarnabdas/DSEv2)
[![Releases](https://img.shields.io/badge/Downloads-Releases-10B981?style=for-the-badge&logo=github)](https://github.com/thisisarnabdas/DSEv2/releases)
[![Report a Bug](https://img.shields.io/badge/Issues-Report%20a%20Bug-E53935?style=for-the-badge&logo=github)](https://github.com/thisisarnabdas/DSEv2/issues)
[![Original v1](https://img.shields.io/badge/Original%20Python%20App-CSE370-3776AB?style=for-the-badge&logo=python&logoColor=white)](https://github.com/thisisarnabdas/CSE370)

</div>
