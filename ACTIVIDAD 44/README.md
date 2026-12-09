# Sistema Escolar

Sistema Escolar is a small web application for school user management, built with a C++17 HTTP server, SQLite, and a vanilla HTML/CSS/JavaScript frontend. It provides authenticated access, role-based permissions, user administration, and file management without relying on a web framework.

This folder contains the final documented version of the project after Activity 44.

## Table of Contents

- [Description](#description)
- [Objective](#objective)
- [Features](#features)
- [Screenshots](#screenshots)
- [Technologies](#technologies)
- [Requirements](#requirements)
- [Installation](#installation)
- [Running the Server](#running-the-server)
- [Project Structure](#project-structure)
- [Usage](#usage)
- [API](#api)
- [Data Format](#data-format)
- [Error Responses](#error-responses)
- [Version Control](#version-control)
- [Architecture](#architecture)
- [Documentation](#documentation)
- [Author](#author)
- [License](#license)

## Description

The project exposes a simple HTTP API and serves a browser interface from the same C++ process. Users sign in with a username and password, receive an HttpOnly session cookie, and see the pages and actions allowed by their role.

There are three roles:

- `alumno`: can view the main page, profile data, menus, and available files.
- `maestro`: can do everything a student can do and upload files.
- `admin`: can manage users, change roles, and access the administration panel.

The server stores accounts in SQLite and uploaded files in `data/uploads/`. The frontend is plain HTML, CSS, and JavaScript; no Node.js build step is required.

## Objective

The project is an academic exercise in building a complete application without a framework. Its main learning goals are:

- Understanding HTTP request parsing and response construction with TCP sockets.
- Applying object-oriented design to users, sessions, persistence, and routing.
- Implementing cookie-based authentication and role-based authorization.
- Separating a server into maintainable layers and modules.
- Connecting a vanilla JavaScript frontend to a C++ API.
- Documenting the resulting system for future readers and maintainers.

## Features

- Login with a username and password.
- In-memory sessions with an HttpOnly `sessionId` cookie and one-hour expiration.
- Three roles with different permissions.
- Admin panel with user listing, search, creation, editing, deletion, and role changes.
- Self-protection rules that prevent an administrator from changing their own role.
- File upload for administrators and teachers.
- File listing for any authenticated user and public downloads by file ID.
- Upload size limit of 10 MB.
- Sanitized file names and path traversal protection.
- SQLite persistence for users.
- A flat, readable index for uploaded files.
- Responsive interface written with HTML, CSS, and vanilla JavaScript.
- Static file serving from `public/`.
- Protected `/admin.html` route with a server-side role check.

## Screenshots

### Login

![Login page](docs/screenshots/login.png)

### Administration panel

![Administration panel](docs/screenshots/panel-admin.png)

### File management

![File management page](docs/screenshots/archivos.png)

## Technologies

- **Language:** C++17.
- **Networking:** POSIX sockets, with Winsock type definitions available for Windows builds.
- **Database:** SQLite 3.
- **Frontend:** HTML5, CSS3, and JavaScript ES2020.
- **Build:** `make` and a C++ compiler.
- **Version control:** Git and GitHub.

## Requirements

- Linux or macOS. The included `Makefile` targets a POSIX environment; on Windows, WSL or MinGW is recommended, but it is not the primary tested setup.
- A C++17 compiler:
  - macOS: the Clang compiler from Xcode Command Line Tools.
  - Linux: `g++` 9 or newer, or `clang++` 10 or newer.
- `make`.
- SQLite 3 development headers and library.
- A modern web browser.

On Debian or Ubuntu, install the build dependencies with:

```bash
sudo apt update
sudo apt install build-essential libsqlite3-dev
```

On macOS, install the command line tools if they are not already present:

```bash
xcode-select --install
```

SQLite is included with macOS, so no additional package is normally required.

## Installation

1. Clone the repository:

   ```bash
   git clone https://github.com/alx01000101/SISTEMA-ESCOLAR-POO.git
   cd "SISTEMA-ESCOLAR-POO/ACTIVIDAD 44"
   ```

2. Compile the server:

   ```bash
   make
   ```

3. The `data/` and `data/uploads/` directories are already part of the project. The server creates `data/sistema.db` automatically on the first run and seeds the default administrator account.

The build creates the object files in `build/` and the executable `servidor` in the activity folder.

To remove the generated build files:

```bash
make clean
```

## Running the Server

Start the server from the activity folder:

```bash
./servidor
```

Open the application at:

```text
http://localhost:8080
```

The default administrator account is created automatically when the database is empty:

| Field | Value |
|-------|-------|
| Username | `admin` |
| Password | `admin123` |
| Role | `admin` |

Stop the server with `Ctrl+C`. The port is fixed at `8080`; if it is already in use, stop the process using it or change the port in `src/main.cpp` and rebuild.

To restore a clean database and file list, stop the server and remove the generated data:

```bash
rm -f data/sistema.db data/uploads/index.txt
find data/uploads -type f ! -name '.gitkeep' -delete
```

The server recreates the database and the default administrator on the next start.

## Project Structure

```text
ACTIVIDAD 44/
├── include/
│   ├── Aplicacion.h           API handlers and file downloads
│   ├── BaseDatosSQL.h         SQLite persistence
│   ├── HTTP.h                 Request helpers, MIME types, responses
│   ├── Multipart.h            multipart/form-data parsing
│   ├── Red.h                  Platform socket definitions
│   ├── RepositorioArchivos.h  File storage and upload index
│   ├── Router.h               Route permissions
│   ├── Servidor.h             TCP server and static files
│   ├── Sesiones.h             Session storage and expiration
│   ├── Usuario.h              User hierarchy and JSON serialization
│   └── Utilidades.h           JSON, time, and file helpers
├── src/
│   ├── main.cpp               Creates and starts the server
│   ├── Aplicacion.cpp
│   ├── BaseDatosSQL.cpp
│   ├── HTTP.cpp
│   ├── Multipart.cpp
│   ├── RepositorioArchivos.cpp
│   ├── Router.cpp
│   ├── Servidor.cpp
│   ├── Sesiones.cpp
│   ├── Usuario.cpp
│   └── Utilidades.cpp
├── public/
│   ├── admin.html
│   ├── archivos.html
│   ├── index.html
│   ├── login.html
│   ├── registro.html
│   ├── app.js
│   ├── styles.css
│   ├── css/
│   │   └── admin.css
│   ├── js/
│   │   ├── admin.js
│   │   └── archivos.js
│   └── img/
│       └── logo.png
├── data/
│   ├── .gitkeep
│   └── uploads/
│       └── .gitkeep
├── docs/
│   ├── arquitectura.md
│   └── screenshots/
│       ├── login.png
│       ├── panel-admin.png
│       └── archivos.png
├── CHANGELOG.md
├── Makefile
└── README.md
```

Generated files such as `build/`, `servidor`, `data/sistema.db`, and `data/uploads/index.txt` are not part of the source tree.

## Usage

1. Start the server and open `http://localhost:8080`.
2. Select **Iniciar sesión** and sign in with the administrator account.
3. As an administrator, use **Panel administrativo** to:
   - View the user table and summary counters.
   - Search or filter users.
   - Create a user with a name, username, password, and role.
   - Edit a user's name, username, or password.
   - Change another user's role.
   - Delete a user. Administrators cannot delete their own account.
4. Open **Archivos** to:
   - Upload a file as an administrator or teacher.
   - See the file name, size, date, and download action in the table.
   - Download a file through `/archivo/{id}`.
5. Sign in as a student to confirm that user management is unavailable and file uploads are hidden.
6. Use the logout button to end the session.

Role behavior at a glance:

| Area | Student | Teacher | Administrator |
|------|---------|---------|---------------|
| Main page and profile | Yes | Yes | Yes |
| View and download files | Yes | Yes | Yes |
| Upload files | No | Yes | Yes |
| View all menus | Yes | Yes | Yes |
| Manage users | No | No | Yes, except deleting themselves |
| Administration panel | No | No | Yes |
| Change roles | No | No | Yes, except their own |

## API

All API routes return JSON unless an error occurs before the API handler, or unless the route is a file download. Authentication uses the `sessionId` cookie created by `/api/login`.

### Authentication

Send the cookie returned by the login endpoint on subsequent requests. With `curl`, use a cookie jar:

```bash
curl -c cookies.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"admin","contrasena":"admin123"}'
```

Successful response:

```json
{
  "ok": true,
  "usuario": "admin",
  "nombre": "Administrador",
  "rol": "admin"
}
```

The response also sets:

```text
Set-Cookie: sessionId=...; Path=/; HttpOnly; SameSite=Lax; Max-Age=3600
```

Include the cookie in later requests:

```bash
curl -b cookies.txt http://localhost:8080/api/perfil
```

### Endpoints

"All authenticated roles" means a valid session for an `alumno`, `maestro`, or `admin` user.

| Method | Endpoint | Access | Description |
|--------|----------|--------|-------------|
| POST | `/api/login` | Public | Start a session with `usuario` and `contrasena`. |
| POST | `/api/logout` | All authenticated roles | End the current session and clear the cookie. |
| GET | `/api/perfil` | All authenticated roles | Return the current user's name, username, and role. |
| GET | `/api/usuarios` | Admin | List all users. |
| POST | `/api/usuarios` | Admin | Create a user from `nombre`, `usuario`, `contrasena`, and `rol`. |
| PUT | `/api/usuarios/{usuario}` | Admin | Update a user's name, username, password, or role. |
| DELETE | `/api/usuarios/{usuario}` | Admin | Delete a user. |
| PUT | `/api/usuarios/{usuario}/rol` | Admin | Change a user's role to `alumno`, `maestro`, or `admin`. |
| DELETE | `/api/eliminarUsuario` | Admin | Delete a user identified by `usuario` in the JSON body. |
| GET | `/api/menus` | All authenticated roles | Return the role menu of each registered user. |
| GET | `/api/calificaciones` | Admin, teacher | Placeholder for grade data. |
| POST | `/api/calificaciones` | Admin, teacher | Placeholder for grade updates. |
| GET | `/api/archivos` | All authenticated roles | List uploaded files. |
| POST | `/api/subir` | Admin, teacher | Upload a file as `multipart/form-data` with an `archivo` part. |
| GET | `/archivo/{id}` | Public | Download an uploaded file by its numeric ID. |
| GET | `/api/hola` | All authenticated roles | Small plain-text greeting endpoint. |
| GET | `/api/hora` | All authenticated roles | Return the current server time. |
| GET | `/api/version` | All authenticated roles | Return the application version. |
| GET | `/api/status` | All authenticated roles | Return a simple server status. |

Additional routing rules:

- `/admin.html` is a static page, but the server redirects anonymous users to `/login.html` and non-admin users to `/index.html`.
- Other files under `public/` are served as static files.
- API routes not present in the permission map are denied by default.

### API Examples

Create a student:

```bash
curl -b cookies.txt -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Ana Lopez","usuario":"ana","contrasena":"ana123","rol":"alumno"}'
```

Response (`201 Created`):

```json
{"ok":true}
```

List users:

```bash
curl -b cookies.txt http://localhost:8080/api/usuarios
```

Response:

```json
[
  {"nombre":"Administrador","usuario":"admin","rol":"admin"},
  {"nombre":"Ana Lopez","usuario":"ana","rol":"alumno"}
]
```

Change a role:

```bash
curl -b cookies.txt -X PUT http://localhost:8080/api/usuarios/ana/rol \
  -H "Content-Type: application/json" \
  -d '{"rol":"maestro"}'
```

Upload a file:

```bash
curl -b cookies.txt -F "archivo=@/tmp/documento.pdf" \
  http://localhost:8080/api/subir
```

Response (`201 Created`):

```json
{
  "id": 1,
  "nombre": "documento.pdf",
  "tamano": 20480,
  "mime": "application/pdf",
  "fecha": "2026-12-09"
}
```

List and download files:

```bash
curl -b cookies.txt http://localhost:8080/api/archivos
curl -o descargado.pdf http://localhost:8080/archivo/1
```

The download route is public by ID, while listing files requires a session. An unknown ID returns `404`.

Example of a forbidden student upload:

```bash
curl -c student.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"ana","contrasena":"ana123"}'

curl -b student.txt -F "archivo=@/tmp/documento.pdf" \
  http://localhost:8080/api/subir
```

Response (`403 Forbidden`):

```json
{"ok":false,"error":"Acceso denegado"}
```

Delete a user through the path endpoint:

```bash
curl -b cookies.txt -X DELETE http://localhost:8080/api/usuarios/ana
```

The legacy `/api/eliminarUsuario` endpoint accepts the username in the body:

```bash
curl -b cookies.txt -X DELETE http://localhost:8080/api/eliminarUsuario \
  -H "Content-Type: application/json" \
  -d '{"usuario":"ana"}'
```

## Data Format

### Users: `usuarios` table

| Column | Type | Notes |
|--------|------|-------|
| `usuario` | TEXT | Primary key; must be unique. |
| `nombre` | TEXT | Display name. |
| `contrasena` | TEXT | Stored as plain text in this academic project. |
| `rol` | TEXT | `alumno`, `maestro`, or `admin`. |

The SQLite database is created at `data/sistema.db`. The table is created automatically when the server connects, and the default administrator is inserted when the table is empty.

### Uploaded files: `data/uploads/index.txt`

Each uploaded file is stored in `data/uploads/` with a unique disk name. Its metadata is appended to a pipe-separated index:

```text
id|nombreOriginal|nombreDisco|mime|tamano|fecha|usuario
```

Example:

```text
1|bienvenida.txt|1765312345_1_bienvenida.txt|text/plain; charset=utf-8|31|2026-12-09|admin
```

Fields:

| Field | Meaning |
|-------|---------|
| `id` | Numeric identifier used by `/archivo/{id}`. |
| `nombreOriginal` | Client filename, cleaned for storage. |
| `nombreDisco` | Unique name in the upload folder. |
| `mime` | MIME type resolved from the file extension. |
| `tamano` | Size in bytes. |
| `fecha` | Upload date in `YYYY-MM-DD` format. |
| `usuario` | Username of the uploader. |

The server sanitizes path separators and unsafe characters before writing a file. The original name is still displayed in the interface, but downloads use a cleaned `Content-Disposition` value.

### Sessions

Sessions are held in memory and are not stored in SQLite. Each session contains the username, display name, role, creation time, last activity time, and expiration time. Sessions expire after one hour and are lost when the server restarts.

## Error Responses

| Code | Meaning |
|------|---------|
| `200 OK` | Request completed successfully. |
| `201 Created` | A user or file was created. |
| `400 Bad Request` | Missing fields, invalid JSON, invalid ID, or malformed upload. |
| `401 Unauthorized` | No session, invalid session, or invalid login credentials. |
| `403 Forbidden` | The role cannot perform the action, or an administrator tried to change their own role. |
| `404 Not Found` | The user or file does not exist, or the path is unknown. |
| `405 Method Not Allowed` | The route exists but not with that HTTP method. |
| `409 Conflict` | The username is already registered. |
| `413 Payload Too Large` | The uploaded file exceeds 10 MB. |
| `415 Unsupported Media Type` | A JSON endpoint received another content type, or upload was not multipart. |
| `500 Internal Server Error` | A database or file write failed. |

Most API errors use this shape:

```json
{"ok":false,"error":"Acceso denegado"}
```

Some handlers return only an `error` field, and download errors are returned as plain text.

## Version Control

The repository follows a simplified Git Flow:

```text
main       stable releases
  |
  └── develop       integration branch
        |
        ├── feature/actividad-44
        └── feature/...
```

- `main` contains stable, tested versions. The final project is tagged `v1.0.0`.
- `develop` integrates completed features before they reach `main`.
- Each change is developed on a `feature/*` branch.
- Changes reach `develop` and `main` through pull requests rather than direct pushes.
- Commit messages follow the conventional `tipo: descripción` format, for example `feat: agregar autenticación`.
- Build output (`build/`, `servidor`, `*.o`) and runtime data (`data/sistema.db`, uploaded files) are excluded with `.gitignore`; the empty data folders are kept with `.gitkeep`.

## Architecture

The application is organized into layers with a one-directional dependency flow:

```text
Browser
  |
  v
Servidor (sockets, static files, /admin.html gate)
  |
  +--> HTTP helpers (parse request, build response)
  |
  +--> Aplicacion (API handlers and downloads)
         |
         +--> Router (role permissions)
         +--> Sesiones (in-memory sessions)
         +--> BaseDatosSQL (SQLite users)
         +--> RepositorioArchivos (file storage and index)
         +--> Usuario (domain model)
```

`main.cpp` creates a `Servidor` with the port, public folder, and database path. The server accepts one request at a time, parses it, serves static content or delegates API work, and closes the connection.

The detailed component responsibilities, request lifecycle, authorization flow, and limitations are documented in [docs/arquitectura.md](docs/arquitectura.md).

## Documentation

- [docs/arquitectura.md](docs/arquitectura.md): architecture, request flow, component responsibilities, and known limitations.
- [CHANGELOG.md](CHANGELOG.md): notable changes by version.
- Doxygen-style comments in `include/` and the main implementation files describe the purpose, parameters, and return values of the main classes and functions.
- The screenshots in `docs/screenshots/` show the login page, administration panel, and file management page.

## Author

Maintained by **alx01000101** on GitHub:

- GitHub: [github.com/alx01000101](https://github.com/alx01000101)
- Repository: [SISTEMA-ESCOLAR-POO](https://github.com/alx01000101/SISTEMA-ESCOLAR-POO)

## License

This project is intended for academic and educational use. The repository does not include a separate `LICENSE` file.
