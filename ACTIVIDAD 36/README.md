# School System — Activity 36

Activity 36 introduces **inheritance and polymorphism**. Until now every account was a plain `Usuario`. In this activity the system understands that an administrator, a teacher and a student are all users, but each one has a different menu and its own specific data.

The website looks the same, the database schema is the same, and the existing CRUD keeps working. The new part is the class hierarchy and the `/api/menus` endpoint, which shows the correct menu for each user without the server asking "what role is this?".

---

## Project Structure

```text
ACTIVIDAD 36/
├── public/
│   ├── index.html       # User form, table and summary cards
│   ├── registro.html    # Alternative user registration page
│   ├── styles.css       # Global styles and responsive design
│   ├── app.js           # User CRUD interactions
│   └── img/
│       └── logo.png     # School logo
├── data/
│   ├── .gitkeep         # Keeps the folder in the repository
│   └── sistema.db       # Created automatically by SQLite (not committed)
├── servidor.cpp         # Usuario hierarchy + BaseDatosSQL + Servidor
└── README.md
```

---

## Class Hierarchy

```text
                    ┌──────────────────────────────┐
                    │           Usuario            │  abstract
                    │──────────────────────────────│
                    │ # nombre                     │
                    │ # usuario                    │
                    │ # contrasena                 │
                    │ # rol                        │
                    │──────────────────────────────│
                    │ + obtenerMenu() const = 0    │
                    │ + aJSON()                    │
                    │ + esValido()                 │
                    │ + getters / setters          │
                    │ + virtual ~Usuario()         │
                    └──────────────┬───────────────┘
                                   │
          ┌────────────────────────┼────────────────────────┐
          │                        │                        │
          ▼                        ▼                        ▼
┌──────────────────┐    ┌──────────────────┐    ┌────────────────────┐
│      Alumno      │    │     Maestro      │    │   Administrador    │
│──────────────────│    │──────────────────│    │────────────────────│
│ - matricula      │    │ - especialidad   │    │ - departamento     │
│ - carrera        │    │ - numeroEmpleado │    │                    │
│──────────────────│    │──────────────────│    │────────────────────│
│ + obtenerMenu()  │    │ + obtenerMenu()  │    │ + obtenerMenu()    │
└──────────────────┘    └──────────────────┘    └────────────────────┘
```

`Usuario` is **abstract** because `obtenerMenu()` is a pure virtual method. It cannot be instantiated: the program must create one of the three concrete types.

Each derived class implements its own menu:

| Type | Menu |
|------|------|
| `Alumno` | View grades, subjects and schedule |
| `Maestro` | View subjects, register grades and see students |
| `Administrador` | Manage users, view reports and system settings |

---

## Polymorphism in the Code

The base class declares the contract and a virtual destructor:

```cpp
class Usuario {
protected:
    std::string nombre;
    std::string usuario;
    std::string contrasena;
    std::string rol;

public:
    virtual ~Usuario() = default;
    virtual std::string obtenerMenu() const = 0;
    // ...
};
```

Each derived class overrides it:

```cpp
class Alumno : public Usuario {
public:
    std::string obtenerMenu() const override {
        return "[Menú Alumno]\n"
               "  1. Ver calificaciones\n"
               "  2. Ver materias\n"
               "  3. Ver horario";
    }
};
```

The database never returns concrete objects. It returns **smart pointers to the base class**:

```cpp
std::unique_ptr<Usuario> buscarUsuario(const std::string& usuario);
std::vector<std::unique_ptr<Usuario>> listarUsuarios();
```

When a row is read, a factory decides which concrete class to build:

```cpp
std::unique_ptr<Usuario> BaseDatosSQL::crearUsuarioDesdeFila(sqlite3_stmt* stmt) {
    // read nombre, usuario, contrasena and rol
    if (rol == "alumno")  return std::make_unique<Alumno>(...);
    if (rol == "maestro") return std::make_unique<Maestro>(...);
    if (rol == "admin")   return std::make_unique<Administrador>(...);
    return nullptr;
}
```

After that, the server only knows that it has a `Usuario`:

```cpp
for (const auto& u : lista) {
    json += u->obtenerMenu();   // virtual dispatch
}
```

There is no `if (rol == ...)` in the menu endpoint. The object itself knows what menu to return.

### Why `unique_ptr`?

- `std::vector<Usuario>` would be impossible now because `Usuario` is abstract.
- A `std::vector<Usuario>` of a non-abstract base would **slice** the objects and lose the derived behavior.
- `std::unique_ptr<Usuario>` keeps the real type, avoids manual `new`/`delete` and frees each object automatically.
- The virtual destructor guarantees that deleting through a `Usuario*` also destroys the derived part correctly.

---

## API

All Activity 34 endpoints keep working:

| Method | Route | Description |
|--------|-------|-------------|
| `GET` | `/api/usuarios` | List all users (never passwords) |
| `POST` | `/api/usuarios` | Create a user |
| `PUT` | `/api/usuarios/{usuario}` | Update a user |
| `DELETE` | `/api/usuarios/{usuario}` | Delete a user |
| `GET` | `/api/menus` | Menu for every user, using polymorphism |

### `GET /api/menus`

```json
[
  {
    "usuario": "ana",
    "menu": "[Menú Alumno]\n  1. Ver calificaciones\n  2. Ver materias\n  3. Ver horario"
  },
  {
    "usuario": "luis",
    "menu": "[Menú Maestro]\n  1. Ver mis materias\n  2. Registrar calificaciones\n  3. Ver lista de alumnos"
  },
  {
    "usuario": "marta",
    "menu": "[Menú Administrador]\n  1. Gestionar usuarios\n  2. Ver reportes\n  3. Configuración del sistema"
  }
]
```

The real response is valid JSON: newlines appear as `\n` and quotes or backslashes are escaped.

Creating a user with a valid `rol` (`alumno`, `maestro` or `admin`) is enough. The type is chosen automatically when the user is read from SQLite again. Updating a user with a different role also changes the concrete type on the next read, so the menu updates immediately.

---

## Database Note

The `usuarios` table still stores only the common fields:

```sql
CREATE TABLE usuarios (
    usuario    TEXT PRIMARY KEY,
    nombre     TEXT NOT NULL,
    contrasena TEXT NOT NULL,
    rol        TEXT NOT NULL
);
```

The specific fields (`matricula`, `carrera`, `especialidad`, `numeroEmpleado`, `departamento`) exist in the derived classes, but this activity does not add new columns. The factory creates them with empty values. This keeps the database and the frontend unchanged while still demonstrating a complete polymorphic hierarchy. A later activity can extend the schema if it needs to persist those fields.

---

## How to Run

Compile with SQLite:

```bash
g++ -std=c++17 servidor.cpp -o servidor -lsqlite3
```

Run it from this activity folder:

```bash
./servidor
```

Then open:

```text
http://localhost:8080
```

The database is created automatically at `data/sistema.db`. The interface keeps working exactly as in Activity 34; the new behavior can be checked from the API.

---

## Quick Test

Create one user of each type:

```bash
curl -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Ana Lopez","usuario":"ana","contrasena":"1234","rol":"alumno"}'

curl -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Luis Perez","usuario":"luis","contrasena":"1234","rol":"maestro"}'

curl -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Marta Ruiz","usuario":"marta","contrasena":"1234","rol":"admin"}'
```

Ask for the menus:

```bash
curl http://localhost:8080/api/menus
```

Change Ana from student to teacher while keeping her password:

```bash
curl -X PUT http://localhost:8080/api/usuarios/ana \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Ana Lopez","contrasena":"","rol":"maestro"}'
```

The next `GET /api/menus` shows the teacher menu for Ana.

---

## What Changed in This Activity

- `Usuario` is now an abstract base class with a pure virtual `obtenerMenu()` and a virtual destructor.
- `Alumno`, `Maestro` and `Administrador` inherit from `Usuario`, add their own fields and override the menu.
- `BaseDatosSQL` returns `std::unique_ptr<Usuario>` and `std::vector<std::unique_ptr<Usuario>>`.
- A factory rebuilds the correct derived type from the `rol` column.
- `GET /api/menus` uses virtual dispatch and has no role comparisons.
- The frontend, the database schema and the existing CRUD behavior are unchanged.
