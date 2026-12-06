# School System — Activity 38

Activity 38 adds **sessions with cookies**. Until now the login only confirmed that a username and password were correct. Each following request arrived with no memory of who had logged in.

Now a successful login creates a session, the browser stores a cookie, and every later request can be recognized automatically. The user can also close the session from the interface.

---

## Project Structure

```text
ACTIVIDAD 38/
├── public/
│   ├── index.html       # User management page with session bar
│   ├── login.html       # Login form
│   ├── registro.html    # Alternative user registration page
│   ├── styles.css       # Global styles, session bar and login card
│   ├── app.js           # User CRUD, login, profile and logout
│   └── img/
│       └── logo.png     # School logo
├── data/
│   ├── .gitkeep         # Keeps the folder in the repository
│   └── sistema.db       # Created automatically by SQLite (not committed)
├── servidor.cpp         # Usuario hierarchy + BaseDatosSQL + sessions + Servidor
└── README.md
```

---

## The Problem: HTTP Has No Memory

Each HTTP request is independent. Without extra information, the server cannot know that the `GET /api/usuarios` request comes from the same person who logged in a second ago.

The classic solution has three parts:

1. **Login:** the server verifies the credentials.
2. **Session:** the server creates an entry in an in-memory table and generates a random identifier.
3. **Cookie:** the server sends that identifier in a `Set-Cookie` header. The browser stores it and sends it back automatically in every request to the same site.

The client only holds the identifier. The user data stays on the server.

---

## Session Flow

```text
Browser                                      Server
   |                                            |
   |  POST /api/login                           |
   |  {"usuario":"admin","contrasena":"..."}    |
   |------------------------------------------->|
   |                                            |  check credentials
   |                                            |  create session in memory
   |  Set-Cookie: sessionId=<random 32 hex>     |
   |<-------------------------------------------|
   |                                            |
   |  GET /api/perfil                           |
   |  Cookie: sessionId=<random 32 hex>         |
   |------------------------------------------->|
   |                                            |  validate session
   |  {"usuario":"admin", ...}                  |
   |<-------------------------------------------|
   |                                            |
   |  POST /api/logout                          |
   |------------------------------------------->|
   |                                            |  erase session
   |  Set-Cookie: sessionId=; Max-Age=0         |
   |<-------------------------------------------|
```

---

## Session Data

```cpp
struct Sesion {
    std::string usuario;
    std::string nombre;
    std::string rol;
    std::time_t creada;
    std::time_t ultimaActividad;
    std::time_t expira;
};
```

The server keeps the sessions in a private `std::unordered_map`:

```cpp
std::unordered_map<std::string, Sesion> sesiones;
```

The key is the session identifier. All data is private to the server and cannot be modified by the client.

### Session identifier

- Generated with `std::random_device` and `std::mt19937_64`.
- Two 64-bit values are printed as 32 hexadecimal characters.
- That gives **128 bits** of randomness, which is effectively impossible to guess.
- A new identifier is generated on every successful login.

### Expiration

Each session expires one hour after creation:

```cpp
static constexpr int DURACION_SESION = 3600;
```

Every request validates the expiration time. If the session has expired, it is removed from the map and the request receives `401 Unauthorized`.

Sessions live in memory, so restarting the server logs everyone out. This is expected for this activity; persisting sessions in SQLite or Redis is future work.

---

## Cookie Attributes

The login response includes:

```text
Set-Cookie: sessionId=<id>; Path=/; HttpOnly; SameSite=Lax; Max-Age=3600
```

| Attribute | Purpose |
|-----------|---------|
| `Path=/` | The cookie is sent to every route on the site |
| `HttpOnly` | JavaScript cannot read it, which protects it from many XSS attacks |
| `SameSite=Lax` | The cookie is not sent on most cross-site requests, reducing CSRF |
| `Max-Age=3600` | The browser drops it after one hour |

`Secure` is not included because the project runs on `http://localhost`. In production the site must use HTTPS and the cookie must add `Secure`.

The logout response sends:

```text
Set-Cookie: sessionId=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0
```

`Max-Age=0` tells the browser to delete the cookie. The server also removes the session from its map, so the old identifier stops working even if someone copied it.

---

## API

### Public routes

| Method | Route | Description |
|--------|-------|-------------|
| `POST` | `/api/login` | Validate credentials and create a session |
| `POST` | `/api/logout` | Delete the session and clear the cookie |

Static files (`/login.html`, `/styles.css`, `/app.js`, images, etc.) remain public.

### Protected routes

All other `/api/` routes now require a valid session:

| Method | Route | Description |
|--------|-------|-------------|
| `GET` | `/api/perfil` | Data of the authenticated user |
| `GET` | `/api/usuarios` | List users |
| `POST` | `/api/usuarios` | Create a user |
| `PUT` | `/api/usuarios/{usuario}` | Update a user |
| `DELETE` | `/api/usuarios/{usuario}` | Delete a user |
| `GET` | `/api/menus` | Menus for all users |
| `GET` | `/api/hola`, `/api/hora`, `/api/version`, `/api/status` | Demo endpoints |

Without a valid cookie they return:

```json
{"ok":false,"error":"No autenticado"}
```

with status `401 Unauthorized`.

### `GET /api/perfil`

```json
{
  "usuario": "admin",
  "nombre": "Administrador",
  "rol": "admin"
}
```

The response is built from the server-side session, not from anything sent by the client.

---

## Frontend

The browser sends the session cookie automatically in same-origin `fetch` requests, so no manual header handling is needed.

The main page now includes:

- A session bar with the logged-in user's name and role.
- A **Cerrar sesión** button that calls `POST /api/logout` and returns to the login page.
- A hidden login link once the session is active.

When the page loads:

1. It requests `GET /api/perfil`.
2. If the response is `401`, it redirects to `login.html`.
3. If the response is correct, it shows the session bar and loads the user list.

The `cargarUsuarios()` function also redirects to the login page when it receives `401`, so a visitor cannot use the interface without a session.

---

## Security Notes

| Topic | Status | Notes |
|-------|--------|-------|
| Random 128-bit session ID | Implemented | `random_device` + `mt19937_64` |
| `HttpOnly` cookie | Implemented | Not readable from JavaScript |
| `SameSite=Lax` | Implemented | Helps against basic CSRF |
| Session expiration | Implemented | One hour |
| New ID on every login | Implemented | Prevents session fixation |
| Server-side logout | Implemented | Session removed from the map |
| `Secure` cookie | Pending | Requires HTTPS |
| Password hashing | Pending | Plain text remains technical debt |
| Rate limiting | Pending | Not part of this activity |
| CSRF tokens | Pending | Future hardening |

Authentication and authorization are different: this activity proves **who** the user is. Activity 39 will decide **what each role is allowed to do**.

---

## Testing with curl

Login and store the cookie:

```bash
curl -i -c cookies.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"admin","contrasena":"admin123"}'
```

Use the cookie:

```bash
curl -i -b cookies.txt http://localhost:8080/api/perfil
curl -i -b cookies.txt http://localhost:8080/api/usuarios
```

Try a protected route without a cookie:

```bash
curl -i http://localhost:8080/api/usuarios
```

It must return `401`.

Logout:

```bash
curl -i -b cookies.txt -X POST http://localhost:8080/api/logout
```

After logout, the profile request must return `401`, even if the old identifier is sent manually.

---

## What Changed in This Activity

- Added the `Sesion` structure and an in-memory session map.
- Added secure session identifier generation and expiration.
- Added cookie parsing and `Set-Cookie` response support.
- Login now creates a session and sends an `HttpOnly` cookie.
- Added `POST /api/logout`, which erases the session and clears the cookie.
- Added `GET /api/perfil`.
- Protected every `/api/` route except login and logout.
- Added the session bar, logout button, profile request and `401` redirect to the frontend.
- Documented the security decisions and remaining technical debt.
