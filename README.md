<div align="center">

<img src="images/logo.png" width="88" height="88" alt="DSEv2 Logo" />

# DSEv2: Dhaka Stock Exchange Simulator

### *Watch real Dhaka Stock Exchange prices, practice buying and selling shares, and see your portfolio grow without risking a single taka.*

[![Latest Release](https://img.shields.io/badge/Download-Latest%20Release%20v2.0.0-10B981?style=for-the-badge)](https://github.com/thisisarnabdas/DSEv2/releases/latest)
[![Live DSE Prices](https://img.shields.io/badge/Live%20Prices-DSE%20Market%20Feed-059669?style=for-the-badge)](https://www.dsebd.org/)
[![Practice Trading](https://img.shields.io/badge/Practice%20Trading-100%25%20Risk%20Free-F97316?style=for-the-badge)](#-quick-start-try-it-out)
[![Light & Dark Mode](https://img.shields.io/badge/Themes-Light%20%E2%80%A2%20Dark%20%E2%80%A2%20Auto-8B5CF6?style=for-the-badge)](#-what-you-can-do)
[![Platforms](https://img.shields.io/badge/Desktop-Windows%20%E2%80%A2%20Linux%20%E2%80%A2%20macOS-0284C7?style=for-the-badge)](#-ready-to-run-downloads)
[![License: GPLv3](https://img.shields.io/badge/License-GPLv3-3B82F6?style=for-the-badge)](LICENSE)

</div>

---

Welcome to **DSEv2**! If you have ever wanted to see how Bangladesh's stock market moves day to day, or practice buying and selling shares without putting real money on the line, you are in the right place. **DSEv2** brings real Dhaka Stock Exchange share prices, clear charts, a practice wallet, and a simple account review flow together in one clean desktop app.

> [!TIP]
> **Just want to look around right away?** Click **Try Demo Account** on the welcome screen. You will step right into a ready-to-use practice account with play funds and starter shares, and nothing you do will affect any real accounts.

---

## <img src="docs/icons/features.svg" width="26" height="26" align="absmiddle" alt="" /> What You Can Do

| | Feature | How It Helps You |
|---|---|---|
| <img src="docs/icons/live-market.svg" width="28" height="28" alt="" /> | **Live Bangladeshi Share Prices** | Check real share prices and daily changes for **12 well-known Bangladeshi companies** whenever you are online, or switch to offline practice mode anytime from **View → Market Data**. |
| <img src="docs/icons/demo.svg" width="28" height="28" alt="" /> | **One-Click Demo Account** | Tap **Try Demo Account** (or log in with `demo` / `demo123`) to explore everything right away. You can top up play money, buy, and sell as much as you like without touching real accounts. |
| <img src="docs/icons/charts.svg" width="28" height="28" alt="" /> | **Easy-to-Read Charts** | Follow how each company's price rises and falls (drag across the chart to zoom in, double-click or right-click to reset) and see how your shares are split across companies on a colorful donut chart. |
| <img src="docs/icons/wallet.svg" width="28" height="28" alt="" /> | **Practice Wallet with Card Check** | Add play money to your wallet whenever you want. The built-in card check spots typing mistakes right away and recognizes **Visa**, **Mastercard**, **Amex**, and **Discover** test cards. |
| <img src="docs/icons/shield.svg" width="28" height="28" alt="" /> | **Realistic Account Approval** | When someone signs up for a new account, an admin checks and approves it in the **Admin Panel** before trading opens up, so you can try both sides of the experience. |
| <img src="docs/icons/theme.svg" width="28" height="28" alt="" /> | **Light, Dark & Auto Look** | Pick **Light**, **Dark**, or **Automatic** (follows your computer's own theme) anytime from the **View → Theme** menu at the top. |
| <img src="docs/icons/desktop.svg" width="28" height="28" alt="" /> | **Clean Desktop App** | Opens straight on **Windows**, **Linux**, and **macOS** just like any regular app, with no browser tabs or extra setup needed. |

---

## <img src="docs/icons/rocket.svg" width="26" height="26" align="absmiddle" alt="" /> Quick Start: Try It Out

Everything you need to explore **DSEv2** is ready right out of the box:

| | Who You Want to Try | How to Get In | What You Can Do |
|---|---|---|---|
| <img src="docs/icons/demo.svg" width="26" height="26" alt="" /> | **Demo Investor** | Click **Try Demo Account** *(or sign in with `demo` / `demo123`)* | Jump straight into a funded practice account with starter shares. Buy, sell, and test ideas freely while real accounts stay untouched. |
| <img src="docs/icons/shield.svg" width="26" height="26" alt="" /> | **Admin Reviewer** | Sign in with `admin` / `admin123` | Look over new sign-up requests, approve or decline investors, and check overall market activity. |
| <img src="docs/icons/user-card.svg" width="26" height="26" alt="" /> | **Brand-New Investor** | Fill out the **Sign-Up** page | Send in a new account request using the sample details below, then sign in as the admin to approve yourself and start trading. |

**Sample Details for Trying Sign-Up:**
- **NID Number:** Any 12 digits *(for example: `123456789012`)*
- **Phone Number:** Any 11-digit Bangladeshi mobile number starting with `01` *(for example: `01711111111`)*
- **Sample Test Cards:**
  - **Visa:** `4532 0151 1283 0366`
  - **Mastercard:** `5500 0000 0000 0004`
  - **Amex:** `3782 822463 10005`

> [!NOTE]
> Everything you save (your accounts, wallet balances, and shares) stays right on your own computer inside your user data folder, or in `stock_market.db` next to the app if you place one there.

---

## <img src="docs/icons/download.svg" width="26" height="26" align="absmiddle" alt="" /> Ready-to-Run Downloads

Do not feel like building from source? Grab a ready-made installer or portable bundle built automatically on **GitHub Actions**:

| Platform | What to Download | How to Open It |
|---|---|---|
| <img src="docs/icons/windows.svg" width="26" height="26" alt="" /> | **Windows (64-bit) Installer & Portable Zip** | Run `DSEv2-*-windows-x86_64-setup.exe` to install with a familiar wizard, or unzip the portable bundle and double-click `bin\DSEv2.exe`. |
| <img src="docs/icons/linux.svg" width="26" height="26" alt="" /> | **Linux AppImage (`x86_64` & `aarch64`)** | Download the single `.AppImage` file, allow it to run as a program (`chmod +x *.AppImage`), and open it on almost any Linux PC with nothing extra to install. |

Head over to the [**Latest Release**](https://github.com/thisisarnabdas/DSEv2/releases/latest) page or the [**Actions**](https://github.com/thisisarnabdas/DSEv2/actions) tab to download.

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

Have an idea, spotted a bug, or want to make the app easier to use? Open an issue or send in a pull request anytime, we would love to hear from you.

---

## <img src="docs/icons/license.svg" width="26" height="26" align="absmiddle" alt="" /> License

**DSEv2** is free to use, share, and modify under the **GNU General Public License v3.0 (GPLv3)**. You can read the full details in the [LICENSE](LICENSE) file.

---

## <img src="docs/icons/contact.svg" width="26" height="26" align="absmiddle" alt="" /> Contact & Links

<div align="center">

Made by **Arnab Das** (`arnab.das@g.bracu.ac.bd`)

[![GitHub Repo](https://img.shields.io/badge/GitHub-DSEv2-181717?style=for-the-badge&logo=github)](https://github.com/thisisarnabdas/DSEv2)
[![Releases](https://img.shields.io/badge/Downloads-Releases-10B981?style=for-the-badge&logo=github)](https://github.com/thisisarnabdas/DSEv2/releases)
[![Report a Bug](https://img.shields.io/badge/Issues-Report%20a%20Bug-E53935?style=for-the-badge&logo=github)](https://github.com/thisisarnabdas/DSEv2/issues)
[![Original v1](https://img.shields.io/badge/Original%20Python%20App-CSE370-3776AB?style=for-the-badge&logo=python&logoColor=white)](https://github.com/thisisarnabdas/CSE370)

</div>
