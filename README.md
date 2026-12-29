<p align="center">
  <img src="assets/logo_rooster.png" alt="Club Sportif Logo" width="160" />
</p>

<h1 align="center">Club Sportif</h1>

<p align="center">
  Dark-mode gym & sports club management desktop app built with <b>Qt 6 (C++17)</b>, a <b>PHP 8 REST API</b>, and <b>MariaDB (XAMPP)</b>.
</p>

---

## Features & User Roles

The app enforces role-based access control on both the desktop UI and the REST API:

| Role | Capabilities |
| :--- | :--- |
| **Admin** | Executive dashboard & revenue KPIs, full employee CRUD + password reset, full member CRUD + history + password reset, membership plans & pricing CRUD, assign/renew/freeze/cancel memberships, class management & coach assignment, reservations & attendance tracking, payments overview, profile & password management |
| **Employee** | Operations dashboard (today's classes, expiring memberships), member CRUD + history + password reset, assign/renew/freeze/cancel memberships, read-only plans, class management & roster/attendance, reservations & payments, profile & password management |
| **Member** | Personal dashboard with active plan, start/end dates & days remaining bar, membership & payment history, browse upcoming classes with one-click sign-up/cancel (requires active membership), reservation history, profile & password management |

## Architecture

- **Desktop Client (Qt 6 / C++17)**: `LoginWindow`, role-aware sidebar `MainWindow`, centralized dark theme (`declarations/Theme.h`), OOP role hierarchy (`User` -> `Admin` / `Employee` / `Member`), and `ApiClient` using `QNetworkAccessManager` with Bearer token auth.
- **Backend API (PHP 8 / Apache)**: `backend/club_api/config.php` and `index.php` with PDO prepared statements, `bcrypt` password verification, 24h Bearer tokens, role guards, automatic membership expiration, and capacity/duplicate booking enforcement.
- **Database (MariaDB / MySQL)**: `database/schema.sql` (`club_sportif`) with 9 tables: `users`, `employees`, `members`, `membership_plans`, `memberships`, `sessions`, `reservations`, `payments`, and `auth_tokens`.

## Project Structure

```text
CMakeLists.txt
main.cpp
mainwindow.h
mainwindow.cpp
assets/logo_rooster.png
declarations/
  ApiClient.h
  LoginWindow.h
  Theme.h
  User.h
definitions/
  ApiClient.cpp
  LoginWindow.cpp
  User.cpp
backend/club_api/
  config.php
  index.php
database/
  schema.sql
```

## Setup & Run (XAMPP + Qt 6)

1. **Start XAMPP**: Launch Apache and MySQL from XAMPP Control Panel.
2. **Import the database**:
   - Open `http://localhost/phpmyadmin`, go to **Import**, and select `database/schema.sql`.
3. **Deploy the API**:
   - Copy `backend/club_api/` into your XAMPP `htdocs/` folder (`C:\xampp\htdocs\club_api\`).
4. **Build & Run the Qt App**:
   - Open `CMakeLists.txt` in Qt Creator with **Desktop Qt 6.x MinGW 64-bit** and click **Run** (`Ctrl+R`).
   - By default, the client connects to `http://localhost/club_api/index.php`. You can override it via the `CLUB_API_URL` environment variable.

## Seed Accounts

Default demo accounts created by `database/schema.sql` (change these passwords after setup):

- **Admin**: `admin` / `admin123`
- **Employee**: `employee` / `emp123` (also `coach_karim` / `emp123`)
- **Members**: `salma`, `marouan`, `youssef`, `sami`, `sara`, `haytham` / `member123`

> The original console C++ version of this project remains preserved in git history.
