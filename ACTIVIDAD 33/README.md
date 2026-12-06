# School System — Activity 33

Activity 33 turns the server into a real C++ class. Instead of a collection of global functions and global data, the whole application now lives inside a `Servidor` object that owns its socket, its student list and all the logic needed to answer requests.

The website works exactly as it did in Activity 32. The difference is how the server is built internally: cleaner, safer and much easier to extend.

---

## Project Structure

```text
ACTIVIDAD 33/
├── public/
│   ├── index.html       # Main page: student form, dynamic table and summary cards
│   ├── registro.html    # Alternative registration page
│   ├── styles.css       # Global styles, layout and responsive design
│   ├── app.js           # DOM logic, fetch requests and CRUD interactions
│   └── img/
│       └── logo.png     # School logo
├── data/
│   └── usuarios.txt     # Persistence file (nombre|edad|matricula)
├── servidor.cpp         # Class-based HTTP server in C++
└── README.md
```

---

## What Changed in Activity 33

### The `Servidor` class

The server is now defined as a class with a small public interface:

| Member | Type | Purpose |
|--------|------|---------|
| `Servidor(int puerto)` | Constructor | Stores the port and starts the object in a clean state |
| `iniciar()` | Public method | Initializes the network, loads the data, creates the socket and runs the server loop |
| `~Servidor()` | Destructor | Closes the socket and releases the network resources |
| `puerto` | Private attribute | Port number used by the server |
| `socketServidor` | Private attribute | Listening socket |
| `alumnos` | Private attribute | In-memory list of students |
| `redIniciada` | Private attribute | Tracks whether the network library was initialized |

Everything else stays private: creating the socket, accepting clients, reading requests, parsing JSON, serving files, saving data and all HTTP helpers.

### A very small `main`

The entry point now only creates the object and starts it:

```cpp
int main() {
    Servidor servidor(PUERTO);
    servidor.iniciar();
    return 0;
}
```

That is the whole program from the outside. The details are hidden inside the class.

### Better object lifecycle

- The **constructor** prepares the object and leaves it in a valid state.
- The **destructor** closes the listening socket and calls `WSACleanup()` on Windows.
- The **network initialization** happens in `iniciar()`, so errors can be handled before the server starts listening.
- The student list is no longer global. It belongs to the server instance.

### Why this design is better

- **Encapsulation:** external code cannot accidentally modify the socket or the student list.
- **Organization:** each private method has one clear responsibility.
- **Scalability:** adding users, sessions, roles or file uploads in the next activities is easier when the server has a proper class structure.
- **No global state:** the application is easier to test and reason about.

---

## Everything from Activity 32 Still Works

| Operation | HTTP Method | Route                      | Result                          |
|-----------|-------------|----------------------------|----------------------------------|
| Create    | POST        | `/api/alumnos`             | `201 Created` + created student  |
| Read      | GET         | `/api/alumnos`             | `200 OK` + list of students      |
| Update    | PUT         | `/api/alumnos/{matricula}` | `200 OK` + updated student       |
| Delete    | DELETE      | `/api/alumnos/{matricula}` | `200 OK` + confirmation          |

The demo endpoints are also still available:

- `GET /api/hola`
- `GET /api/hora`
- `GET /api/version`
- `GET /api/status`

The frontend keeps the same student table, form, edit mode, delete confirmation and summary cards. Every change is still saved to `data/usuarios.txt`.

---

## How to Run

### Requirements

- A C++17 compiler (g++, clang or Visual Studio).
- A modern web browser.

### Step 1 — Compile the server

On Linux / macOS:

```bash
g++ -std=c++17 servidor.cpp -o servidor
```

On Windows (MinGW):

```bash
g++ -std=c++17 servidor.cpp -o servidor.exe -lws2_32
```

### Step 2 — Start the server

Run it from the activity folder, because the server uses relative paths for `public/` and `data/`:

```bash
./servidor
```

You should see something like:

```text
[DATA] 2 alumnos cargados.
Servidor escuchando en http://localhost:8080
```

### Step 3 — Open the website

Go to:

```text
http://localhost:8080
```

Register, edit and delete students directly from the page. The behavior is the same as in the previous activity; only the internal organization of the server changed.

---

## Notes

- The data file uses the `nombre|edad|matricula` format.
- The `matricula` is the unique identifier for each student.
- Requests that try to leave the public folder (for example, paths containing `..`) are rejected with `400 Bad Request`.
- If writing to `data/usuarios.txt` fails, the change is undone in memory and the API returns `500 Internal Server Error`.
