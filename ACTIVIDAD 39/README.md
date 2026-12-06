# School System — Activity 39

Activity 39 adds **authorization by roles**. The previous activity answered *who* the user is. This one answers *what that user is allowed to do*.

Every protected request now follows the same order:

1. Is there a valid session? If not: `401 Unauthorized`.
2. Does the session role have permission for this route and method? If not: `403 Forbidden`.
3. Only then the handler runs.

The interface also adapts to the role, but that is only a usability improvement: the server always enforces the rules.

---

## Project Structure

```text
ACTIVIDAD 39/
├── public/
│   ├── index.html       # User management page, admin-only sections
│   ├── login.html       # Login form
│   ├── registro.html    # Alternative user registration page
│   ├── styles.css       # Global styles, session bar and access message
│   ├── app.js           # Login, session, role-aware UI and CRUD
│   └── img/
│       └── logo.png     # School logo
├── data/
│   ├── .gitkeep         # Keeps the folder in the repository
│   └── sistema.db       # Created automatically by SQLite (not committed)
├── servidor.cpp         # Usuario hierarchy + database + sessions + permissions
└── README.md
```

---

## Roles

The three roles come from the `rol` column in SQLite:

| Role | Value | Purpose |
|------|-------|---------|
| Student | `alumno` | Own profile and student view |
| Teacher | `maestro` | Grades and teacher view |
| Administrator | `admin` | Full user management |

The role is loaded into the session at login. The client never sends its role when making a request; the server reads it from the session. Changing `sessionStorage` only changes the interface, never the permissions.

---

## Permission Matrix

| Route | Method | Admin | Teacher | Student |
|-------|--------|:-----:|:-------:|:-------:|
| `/api/usuarios` | GET, POST, PUT, DELETE | Yes | No | No |
| `/api/eliminarUsuario` | DELETE | Yes | No | No |
| `/api/calificaciones` | GET, POST | Yes | Yes | No |
| `/api/perfil` | GET | Yes | Yes | Yes |
| `/api/menus` | GET | Yes | Yes | Yes |
| `/api/hola`, `/api/hora`, `/api/version`, `/api/status` | GET | Yes | Yes | Yes |
| `/api/archivos` | GET | Yes | Yes | Yes |
| `/api/subir` | POST | Yes | Yes | No |

The last two routes are registered now because they belong to a later activity. The handlers will be added when file uploads are implemented.

`PUT` and `DELETE` on `/api/usuarios/{usuario}` use the same rule as `/api/usuarios`. The authorization function recognizes the prefix.

---

## Permission Map in the Code

The rules live in one place:

```cpp
std::map<std::pair<std::string, std::string>, std::set<std::string>> permisos;
```

They are loaded once in the constructor:

```cpp
void Servidor::cargarPermisos() {
    auto add = [this](const std::string& ruta, const std::string& metodo,
                      std::initializer_list<std::string> roles) {
        permisos[{ruta, metodo}] = std::set<std::string>(roles);
    };

    add("/api/eliminarUsuario", "DELETE", {"admin"});
    add("/api/calificaciones",  "GET",    {"admin", "maestro"});
    add("/api/calificaciones",  "POST",   {"admin", "maestro"});
    add("/api/perfil",          "GET",    {"admin", "maestro", "alumno"});
    // ...
}
```

The check is simple and **denies by default**:

```cpp
bool Servidor::autorizado(const std::string& ruta, const std::string& metodo,
                          const std::string& rol) const {
    std::string rutaBase = ruta;
    if (ruta.rfind("/api/usuarios/", 0) == 0) {
        rutaBase = "/api/usuarios";
    }

    auto it = permisos.find({rutaBase, metodo});
    if (it == permisos.end()) {
        return false;   // no rule means no access
    }

    return it->second.count(rol) > 0;
}
```

A new route without a rule is denied to everyone until its permission is added.

---

## Authentication and Authorization

| Situation | Status | Meaning |
|-----------|--------|---------|
| No session or expired session | `401 Unauthorized` | The server does not know who you are |
| Valid session, role not allowed | `403 Forbidden` | The server knows you, but you cannot do this |
| Valid session, role allowed | `200` or the route's normal status | The request is processed |

Denied attempts are logged without exposing the session ID or any password:

```text
[403] ana (alumno) intentó acceder a GET /api/usuarios
```

The response to the client is always generic:

```json
{"ok":false,"error":"Acceso denegado"}
```

---

## Example Endpoints

### `GET /api/perfil` — all roles

```json
{
  "usuario": "ana",
  "nombre": "Ana Lopez",
  "rol": "alumno"
}
```

### `GET /api/calificaciones` — admin and teacher

Returns an empty list for now. The purpose of this activity is the access rule, not a grades module.

```json
[]
```

### `POST /api/calificaciones` — admin and teacher

Returns `{"ok":true}`. A student receives `403`.

### `DELETE /api/eliminarUsuario` — admin only

```json
{
  "usuario": "ana"
}
```

A teacher or student receives `403`. A missing username returns `400`, and an unknown user returns `404`.

### User management — admin only

The existing CRUD under `/api/usuarios` is unchanged, but now only administrators can use it. A teacher or student receives `403` even if they call it directly with `curl`.

---

## Session Role Policy

The role is copied into the session at login. If an administrator changes another user's role while that user is logged in, the change is saved in the database but the active session keeps the old role until the user logs out and logs in again.

This is the simple policy chosen for this activity. A stricter system could reload the role from the database on every request or invalidate sessions when a role changes.

---

## Frontend

The login page stores the returned role in `sessionStorage` and then redirects to the main page. The main page:

1. Requests `/api/perfil` to confirm the session and obtain the current role.
2. Applies the `data-rol` rules:

```html
<li data-rol="admin"><a href="#registro">Registrar usuario</a></li>
<section id="lista" data-rol="admin">...</section>
```

```js
function aplicarPermisos(rol) {
  document.querySelectorAll('[data-rol]').forEach((el) => {
    const permitidos = el.dataset.rol.split(',').map((r) => r.trim());
    el.hidden = !permitidos.includes(rol);
  });

  const denegado = document.querySelector('#acceso-denegado');
  if (denegado) denegado.hidden = (rol === 'admin');
}
```

For `admin`, the form, user table, summary cards and management links are visible. For `maestro` and `alumno` they are hidden and a clear **Acceso denegado** message is shown.

The user list is only loaded when the role is `admin`. If the API ever answers `403`, the page shows the same message instead of a technical error.

This hiding is **only UX**. The server rejects forbidden requests regardless of what the interface displays.

---

## Testing with curl

Login as each role and store the cookie:

```bash
curl -c admin.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"admin","contrasena":"admin123"}'

curl -c maestro.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"luis","contrasena":"secreta2"}'

curl -c alumno.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"ana","contrasena":"secreta1"}'
```

Check the matrix:

```bash
# Admin: allowed
curl -i -b admin.txt http://localhost:8080/api/usuarios

# Teacher: grades allowed, users denied
curl -i -b maestro.txt http://localhost:8080/api/calificaciones
curl -i -b maestro.txt http://localhost:8080/api/usuarios

# Student: profile allowed, grades denied
curl -i -b alumno.txt http://localhost:8080/api/perfil
curl -i -b alumno.txt http://localhost:8080/api/calificaciones

# No session: 401
curl -i http://localhost:8080/api/perfil
```

---

## What Changed in This Activity

- Added the permission map and the `autorizado()` check.
- Added role validation after session validation.
- Added `403` responses and denied-attempt logging.
- Added `DELETE /api/eliminarUsuario` for administrators.
- Added placeholder `GET` and `POST` handlers for `/api/calificaciones`.
- Logout now requires a valid session, like the other protected routes.
- Added role-aware UI: admin-only sections, visible access-denied message and `data-rol` attributes.
- Stored the session role in `sessionStorage` for interface decisions only.
- Documented the permission matrix and the rule that the client is never trusted for authorization.
