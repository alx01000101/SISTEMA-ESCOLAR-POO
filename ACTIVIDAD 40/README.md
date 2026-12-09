# School System — Activity 40

Activity 40 adds a **dedicated administration panel**. Until now, administrators managed users from the main page. This activity separates that work into its own page and protects it on the server, not only in the browser.

The panel can:

- List every user.
- Search by name, username or role without reloading.
- Register, edit and delete users.
- Change a user's role.
- Show a small summary by role.
- Close the current session.

Only an administrator can open the page or use its API.

---

## Project Structure

```text
ACTIVIDAD 40/
├── public/
│   ├── admin.html        # Administration panel
│   ├── css/
│   │   └── admin.css     # Panel layout, table, form and alerts
│   ├── js/
│   │   └── admin.js      # Session check and user-management logic
│   ├── index.html        # Main page, now links to the panel for admins
│   ├── login.html        # Login form
│   ├── registro.html     # Alternative registration page
│   ├── styles.css        # Shared styles
│   ├── app.js            # Login, session and role-aware main page
│   └── img/
│       └── logo.png      # School logo
├── data/
│   ├── .gitkeep          # Keeps the folder in the repository
│   └── sistema.db        # Created automatically by SQLite (not committed)
├── servidor.cpp          # Server, sessions, permissions and role endpoint
└── README.md
```

---

## How Access Works

The browser is not trusted. The server checks the session before sending the panel:

| Request | Result |
|---------|--------|
| `GET /admin.html` without a valid session | `302` to `/login.html` |
| `GET /admin.html` with a non-admin session | `302` to `/index.html` |
| `GET /admin.html` with an admin session | The panel is served |
| Any `/api/usuarios...` request from a non-admin | `403 Forbidden` |

The redirect is implemented before the static file is read, so a user cannot bypass the panel by typing the URL directly:

```cpp
} else if (ruta == "/admin.html") {
    Sesion sesion;
    if (sessionId.empty() || !validarSesion(sessionId, sesion)) {
        respuesta = construirRedireccion("/login.html");
    } else if (sesion.rol != "admin") {
        respuesta = construirRedireccion("/index.html");
    } else {
        respuesta = servirArchivo(ruta);
    }
}
```

`admin.js` repeats the check with `/api/perfil` as a second layer. If the session expires while the page is open, the API returns `401` and the browser returns to the login page.

After a successful login:

- An administrator goes to `/admin.html`.
- A teacher or student goes to `/`.

---

## The Role Endpoint

The panel changes roles through a dedicated route:

```http
PUT /api/usuarios/{usuario}/rol
Content-Type: application/json

{"rol": "maestro"}
```

The server:

1. Requires an administrator session.
2. Rejects an unknown role with `400`.
3. Returns `404` if the user does not exist.
4. Rejects changing the administrator's own role with `403`.
5. Updates only the role and keeps the rest of the user record.

The existing `PUT /api/usuarios/{usuario}` also validates that an administrator cannot change their own role. Self-deletion is blocked in both delete routes:

```http
DELETE /api/usuarios/{usuario}
DELETE /api/eliminarUsuario
```

A successful role change returns:

```json
{"ok":true}
```

The permission map already treats every `/api/usuarios/...` path as `/api/usuarios`, so the new endpoint automatically uses the admin-only `PUT` rule.

---

## Session Role Policy

The role is copied into the session when the user logs in. If an administrator changes another user's role, the database is updated immediately, but the affected user's active session keeps the old role until that user logs out and logs in again.

This keeps the activity focused on the panel. A stricter design could reload the role on every request or invalidate the sessions of users whose role changed.

---

## The Panel

### Header and summary

The header shows the administrator's name and role, plus a logout button. Four summary cards show the total number of users and how many are students, teachers and administrators.

### Search

The search box filters the already loaded list by name, username or role. It runs in the browser, so the table updates on every keystroke without another request. The status line shows both the filtered and total counts:

```text
1 de 3 usuario(s)
```

### User table

Each row contains:

| Column | Content |
|--------|---------|
| Name | Full name |
| Username | Login name |
| Role | A `select` with Student, Teacher and Administrator |
| Actions | Edit and delete buttons |

Changing the role `select` asks for confirmation and sends the new value to `PUT /api/usuarios/{usuario}/rol`. If the request fails, the `select` returns to its previous value.

The row for the logged-in administrator keeps its role selector and delete button disabled. The server enforces the same rule, so disabling the controls is only a convenience.

### Create and edit form

The form starts hidden. **Nuevo usuario** opens it in create mode; **Editar** opens it with the selected user's data.

- In create mode, the username can be changed and the password is required.
- In edit mode, the username is read-only and the password may be left empty. The server keeps the previous password when the field is empty.
- The current administrator cannot change their own role from the edit form; the role field is disabled.
- A duplicate username returns `409` and is shown in the alert box.
- The form closes after a successful save and the table reloads.

### Alerts

Messages use one element, `#alerta`, with success and error styles. The text is written with `textContent`, never injected as HTML.

### Logout

The logout button calls `POST /api/logout`, clears `sessionStorage` and returns to the login page.

---

## API Summary

| Route | Method | Roles | Purpose |
|-------|--------|-------|---------|
| `/admin.html` | GET | Admin | Serve the panel (redirects otherwise) |
| `/api/usuarios` | GET | Admin | List users |
| `/api/usuarios` | POST | Admin | Create a user |
| `/api/usuarios/{usuario}` | PUT | Admin | Update name, password or role |
| `/api/usuarios/{usuario}` | DELETE | Admin | Delete a user |
| `/api/usuarios/{usuario}/rol` | PUT | Admin | Change only the role |
| `/api/eliminarUsuario` | DELETE | Admin | Delete a user by body |
| `/api/perfil` | GET | All sessions | Confirm the current session |
| `/api/logout` | POST | All sessions | Close the session |

All API routes keep the authorization rules from Activity 39. The panel does not add a new exception: if a request is not explicitly allowed, it is denied.

---

## Testing with curl

Log in as the default administrator:

```bash
curl -c admin.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"admin","contrasena":"admin123"}'
```

Create two users:

```bash
curl -b admin.txt -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Ana Lopez","usuario":"ana","contrasena":"ana123","rol":"alumno"}'

curl -b admin.txt -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Luis Perez","usuario":"luis","contrasena":"luis123","rol":"maestro"}'
```

Change a role:

```bash
curl -b admin.txt -X PUT http://localhost:8080/api/usuarios/luis/rol \
  -H "Content-Type: application/json" \
  -d '{"rol":"alumno"}'
```

Check the admin page redirects:

```bash
# No session: 302 to /login.html
curl -i http://localhost:8080/admin.html

# Student session: 302 to /index.html
curl -c alumno.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"ana","contrasena":"ana123"}'

curl -i -b alumno.txt http://localhost:8080/admin.html
```

Check the self-protection rules:

```bash
# 403: the administrator cannot change their own role
curl -b admin.txt -X PUT http://localhost:8080/api/usuarios/admin/rol \
  -H "Content-Type: application/json" \
  -d '{"rol":"alumno"}'

# 403: the administrator cannot delete themselves
curl -b admin.txt -X DELETE http://localhost:8080/api/usuarios/admin
```

Useful status codes:

| Code | Meaning |
|------|---------|
| `200` | Request completed |
| `201` | User created |
| `400` | Invalid data or role |
| `401` | No valid session |
| `403` | Valid session without permission, or self-protection rule |
| `404` | User not found |
| `409` | Username already exists |
| `302` | Panel redirect |

---

## What Changed in This Activity

- Added `public/admin.html`, `public/css/admin.css` and `public/js/admin.js`.
- Added a server-side gate for `/admin.html`: no session goes to login, non-admin goes to the main page.
- Added `PUT /api/usuarios/{usuario}/rol` for role changes.
- Blocked changing the administrator's own role and deleting themselves on the server.
- Disabled the same actions for the current administrator in the interface.
- Changed the login redirect: administrators go to `/admin.html`; other roles go to `/`.
- Added an administrator link to the main page, visible only to admins.
- Added search, summary cards, create/edit/delete forms and inline role selection to the panel.
- Kept all previous authorization rules and the existing user API behavior.
