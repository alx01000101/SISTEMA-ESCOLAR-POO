# School System — Activity 37

Activity 37 adds **authentication**. The system now has a login page and an endpoint that checks a username and password against SQLite before saying whether the credentials are valid.

The user list, menus and CRUD from the previous activities keep working. The new piece is the login flow and a default administrator account so the system can be used from the first run.

---

## Project Structure

```text
ACTIVIDAD 37/
├── public/
│   ├── index.html       # User management page
│   ├── login.html       # Login form
│   ├── registro.html    # Alternative user registration page
│   ├── styles.css       # Global styles, login card and messages
│   ├── app.js           # User CRUD + login fetch
│   └── img/
│       └── logo.png     # School logo
├── data/
│   ├── .gitkeep         # Keeps the folder in the repository
│   └── sistema.db       # Created automatically by SQLite (not committed)
├── servidor.cpp         # Usuario hierarchy + BaseDatosSQL + Servidor
└── README.md
```

---

## How Login Works

1. The user opens `login.html`.
2. The browser sends `POST /api/login` with `usuario` and `contrasena` as JSON.
3. The server extracts both fields and checks that neither is empty.
4. `BaseDatosSQL::buscarUsuario()` searches the user by username using a prepared statement.
5. The server compares the stored password with the received one.
6. It responds with `200 OK` and the user's public data, or `401 Unauthorized` with a generic error.
7. The page shows the result and redirects to the main page.

The password is **never** returned in the response and is **never** written to the server log.

---

## The Login Page

`public/login.html` contains a simple card with:

- A username field (`autocomplete="username"`).
- A password field (`type="password"`, `autocomplete="current-password"`).
- A submit button that is disabled while the request is running.
- A message area for success and error states.

The JavaScript lives in `app.js` and only runs when the login form exists, so the same file can be used by the other pages.

After a successful login the page shows `Bienvenido, [nombre]` and redirects to the main page. Role-specific panels arrive in a later activity; at this point every valid user returns to the same page.

---

## `POST /api/login`

### Request

```json
{
  "usuario": "admin",
  "contrasena": "admin123"
}
```

The request must use `Content-Type: application/json`. The route only accepts `POST`.

### Success — `200 OK`

```json
{
  "ok": true,
  "usuario": "admin",
  "nombre": "Administrador",
  "rol": "admin"
}
```

The response includes the role so the frontend can use it in the next activities, but it never includes the password.

### Errors

| Case | Status | Response |
|------|--------|----------|
| Missing username or password | `400 Bad Request` | `{"ok":false,"error":"Datos incompletos"}` |
| Wrong username or wrong password | `401 Unauthorized` | `{"ok":false,"error":"Credenciales inválidas"}` |
| Wrong method | `405 Method Not Allowed` | `{"ok":false,"error":"Método no permitido"}` |
| Wrong content type | `415 Unsupported Media Type` | `{"ok":false,"error":"Formato no soportado"}` |

A nonexistent user and a wrong password produce **exactly the same** response. This avoids revealing which usernames exist.

---

## Default Administrator

When the database is created, the server inserts an initial administrator if no `admin` user exists:

```text
usuario:    admin
contraseña: admin123
rol:        admin
```

This account exists only to make the first login possible. The seed is idempotent: if the administrator already exists, nothing is overwritten.

In a real deployment this password would be changed immediately and stored as a hash. For this academic project the password is kept in plain text, which is documented as technical debt in the source code.

---

## Security Notes

| Topic | This activity | Production |
|-------|---------------|------------|
| Password storage | Plain text, documented as debt | Hash + salt with bcrypt or argon2 |
| Transport | HTTP on localhost | HTTPS required |
| Sessions | Not yet | Cookie session or token |
| Rate limiting | Not implemented | Limit failed attempts |
| Login errors | Generic message | Generic message |
| Password in logs | Never | Never |
| SQL | Prepared statements | Prepared statements |

The login only proves the credentials are valid. It does **not** protect the other routes yet: this is the topic of the next activity, where sessions are added and protected endpoints start checking who is making the request.

The source includes this reminder near the administrator seed:

```cpp
// TODO (deuda técnica): almacenar contraseñas con hash + salt (bcrypt).
// Aceptable en entorno académico; inaceptable en producción.
```

---

## Quick Test

Compile and run:

```bash
g++ -std=c++17 servidor.cpp -o servidor -lsqlite3
./servidor
```

Open `http://localhost:8080/login.html` and try the default account.

From the terminal, a successful login:

```bash
curl -i -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"admin","contrasena":"admin123"}'
```

A failed login:

```bash
curl -i -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"admin","contrasena":"incorrecta"}'
```

Both a nonexistent user and a wrong password return the same `401` response.

---

## What Changed in This Activity

- Added `public/login.html` with the login form.
- Added `POST /api/login` with validation, generic errors and JSON responses.
- Added a basic login fetch flow to `public/app.js`.
- Added login card and message styles to `public/styles.css`.
- Added a login link to the main page.
- The server creates a default `admin` / `admin123` administrator when the database is empty.
- Added the technical-debt comment about plain-text passwords.
