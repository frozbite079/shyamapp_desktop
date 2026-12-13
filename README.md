# Shyam Inventory – Desktop Admin Panel

A Qt 6 (Widgets, C++17) desktop admin panel for the Shyam Inventory system. It talks to the same
FastAPI server as the [mobile app](https://github.com/frozbite079/shyamapp).

## Features
- **Dashboard** – in stock / sold / damaged / packages / total, stock by category, recent sales.
- **Inventory** – searchable, sortable table with All / In stock / Sold / Damaged filters.
  Double-click (or right-click) an item to view details and its photo, mark it as sold,
  report damage, change its photo or delete it.
- **Add item** – including damaged flag + note and an optional photo.
- **Packages** – bulk batches and the units inside each.
- **Export CSV** of the currently filtered rows.
- Collapsible side menu (☰ button or Ctrl+B); folds automatically on narrow windows.
- Auto-refresh every 60 s; shows the last loaded data with a banner if the server is unreachable.

## Sign-in
The app asks for a login on start. Default: **admin / admin123**. Change it under
**Settings → Change password** (stored locally as a salted PBKDF2 hash). **Sign out** is at the
bottom of the side menu. This only protects the desktop app on this machine; it does not secure the
server API (see below). `--screenshot` skips the sign-in for automated checks.

## Build
Requires Qt 6.5+ (Widgets, Network), CMake 3.19+.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/macos
cmake --build build
```
Or open `CMakeLists.txt` in Qt Creator.

## Run
The server address defaults to the local backend `http://127.0.0.1:8000` in **Debug** builds (development) and to `http://44.220.142.216:8000` in **Release** builds. It can be changed in **Settings** (saved
between runs) or overridden with `--server http://host:8000`.

`--collapsed` starts with the side menu folded. `--page N` opens on a page (0 Dashboard, 1 Inventory, 2 Packages). `--screenshot file.png` saves a screenshot after the first load and exits (useful with
`QT_QPA_PLATFORM=offscreen`).

## Security note
The server API has **no authentication**: anyone who can reach its port can read and modify data.
Restrict access (security group / VPN) or add auth to the API before exposing it widely.
