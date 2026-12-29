# ZNumLock Calculator `v1.2.0`

**Language / Язык:** **English** | [Русский](README.md)

> The app is available in **English and Russian** — on first launch it automatically matches your Windows UI language, and you can switch live anytime via **`[▼] → Language / Язык`** or in **Settings**.

**ZNumLock Calculator** is a modern portable Windows remake of the classic **NumLock Calculator 3.3**, built in **C++20 / Win32 API** with static linking (`/MT`). No installer, no admin rights, and no extra DLLs required — runs cleanly on Windows 7, 8, 10, and 11 (x64).

---

## Where to Download the `.exe`

This repository's file list contains **source code only**. The ready-to-run **`ZNumLockCalc.exe`** is inside the portable `.zip` archive on the **Releases** page (together with the formula libraries and skins):

- **Direct download:** [ZNumLock-Calculator-v1.2.0-Portable-x64.zip](https://github.com/zakiryanmusic74-art/ZNumLock-Calculator/releases/download/v1.2.0/ZNumLock-Calculator-v1.2.0-Portable-x64.zip)
- **Checksums:** `SHA256SUMS.txt` alongside the release archive
- **Latest release page:** [Releases → Latest (`v1.2.0`)](https://github.com/zakiryanmusic74-art/ZNumLock-Calculator/releases/latest)

**How to run:**
1. Download `ZNumLock-Calculator-v1.2.0-Portable-x64.zip`.
2. Extract the **entire archive** into any folder (keep `Functions/` and `Обложки/` next to `ZNumLockCalc.exe`).
3. Run **`ZNumLockCalc.exe`**.

---

## Features

### What's New in `v1.2.0`
- **New App Icon (3D Dark Engineering `2B`)** — crisp multi-size icon (`16–256 px`) with clean edges on both light and dark backgrounds.
- **Compact Mini Bar Mode** — single-line floating input bar (`[▼] → Compact Mini Bar` or global **`Ctrl + Alt + K`**) with live preview.
- **Pinned Favorite Formulas (`.udf`)** — 2-row quick-access bar along the bottom of the calculator (`★` button + up to **10** chips, or 6 in Simple view), `★` / `☆` toggle and `⭐ [Favorites]` filter in the library, plus **`[▼] → ⭐ Favorites (.udf)`**.
- **Date & Time Calculator** — date difference (days, weeks, Mon–Fri workdays), add/subtract days, and `HH:MM[:SS]` time arithmetic.
- **Bill Split & Tip Calculator** — tip %, people count, round-up step (1 / 10 / 50 / 100), copy summary, and send share to calculator.
- **Dark Mode Across All Dialogs & Title-Bar Toggle** — one-click theme button right next to **`M`** in the title bar (`Classic → Dark → Slate`); all dialogs follow dark themes via `DWM` + `UxTheme`.
- **Enhanced About Dialog** — new icon, version badge, **GitHub**, **Check updates**, and **Copy sys info** buttons.
- **CI/CD & Integrity:** GitHub Actions release workflow (`.github/workflows/release.yml`) for `v*` tags and **`SHA256SUMS.txt`**.

### Hotkeys, Languages & Windows Integration
- **Auto-update via GitHub Releases:** silent daily background check (toggleable in Settings) + manual check via **`[▼] → Check for Updates...`**. One-click update downloads the `.zip`, verifies `SHA-256`, preserves `ZNumLockCalc.ini`, `history.txt`, `currency_cache.ini`, and `Functions/Пользовательские.udf`, replaces app files, and restarts.
- **Bilingual UI (English / Russian):** switch live from **`[▼] → Language / Язык`** or in Settings (`[Options] Language=0|1` in `ZNumLockCalc.ini`). Translates menus, all 7 keypad views, tooltips, math errors, VAT tables, number-to-words (13 currencies), all 191 `.udf` formula descriptions, and the calculation notepad.
- **Instant global hotkey:** `Insert` (single / double tap), `NumLock` (single / double tap), or any custom shortcut (`Ctrl` / `Alt` / `Shift` / `Win` + key).
- **Async low-level hook + `RegisterHotKey`:** stays responsive even after closing the window repeatedly.
- **Start hidden in tray** (optional in Settings, off by default).
- **Launch at Windows startup** (via `HKCU\Run`, no admin rights required, GPO-safe error handling).
- **Window opacity** (`30%–100%`) with live preview slider in Settings and quick submenu.
- **Auto-insert** results into the active app, **auto-copy (`Clip`)**, **smart NumPad decimal dot**, **always on top**, **100%–200% scaling**, and multi-monitor position recovery.
- **Extra global shortcuts** (toggleable in Settings):
  - `Ctrl + Alt + V` — paste last answer (`ans`) without opening the window;
  - `Ctrl + Alt + E` — evaluate highlighted expression in any app;
  - `Ctrl + Alt + K` — toggle compact floating `Mini Bar`.

### 7 Interface Views
1. **Engineering with History** (classic layout).
2. **Engineering** (compact, no history pane).
3. **Simple** (minimal keypad).
4. **Programmer** — `A–F`, `AND`, `OR`, `XOR`, `NOT`, `shl`, `shr`, `mod`, `div`, `0x`, `0b` plus live `HEX | DEC | OCT | BIN` readout.
5. **Statistical** — `Sum`, `Avg`, `Min`, `Max`, `Count`, `SumSQ`, `Norm`, `Std`, `StdP`, `VarS`, `VarP`, `fact`, and Excel column analyzer.
6. **Financial** — `SLN`, `DDB`, `SYD`, `FVal`, `PVal`, `NPV`, `NPer`, `Paymt`, `IPaymt`, `PPaymt`, `IRR`, `IRate`, `+VAT`, `−VAT`, and live currency rates.
7. **Unit Converter** — quick length, mass, temperature, and power conversions plus direct access to the full `.udf` library.

### Themes & Original Skins
- **3 built-in themes:** Classic Windows (`Classic Authentic`), Dark Engineering, and Slate Blue.
- **18 original `.apr` + `.bmp` skins** (in `Обложки/`) with adaptive tiling/scaling and automatic contrast protection for buttons, title bar, and input/history fields.

### Math Core & `.udf` Formulas
- Continue typing right after `Enter` (no forced auto-select of the result) and calculate numbers with spaces (`1 000 000 + 500`, including non-breaking spaces pasted from Excel/Word).
- Percentages (`100 - 5% = 95`, `100 + 20% - 10% = 108`), implicit multiplication (`2pi`, `2(3+4)`), DMS angles & time (`45'30'00`), Roman numerals, and `DEC / HEX / BIN / OCT` input switching.
- Configurable evaluation order (default: **engineering precedence**, or left-to-right), decimal precision, and `.` / `,` separator.
- **Memory cell badge (`M`)** supporting 10 cells (`M0–M9`).
- **Live preview strip** below the input box and **function autocomplete** (`Ctrl + Space` or 2+ characters).
- **191 built-in `.udf` formulas** with English & Russian descriptions (business, loans, VAT, DIY/construction, unit conversions, engineering, constants).
- **Built-in custom formula editor** inside the Function Library (`+ New`, `Edit`, `Delete`, saved to `Functions/Пользовательские.udf`).

### Excel, Docs, History & Notepad
- **Excel / Docs / VAT menu:** `+VAT` / `−VAT` (configurable rate), TSV VAT table copy, Excel plain-number copy, formula copy `=(...)`, money format with `83` preset suffixes, **number-to-words** in English & Russian (`13` currencies: None, RUB, KZT, USD, EUR, CNY, BYN, UAH, UZS, KGS, GBP, AED, TRY), and **clipboard column statistics** (count, sum, avg, median, min, max).
- **Currency rates (online + cache):** built-in `WinHTTP` HTTPS fetch (`open.er-api.com`, 4s timeout) with local `currency_cache.ini` and offline fallback.
- **History manager:** `↑`/`↓` recall in input, live search, per-entry comments, and export to `.txt` and `.csv` (UTF-8 BOM for Excel).
- **Calculation Notepad:** multi-line scratchpad with variables (`price := 1 200`, `qty := 5`, `subtotal := price * qty`), instant live recalculation, `.txt` save/open, and built-in help.
- **Tooltips** across all controls in every window.

---

## Building from Source

Requires MSVC (Visual Studio 2022 / 2026 with C++ Desktop workload):

```cmd
build.bat
```

The standalone portable executable is built to `bin\ZNumLockCalc.exe`.

For the ready-to-use package (`ZNumLockCalc.exe` + `Functions/` + `Обложки/`) and `SHA256SUMS.txt`, download **[Releases (`v1.2.0`)](https://github.com/zakiryanmusic74-art/ZNumLock-Calculator/releases/latest)**.

---

## Authors

- **Development & Reverse Engineering:** Google Antigravity & **@zakiryan**
- Original concept: *NumLock Calculator 3.3*
