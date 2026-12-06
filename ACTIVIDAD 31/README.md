# 🏫 School System — Activity 31

Welcome to **Activity 31** of the School System project! This activity takes the website one step further by adding a **complete CRUD** (Create, Read, Update, Delete) for students, backed by a native C++ web server and a clean, interactive interface built with HTML, CSS and JavaScript. 🚀

Every change is saved to `data/usuarios.txt`, so the information survives even after the server is restarted.

---

## 📂 Project Structure

```text
ACTIVIDAD 31/
├── public/
│   ├── index.html       # Main page: student form, dynamic table and summary cards
│   ├── registro.html    # Alternative registration page
│   ├── styles.css       # Global styles, layout and responsive design
│   ├── app.js           # DOM logic, fetch requests and CRUD interactions
│   └── img/
│       └── logo.png     # School logo
├── data/
│   └── usuarios.txt     # Persistence file (nombre|edad|matricula)
├── servidor.cpp         # Native HTTP server in C++ with REST endpoints
└── README.md
```

---

## ✨ What's New in Activity 31

The student section is now a full CRUD:

| Operation | HTTP Method | Route                          | Result                          |
|-----------|-------------|--------------------------------|----------------------------------|
| Create    | POST        | `/api/alumnos`                 | `201 Created` + created student  |
| Read      | GET         | `/api/alumnos`                 | `200 OK` + list of students      |
| Update    | PUT         | `/api/alumnos/{matricula}`     | `200 OK` + updated student       |
| Delete    | DELETE      | `/api/alumnos/{matricula}`     | `200 OK` + confirmation          |

The **matrícula** is used as the unique identifier, so every student can be edited or removed safely.

### 🖥️ Backend (servidor.cpp)

- **Full CRUD endpoints** for `/api/alumnos`.
- **Validation** of name, age and matrícula before saving.
- **Duplicate matrícula detection** (`409 Conflict`).
- **Missing student detection** for updates and deletions (`404 Not Found`).
- **File persistence**: after every POST, PUT or DELETE, `usuarios.txt` is rewritten to match the in-memory data.
- **Safe rollback**: if writing to the file fails, the change is undone in memory.
- **JSON responses** for every CRUD operation.
- Previous API demos remain available: `/api/hola`, `/api/hora`, `/api/version` and `/api/status`.

### 🎨 Frontend (index.html, app.js, styles.css)

- **Student table** with four columns: Matrícula, Nombre, Edad and Acciones.
- **Register** new students through the form.
- **Edit** any student: the form is pre-filled with their data and the button changes to “Guardar cambios”.
- **Delete** students with a confirmation message.
- **Automatic refresh** of the table and summary cards after every operation.
- **Empty state** message when there are no students yet.
- **Responsive design** with CSS Grid and Flexbox.
- The POO classes (`Persona`, `Alumno`, `Maestro`, `Administrador`) and the summary cards from previous activities are still part of the project.

---

## 🚀 How to Run

### Requirements

- A C++ compiler (g++, clang or Visual Studio) with C++17 support.
- A modern web browser.

### Step 1 — Make sure the data folder exists

The repository already includes it, but if it is missing:

```bash
mkdir data
```

### Step 2 — Compile the server

On Linux / macOS:

```bash
g++ servidor.cpp -o servidor
```

On Windows (MinGW):

```bash
g++ servidor.cpp -o servidor.exe -lws2_32
```

### Step 3 — Start the server

```bash
./servidor
```

You should see something like:

```text
[DATA] 2 alumnos cargados.
Servidor escuchando en http://localhost:8080
```

### Step 4 — Open the website

Go to:

```text
http://localhost:8080
```

Register, edit and delete students directly from the page. Every action is reflected in `data/usuarios.txt`. ✅
