# School System — Activity 42

Activity 42 is a **refactoring activity**. Its goal is to improve the structure of the project without changing its behavior. The monolithic `servidor.cpp` from the previous activities is now split into layers and modules under `src/` and `include/`.

The application continues to provide the same features:

- Static pages and the role-aware main page.
- Login, logout and in-memory sessions.
- User management with roles and permissions.
- The administration panel.
- File upload, listing and download.

No new endpoint or user-facing feature was added.

---

## Project Structure

```text
ACTIVIDAD 42/
├── include/
│   ├── Aplicacion.h          # API handlers and file downloads
│   ├── BaseDatosSQL.h        # SQLite persistence
│   ├── HTTP.h                # Request helpers, MIME and responses
│   ├── Multipart.h           # multipart/form-data parser
│   ├── Red.h                 # Platform socket definitions
│   ├── RepositorioArchivos.h # File index and storage
│   ├── Router.h              # Route permissions
│   ├── Servidor.h            # Network server and static files
│   ├── Sesiones.h            # Session storage and expiration
│   ├── Usuario.h             # Usuario hierarchy
│   └── Utilidades.h          # JSON, time and file utilities
├── src/
│   ├── main.cpp              # Creates and starts the server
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
├── public/                   # Static frontend, unchanged
│   ├── admin.html
│   ├── archivos.html
│   ├── index.html
│   ├── login.html
│   ├── registro.html
│   ├── app.js
│   ├── css/admin.css
│   ├── js/admin.js
│   ├── js/archivos.js
│   ├── img/logo.png
│   └── styles.css
├── data/
│   ├── .gitkeep
│   └── uploads/
│       └── .gitkeep
├── Makefile
└── README.md
```

Generated files such as `build/`, `servidor`, `data/sistema.db` and `data/uploads/index.txt` are not part of the source tree.

---

## Layers and Responsibilities

The code is organized around a small set of layers. Each one has one main reason to change.

| Module | Responsibility |
|--------|----------------|
| `main.cpp` | Create the server with the port, public folder and database path |
| `Servidor` | Sockets, accepting connections, reading requests, static files, `/admin.html` gate |
| `HTTP` | Extract method, path, body, headers and cookies; normalize paths; MIME table; build responses and redirects |
| `Router` | Permission map from `(route, method)` to allowed roles |
| `Aplicacion` | API handlers, login/logout, user management, file upload/list/download |
| `Sesiones` | Session IDs, expiration and last-activity updates |
| `Usuario` | Base class, `Alumno`, `Maestro`, `Administrador`, JSON and user factory |
| `BaseDatosSQL` | SQLite connection, schema creation, user CRUD and initial admin |
| `RepositorioArchivos` | Upload folder, index file, sanitized disk names and file reads |
| `Multipart` | Boundary extraction and simplified multipart parsing |
| `Utilidades` | JSON escaping and value extraction, current time, file reading |
| `Red` | Windows/POSIX socket types and close macros |

The dependencies point in one direction: the server uses the application layer, the application uses the domain and persistence layers, and the persistence layer uses the user model.

### Request flow

```text
Browser
  │
  ▼
Servidor
  │  reads the request and extracts its parts with HTTP
  ├── static route ──────────────► public/
  ├── /admin.html ───────────────► session + role check
  └── /api/... ──────────────────► Aplicacion
                                      │
                                      ├── Router (permission)
                                      ├── Sesiones
                                      ├── BaseDatosSQL
                                      └── RepositorioArchivos
```

The server no longer holds the user database or the permission map directly. It orchestrates the network and delegates the rest.

---

## Build and Run

Compile from the activity folder:

```bash
make
```

Run the server:

```bash
./servidor
```

The application is available at `http://localhost:8080`.

Remove the objects and the binary with:

```bash
make clean
```

The `Makefile` compiles every `.cpp` in `src/`, includes `include/` and links SQLite:

```make
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -Iinclude
LDLIBS   ?= -lsqlite3
```

A clean build produces no warnings.

---

## What Stayed the Same

Refactoring must preserve behavior. The following contracts are intentionally unchanged:

- The default administrator is still created as `admin` / `admin123` when the database is empty.
- The user table and its columns are unchanged.
- Sessions remain in memory and expire after one hour.
- The cookie is still `sessionId` with `Path=/; HttpOnly; SameSite=Lax`.
- The permission matrix, status codes and error messages are the same.
- `/admin.html` redirects anonymous users to `/login.html` and non-admins to `/index.html`.
- The upload limit is still 10 MB and returns `413`.
- Uploaded files still use sanitized names in `data/uploads/` and are registered in `index.txt`.
- Downloads still use `Content-Disposition: attachment`.
- The frontend files keep their IDs and behavior.

The only visible text change is the activity number in the page footers.

---

## API Summary

The routes, roles and responses are unchanged from Activity 41.

| Route | Method | Roles | Purpose |
|-------|--------|-------|---------|
| `/api/login` | POST | Public | Start a session |
| `/api/logout` | POST | Any session | Close a session |
| `/api/perfil` | GET | All roles | Current user data |
| `/api/usuarios` | GET, POST | Admin | List or create users |
| `/api/usuarios/{usuario}` | PUT, DELETE | Admin | Update or delete a user |
| `/api/usuarios/{usuario}/rol` | PUT | Admin | Change a role |
| `/api/eliminarUsuario` | DELETE | Admin | Delete a user by body |
| `/api/menus` | GET | All roles | Menus by user |
| `/api/calificaciones` | GET, POST | Admin, teacher | Grades placeholder |
| `/api/archivos` | GET | All roles | List uploaded files |
| `/api/subir` | POST | Admin, teacher | Upload a file |
| `/archivo/{id}` | GET | Public | Download an uploaded file |
| `/api/hola`, `/api/hora`, `/api/version`, `/api/status` | GET | All roles | Small status endpoints |

Static files under `public/` are served normally, except `/admin.html`, which is protected by the server.

---

## Verification

The refactored project was tested with the same flows as the previous activity:

### Build

```bash
make clean
make
```

Expected result: the binary is created with no errors or warnings.

### Login and roles

```bash
curl -c admin.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"admin","contrasena":"admin123"}'

curl -b admin.txt -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Ana Lopez","usuario":"ana","contrasena":"ana123","rol":"alumno"}'
```

Check the student restrictions:

```bash
curl -c alumno.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"ana","contrasena":"ana123"}'

curl -i -b alumno.txt http://localhost:8080/api/usuarios
# 403

curl -i -b alumno.txt http://localhost:8080/admin.html
# 302 to /index.html
```

### Files

```bash
printf 'hola\n' > /tmp/act42.txt
curl -b admin.txt -F "archivo=@/tmp/act42.txt" \
  http://localhost:8080/api/subir

curl -b admin.txt http://localhost:8080/api/archivos
curl -o /tmp/descargado.txt http://localhost:8080/archivo/1
cmp /tmp/act42.txt /tmp/descargado.txt
```

The following cases were checked:

- Upload as administrator and teacher returns `201`.
- Upload as student returns `403`.
- Upload without a session returns `401`.
- A file larger than 10 MB returns `413`.
- A name such as `../hack.txt` is saved with a sanitized disk name.
- Listing works for all authenticated roles.
- Download returns identical bytes for text, PNG and PDF files.
- An unknown ID returns `404`.
- The admin panel, user forms, role changes and file page work in Firefox.
- Restarting the server keeps the database and the file index.

### Browser flow

1. Log in as `admin`.
2. The login redirects to `/admin.html`.
3. The user table, search, create, edit, role change and delete work.
4. Open `/archivos.html`, upload a file and see it in the table.
5. Download the file and compare it with the original.
6. Log in as a student: the upload section is hidden and `/admin.html` redirects to the main page.
7. Log out and verify that a protected API returns `401`.

---

## Refactoring Notes

- The single `servidor.cpp` file was removed; the code now lives in `src/` and `include/`.
- Each class or layer has its own header with `#pragma once`.
- HTTP parsing and response construction were extracted from `Servidor`.
- Permissions moved to `Router`.
- Session storage moved to `Sesiones`.
- User and database code moved to `Usuario` and `BaseDatosSQL`.
- File storage and multipart parsing moved to `RepositorioArchivos` and `Multipart`.
- API handlers and file downloads moved to `Aplicacion`.
- `main.cpp` only creates and starts the server.
- Shared helpers are in `Utilidades`; platform socket details are in `Red`.
- The `Makefile` replaces the manual compilation command.
- No route, response format, permission or user-facing behavior was changed.

---

## What Changed in This Activity

- Added `src/` and `include/` with one module per responsibility.
- Split the server, HTTP layer, router, sessions, application handlers, database, users and file repository.
- Added `Makefile` targets `all`, `clean` and per-file object builds.
- Reduced `main.cpp` to the server instantiation and startup call.
- Kept `public/`, `data/` and all existing behavior.
- Updated the README for the new structure and build process.
