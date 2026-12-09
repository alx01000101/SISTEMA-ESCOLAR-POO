# Architecture

This document explains how Sistema Escolar is organised, how a request moves through the C++ server, and which trade-offs were accepted for an academic project.

## Overview

Sistema Escolar is a single-process web application. The same executable listens on TCP port `8080`, serves the frontend from `public/`, and answers the `/api/*` endpoints with JSON. There is no framework, reverse proxy, template engine, or JavaScript bundler.

The code follows a layered structure:

```text
main.cpp
  |
  v
Servidor ──────────────► HTTP + Red
  |
  ├── static files ────► public/
  ├── /admin.html ─────► session and role gate
  └── /api/* ──────────► Aplicacion
                            |
                            ├── Router (permissions)
                            ├── Sesiones (active sessions)
                            ├── BaseDatosSQL ──► Usuario ──► Utilidades
                            ├── RepositorioArchivos ──► Multipart + Utilidades
                            └── HTTP response builders
```

Dependencies point downward. `Servidor` knows how to accept and parse connections, but it does not contain user SQL, session maps, or permission tables. `Aplicacion` coordinates the API use cases and delegates each concern to a specialised module.

## Component Responsibilities

| Component | Location | Responsibility |
|-----------|----------|----------------|
| `main` | `src/main.cpp` | Creates a `Servidor` with port `8080`, the `public/` folder, and `data/sistema.db`, then blocks in `iniciar()`. |
| `Servidor` | `include/Servidor.h`, `src/Servidor.cpp` | Owns the listening socket, accepts clients sequentially, reads complete HTTP requests, serves static files, protects `/admin.html`, and dispatches API and download routes. |
| `Red` | `include/Red.h` | Provides POSIX socket types and close operations, with Winsock definitions available for Windows compilation. |
| `HTTP` | `include/HTTP.h`, `src/HTTP.cpp` | Extracts the method, path, body, content type, and cookies; normalises paths; rejects unsafe paths; maps extensions to MIME types; builds responses, redirects, and cookies. |
| `Aplicacion` | `include/Aplicacion.h`, `src/Aplicacion.cpp` | Implements login, logout, profile, user management, menus, grade placeholders, file listing and upload, and binary downloads. |
| `Router` | `include/Router.h`, `src/Router.cpp` | Stores the `(route, method) -> allowed roles` map and denies unknown combinations. |
| `Sesiones` | `include/Sesiones.h`, `src/Sesiones.cpp` | Creates random session IDs, stores session data in memory, refreshes activity, and removes expired sessions. |
| `Usuario` | `include/Usuario.h`, `src/Usuario.cpp` | Defines the abstract `Usuario` base class plus `Alumno`, `Maestro`, and `Administrador`; serialises users to JSON and constructs them from request JSON. |
| `BaseDatosSQL` | `include/BaseDatosSQL.h`, `src/BaseDatosSQL.cpp` | Owns the SQLite connection, creates the users table, implements user CRUD, and seeds the default administrator. |
| `RepositorioArchivos` | `include/RepositorioArchivos.h`, `src/RepositorioArchivos.cpp` | Creates the upload folder, sanitises names, writes file bytes, appends metadata to `index.txt`, reads records, and returns the physical path. |
| `Multipart` | `include/Multipart.h`, `src/Multipart.cpp` | Extracts the boundary and finds the first file part in a multipart body. |
| `Utilidades` | `include/Utilidades.h`, `src/Utilidades.cpp` | Escapes JSON, extracts flat JSON values, formats the current time, and reads files. |

## Request Lifecycle

1. `main` constructs `Servidor` and calls `iniciar()`.
2. `Servidor::iniciar` initialises the socket library when needed, opens the database, seeds the administrator, creates the repository, binds port `8080`, and starts listening.
3. `aceptarClientes` accepts one client and passes it to `atenderCliente`. The current implementation processes requests sequentially.
4. `leerPeticionCompleta` reads headers, obtains `Content-Length`, and continues reading until the complete body is available.
5. `HTTP` helpers extract the method, path, body, content type, and `sessionId` cookie. `normalizarRuta` removes query strings and `rutaSegura` rejects traversal attempts.
6. The server chooses a branch:

```text
if path starts with /api/      -> Aplicacion::manejarAPI
else if path == /admin.html    -> session + role gate, then static file
else if path starts /archivo/  -> Aplicacion::servirArchivoSubido
else                           -> Servidor::servirArchivo (public/)
```

7. The response is written to the socket and the connection is closed.

## Authentication Flow

```text
Browser
  |  POST /api/login {usuario, contrasena}
  v
Aplicacion::manejarAPI
  |  BaseDatosSQL::buscarUsuario
  |  compare stored password
  |  Sesiones::crear
  v
HTTP 200 + Set-Cookie: sessionId=...; HttpOnly
```

- Passwords are compared as plain text. This is a deliberate simplification for the course, not a production design.
- Session IDs are generated with a random source.
- The cookie is `HttpOnly`, path `/`, `SameSite=Lax`, and expires after one hour.
- Sessions are held in memory. A restart logs everyone out, but the SQLite accounts and uploaded files remain.
- Every API route except `/api/login` first checks for a valid session. A missing or expired session returns `401`.
- `/api/logout` deletes the session and sends a cookie with `Max-Age=0`.

## Authorization Flow

After authentication, `Aplicacion` calls `Router::autorizado` with the request path, method, and role.

- The permission map is built once in the `Router` constructor.
- Unknown routes and methods are denied.
- `/api/usuarios/{usuario}` and `/api/usuarios/{usuario}/rol` reuse the `/api/usuarios` permissions.
- A failed permission check returns `403` with a JSON error.
- The UI also hides actions that a role cannot use, but the server check is the authoritative one.

The `/admin.html` page is not an API route. `Servidor` protects it directly:

- No valid session: redirect to `/login.html`.
- Valid session but role is not `admin`: redirect to `/index.html`.
- Admin session: serve the page.

## File Management Flow

### Upload

```text
Browser (multipart/form-data, field "archivo")
  |
  v
Aplicacion::manejarAPI (requires admin or teacher)
  |  validate content type and boundary
  |  Multipart::parsearMultipart
  |  reject payloads larger than 10 MB -> 413
  |  resolve MIME from the extension
  v
RepositorioArchivos::guardarArchivo
  |  sanitise original name
  |  build unique disk name
  |  write binary file to data/uploads/
  |  append metadata to data/uploads/index.txt
  v
HTTP 201 with file metadata
```

The client-provided MIME type is not trusted for storage; the server resolves the type from the filename extension. The original name is retained for display, while the disk name is made unique and sanitised. Path separators and unsafe characters are removed before a file is written.

### Listing and download

- `GET /api/archivos` requires any authenticated role and reads valid lines from the index.
- `GET /archivo/{id}` is public and checks the numeric ID, the index record, and the physical file.
- Downloads use `Content-Disposition: attachment` and the cleaned original filename.

## Persistence

### SQLite user table

```sql
CREATE TABLE IF NOT EXISTS usuarios (
    usuario    TEXT PRIMARY KEY,
    nombre     TEXT NOT NULL,
    contrasena TEXT NOT NULL,
    rol        TEXT NOT NULL
);
```

`BaseDatosSQL::conectar` opens `data/sistema.db`, creates the table when necessary, and returns its status. `sembrarAdmin` inserts the default administrator only when no `admin` row exists.

### File index

The repository uses a pipe-separated text file instead of a second SQL table:

```text
id|nombreOriginal|nombreDisco|mime|tamano|fecha|usuario
```

This keeps the exercise small and makes file records easy to inspect. The trade-off is that the index has no transactions, no concurrent writers, and no indexed lookup. The class reads valid lines and skips malformed ones.

## Error Handling

- `HTTP` helpers build consistent responses with `Content-Length` and `Connection: close`.
- API handlers return explicit status codes and JSON errors; unknown handlers fall through to static file resolution.
- Upload failures are distinguished as `415` (wrong content type), `400` (malformed multipart), `413` (too large), and `500` (write failure).
- User handlers distinguish `400` (invalid data), `401` (not authenticated), `403` (forbidden or self-protection), `404` (missing user), `409` (duplicate username), and `500` (database failure).
- The server closes the socket after every request; there is no keep-alive handling.

## Design Decisions and Trade-offs

| Decision | Reason | Limitation |
|----------|--------|------------|
| No web framework | The activity focuses on HTTP, sockets, and C++ design. | More manual parsing and no built-in middleware. |
| Layered modules | Each concern has a clear owner and can be tested or replaced independently. | More files and more wiring than a single-file server. |
| In-memory sessions | Simple and adequate for one server process. | Sessions are lost on restart and cannot be shared across processes. |
| SQLite users | Reliable relational persistence with almost no setup. | No connection pool or migration system. |
| Flat-file upload index | Easy to read and inspect during the course. | No transactional updates, locking, or fast searches. |
| Sequential request loop | Keeps the exercise understandable and avoids thread-safety work. | A slow request blocks other clients; not intended for high concurrency. |
| Plain-text passwords | Avoids introducing a crypto dependency in the exercise. | Unacceptable for production; a real system should hash and salt passwords. |
| Server-side admin gate | Prevents the admin page from being served to non-admin sessions. | The UI still needs its own checks and API permissions remain authoritative. |

## Known Limitations

- No TLS: traffic is plain HTTP.
- No password hashing or password policy.
- No CSRF token; the session cookie uses `SameSite=Lax`, but this is not a complete CSRF defence.
- No rate limiting or login lockout.
- No concurrent request handling.
- No pagination for users or files.
- No database migration or backup workflow.
- The file index is not safe for multiple simultaneous writers.
- The application is designed for local academic use, not production deployment.

## Extension Points

The module boundaries make the following changes relatively contained:

- Add a new API route in `Router` and a handler in `Aplicacion`.
- Replace the password comparison with a hash verification inside the login handler.
- Move sessions to a persistent store by replacing `Sesiones`.
- Add file metadata columns by changing the index format and `InfoArchivo`.
- Serve over TLS by changing the listener or placing a TLS terminator in front of the process.
- Add automated API tests around `Aplicacion` and persistence tests around `BaseDatosSQL`.

## Related Documentation

- [README](../README.md): setup, usage, API reference, and screenshots.
- [CHANGELOG](../CHANGELOG.md): changes by version.
- Doxygen comments in the headers describe individual classes and functions.
