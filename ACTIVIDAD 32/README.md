# School System — Activity 32

Activity 32 keeps the same school website and the same functionality from Activity 31, but reorganizes the C++ server into clear, independent sections. The goal is to make `servidor.cpp` easier to read, maintain and extend without changing how the application behaves.

The student CRUD still works exactly as before: the browser sends requests, the server validates the data, updates the in-memory list and saves every change to `data/usuarios.txt`.

---

## Project Structure

```text
ACTIVIDAD 32/
├── public/
│   ├── index.html       # Main page: student form, dynamic table and summary cards
│   ├── registro.html    # Alternative registration page
│   ├── styles.css       # Global styles, layout and responsive design
│   ├── app.js           # DOM logic, fetch requests and CRUD interactions
│   └── img/
│       └── logo.png     # School logo
├── data/
│   └── usuarios.txt     # Persistence file (nombre|edad|matricula)
├── servidor.cpp         # Native HTTP server in C++, now organized by layers
└── README.md
```

---

## What Changed in Activity 32

The server used to be one long block of code. It is now divided into sections, each with a single responsibility:

| Section | Responsibility | Main functions |
|---------|----------------|----------------|
| Network | Create the server socket, accept connections and send bytes | `crearSocketServidor`, `leerPeticionCompleta`, `enviarRespuesta` |
| HTTP | Read the request and build the response | `extraerMetodo`, `extraerRuta`, `extraerCuerpo`, `normalizarRuta`, `obtenerMIME`, `construirRespuesta` |
| Application | Decide what to do for each route | `manejarAPI`, `servirArchivo` |
| Data | Read and write the persistence file | `leerArchivo`, `guardarArchivo`, `cargarAlumnos`, `guardarAlumnos`, `buscarPorMatricula` |
| Helpers | JSON handling and small utilities | `escapingJSON`, `alumnosAJSON`, `extraerValorJSON`, `parsearAlumno`, `obtenerHoraActual` |
| Main | Connect all the pieces and run the server loop | `main` |

### Main improvements

- **Function prototypes at the top.** Every function is declared before it is used, so the file is easy to navigate.
- **A short `main`.** `main` now only initializes the platform, loads the data, creates the server and runs the accept loop. It stays under 50 lines.
- **File checks with `std::filesystem`.** Static files are served only when they really exist and are regular files.
- **`SO_REUSEADDR`.** The server can restart immediately after being stopped without waiting for the port to be released.
- **C++17.** The project is compiled with `-std=c++17`, which enables the filesystem library used by the new code.
- **Same behavior.** Routes, JSON responses, status codes, validation rules and the persistence format are unchanged.

---

## Everything from Activity 31 Still Works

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

The frontend keeps the same student table, form, edit mode, delete confirmation and summary cards.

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

Register, edit and delete students directly from the page. Every action is saved to `data/usuarios.txt`, so the information is still there after restarting the server.

---

## Notes

- The data file uses the `nombre|edad|matricula` format.
- The `matricula` is the unique identifier for each student.
- Requests that try to leave the public folder (for example, paths containing `..`) are rejected with `400 Bad Request`.
- If writing to `data/usuarios.txt` fails, the change is undone in memory and the API returns `500 Internal Server Error`.
