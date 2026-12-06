# School System — Activity 35

Activity 35 is about **composition**. The classes already work together, but this activity formalizes and documents the relationship between them. There are no functional changes: the website, the API and the SQLite database behave exactly as they did in Activity 34.

The goal is to answer one design question clearly: **why is `Servidor` composed with `BaseDatosSQL` instead of inheriting from it?**

---

## Project Structure

```text
ACTIVIDAD 35/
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
├── servidor.cpp         # Servidor + BaseDatosSQL + Usuario
└── README.md
```

---

## Architecture

The project follows the **Single Responsibility Principle (SRP)**. Each class has one reason to change:

| Class | Responsibility | What it must not do |
|-------|----------------|---------------------|
| `Servidor` | Accept connections, process HTTP and send responses | Execute SQL or know the database schema |
| `BaseDatosSQL` | Persist users in SQLite | Build HTTP responses or know about sockets |
| `Usuario` | Represent a user in memory | Read files, execute SQL or handle HTTP |

### Class relationships

```text
┌──────────────────────────┐
│         Servidor         │
│──────────────────────────│
│ - puerto                 │
│ - socketServidor         │
│ - carpetaPublic          │
│ - baseDatos: BaseDatosSQL│  ◆ composition
│──────────────────────────│
│ + iniciar()              │
│ - manejarAPI()           │
│ - servirArchivo()        │
└────────────┬─────────────┘
             │ has-a
             ▼
┌──────────────────────────┐
│       BaseDatosSQL       │
│──────────────────────────│
│ - db: sqlite3*           │
│ - rutaArchivo            │
│ - conectada              │
│──────────────────────────│
│ + conectar()             │
│ + desconectar()          │
│ + guardarUsuario()       │
│ + listarUsuarios()       │
└────────────┬─────────────┘
             │ uses
             ▼
┌──────────────────────────┐
│         Usuario          │
│──────────────────────────│
│ - nombre                 │
│ - usuario                │
│ - contrasena             │
│ - rol                    │
│──────────────────────────│
│ + getters / setters      │
│ + esValido()             │
│ + aJSON()                │
└──────────────────────────┘
```

- The filled diamond would mark the composition between `Servidor` and `BaseDatosSQL`.
- The arrows from `BaseDatosSQL` to `Usuario` represent **use**, not ownership. The database receives and returns `Usuario` objects, but does not keep a collection of them as an attribute.
- `Servidor` also uses `Usuario` temporarily while handling a request. That is a dependency, not composition.

---

## Composition in the Code

`Servidor` declares a `BaseDatosSQL` attribute by value:

```cpp
class Servidor {
private:
    BaseDatosSQL baseDatos;   // composition: the server has a database
    // ...
};
```

The database is created with the server and destroyed with it:

```cpp
Servidor::Servidor(int puerto, std::string carpetaPublic, std::string rutaBD)
    : puerto(puerto), socketServidor(INVALID_SOCKET),
      carpetaPublic(std::move(carpetaPublic)), baseDatos(rutaBD),
      redIniciada(false) {}
```

This is **strong composition**:

1. `baseDatos` is a value attribute, not a pointer to an object created elsewhere.
2. Its lifetime is tied to the `Servidor`.
3. When the server is destroyed, `BaseDatosSQL` is destroyed and its destructor closes the SQLite connection.
4. There is no manual `new` or `delete`.

---

## Why Composition and Not Inheritance?

### Is a server a database?

No. A server accepts HTTP connections and serves responses; a database stores and retrieves data. They are different responsibilities.

If the design used inheritance:

```cpp
class Servidor : public BaseDatosSQL { /* ... */ };
```

then the server would inherit `conectar()`, `guardarUsuario()`, `listarUsuarios()` and every other database operation. Those are not behaviors of a server. The class would expose a confusing public interface and would mix HTTP with SQL.

### Does a server have a database?

Yes. The server needs persistence to store users, and it delegates every database operation to its `BaseDatosSQL` object.

That is exactly the "has-a" relationship that composition models.

### What happens if the database engine changes?

With composition, only `BaseDatosSQL` needs to change. `Servidor` keeps calling the same public methods (`guardarUsuario`, `listarUsuarios`, etc.) and remains an HTTP server.

With inheritance, changing the database would ripple through the server hierarchy, because the server would be coupled to the database implementation.

### Summary

| Question | Answer | Consequence |
|----------|--------|-------------|
| Is `Servidor` a `BaseDatosSQL`? | No | Inheritance would be wrong |
| Does `Servidor` have a `BaseDatosSQL`? | Yes | Composition is correct |
| Does `BaseDatosSQL` know about `Servidor`? | No | No circular dependency |
| Does `Servidor` execute SQL directly? | No | It delegates to the database |
| Does `BaseDatosSQL` build HTTP responses? | No | It only persists data |

---

## Delegation, Lifecycle and Encapsulation

### Delegation

The server does not reimplement persistence. It delegates:

```cpp
if (baseDatos.existeUsuario(u.getUsuario())) {
    return construirRespuesta(409, "application/json; charset=utf-8",
                              "{\"error\":\"El usuario ya existe\"}");
}

if (!baseDatos.guardarUsuario(u)) {
    return construirRespuesta(500, "application/json; charset=utf-8",
                              "{\"error\":\"Error al guardar\"}");
}
```

`Servidor` decides **what** to do and which HTTP status to return. `BaseDatosSQL` decides **how** to talk to SQLite.

### Lifecycle

- The `Servidor` constructor initializes `baseDatos` with the database path.
- `Servidor::iniciar()` calls `baseDatos.conectar()`.
- `BaseDatosSQL::~BaseDatosSQL()` calls `desconectar()` and closes the connection.
- The connection lives for the whole life of the server, not per request.

### Encapsulation

| Class | Private state | Public interface |
|-------|---------------|------------------|
| `Servidor` | Socket, port, public folder, database object, helper methods | Constructor, destructor, `iniciar()` |
| `BaseDatosSQL` | `sqlite3*`, file path, connection state | `conectar`, `desconectar`, CRUD methods |
| `Usuario` | Name, username, password, role | Getters, setters, `esValido`, `aJSON` |

No class reaches into another class's private state. `Servidor` uses only the public methods of `BaseDatosSQL`, and `BaseDatosSQL` uses only the public methods of `Usuario`.

---

## What Changed in This Activity

Only documentation and comments were added:

- A comment block above `class Servidor` explains the composition and why inheritance is not used.
- A comment on the `baseDatos` attribute marks it as the composition relationship.
- This README documents the architecture, the UML-style diagram and the design analysis.

The API, the database schema, the frontend and the behavior are unchanged.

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

The database is created automatically at `data/sistema.db`. Users can be created, listed, edited and deleted from the page, exactly as in Activity 34.

---

## Notes

- In this single-file layout, `<sqlite3.h>` is included at the top because `BaseDatosSQL` lives in the same file. The `Servidor` class itself never uses SQLite types or functions.
- `Usuario` is a pure data class. It has no file, HTTP or SQL logic.
- The composition is by value, which is the simplest and safest option while polymorphism is not needed.
- The database file is local and is not committed to the repository. `data/.gitkeep` keeps the folder in Git.
