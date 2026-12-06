# School System — Activity 34

Activity 34 is the first step into real persistence. The text file is gone and the project now stores its data in a **SQLite** database. The server is also reorganized around three classes, each with a single responsibility:

- **`Usuario`** represents a user.
- **`BaseDatosSQL`** handles persistence and SQL.
- **`Servidor`** handles HTTP, sockets and routing.

The student module is replaced by a **user module** with four fields: full name, username, password and role. The page now lets you create, list, edit and delete users.

---

## Project Structure

```text
ACTIVIDAD 34/
├── public/
│   ├── index.html       # Main page: user form, table and summary cards
│   ├── registro.html    # Alternative user registration page
│   ├── styles.css       # Global styles, layout and responsive design
│   ├── app.js           # DOM logic, fetch requests and CRUD interactions
│   └── img/
│       └── logo.png     # School logo
├── data/
│   ├── .gitkeep         # Keeps the folder in the repository
│   └── sistema.db       # Created automatically by SQLite (not committed)
├── servidor.cpp         # HTTP server + Usuario + BaseDatosSQL
└── README.md
```

---

## The Three Classes

### `Usuario`

A pure data class. It knows nothing about HTTP, sockets or SQL.

| Element | Purpose |
|---------|---------|
| `nombre` | Full name |
| `usuario` | Unique username |
| `contrasena` | Password |
| `rol` | `alumno`, `maestro` or `admin` |
| `esValido()` | Checks that the required fields are present |
| `aJSON()` | Serializes the user for HTTP responses |

All attributes are **private** and are accessed through getters and setters.

### `BaseDatosSQL`

Owns the SQLite connection and hides every SQL detail from the rest of the program.

| Operation | Method |
|-----------|--------|
| Open the database and create the table | `conectar()` |
| Close the connection | `desconectar()` |
| Insert a user | `guardarUsuario()` |
| Update a user | `actualizarUsuario()` |
| Delete a user | `eliminarUsuario()` |
| Find one user | `buscarUsuario()` |
| List every user | `listarUsuarios()` |
| Check whether a username exists | `existeUsuario()` |

All queries use **prepared statements**, so user input is never concatenated into SQL.

### `Servidor`

The server now **has a** `BaseDatosSQL` (composition). It never writes SQL directly; it asks the database object to do the work and then builds the HTTP response.

```cpp
class Servidor {
private:
    BaseDatosSQL baseDatos;
    // ...
};
```

`main` only creates the server:

```cpp
int main() {
    Servidor servidor(PUERTO, "public", "data/sistema.db");
    servidor.iniciar();
    return 0;
}
```

---

## Database Schema

```sql
CREATE TABLE IF NOT EXISTS usuarios (
    usuario    TEXT PRIMARY KEY,
    nombre     TEXT NOT NULL,
    contrasena TEXT NOT NULL,
    rol        TEXT NOT NULL
);
```

The table is created automatically the first time the server starts. The database file is generated at `data/sistema.db`.

---

## API

| Operation | HTTP Method | Route                    | Result |
|-----------|-------------|--------------------------|--------|
| List      | GET         | `/api/usuarios`          | `200 OK` + users (without passwords) |
| Create    | POST        | `/api/usuarios`          | `201 Created` |
| Update    | PUT         | `/api/usuarios/{usuario}`| `200 OK` + updated user |
| Delete    | DELETE      | `/api/usuarios/{usuario}`| `200 OK` |

The demo endpoints from previous activities are still available: `/api/hola`, `/api/hora`, `/api/version` and `/api/status`.

### Example request

```bash
curl -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Ana López","usuario":"ana_lopez","contrasena":"secreto","rol":"alumno"}'
```

### Behavior details

- A duplicate username returns `409 Conflict`.
- An invalid or missing field returns `400 Bad Request`.
- A missing user on update or delete returns `404 Not Found`.
- Passwords are **never** included in any HTTP response.
- When editing a user, leaving the password field empty keeps the current password.
- Valid roles are `alumno`, `maestro` and `admin`.

---

## How to Run

### Requirements

- A C++17 compiler.
- SQLite development files.

On macOS, the system already includes SQLite. If you use Homebrew and need the headers or library, install them with:

```bash
brew install sqlite3
```

On Debian/Ubuntu:

```bash
sudo apt install libsqlite3-dev
```

### Step 1 — Compile the server

On Linux / macOS:

```bash
g++ -std=c++17 servidor.cpp -o servidor -lsqlite3
```

On Windows (MinGW), make sure `sqlite3.h` and `libsqlite3.a` are available:

```bash
g++ -std=c++17 servidor.cpp -o servidor.exe -lsqlite3 -lws2_32
```

### Step 2 — Start the server

Run it from the activity folder, because the server uses relative paths for `public/` and `data/`:

```bash
./servidor
```

You should see something like:

```text
[DB] Base de datos lista: data/sistema.db
Servidor escuchando en http://localhost:8080
```

### Step 3 — Open the website

Go to:

```text
http://localhost:8080
```

Register a user, edit it, delete it and refresh the page. The information remains in SQLite even after restarting the server.

---

## Inspecting the Database

You can open the database with the SQLite CLI:

```bash
sqlite3 data/sistema.db "SELECT usuario, nombre, rol FROM usuarios;"
```

Or use a graphical tool such as DB Browser for SQLite.

The database file is generated locally and should not be committed to the repository. The `data/.gitkeep` file keeps the folder itself in Git.

---

## Notes

- **Passwords are stored in plain text** for this academic activity. In a real system they must be hashed with a salt (bcrypt, Argon2, etc.). This is technical debt, not a production design.
- SQL injection is prevented by using prepared statements for every query.
- The previous `data/usuarios.txt` file is no longer used. The new data model (username, password, role) is different, so the old student records are not migrated automatically.
- The frontend still includes the JavaScript POO classes from previous activities, even though the user module now works with the API data.
- Every database operation logs its errors to the console, but internal SQL details are never exposed to the browser.
