# School System — Activity 41

Activity 41 adds a **file repository** to the school system. Users can upload documents, see the files that are available and download them. The files are stored outside `public/`, so they are never served as ordinary static content.

The page includes:

- The current session and a logout button.
- An upload form for administrators and teachers.
- A table with the file name, size, date and a download link.
- Success and error messages for the upload process.

---

## Project Structure

```text
ACTIVIDAD 41/
├── public/
│   ├── archivos.html     # File management page
│   ├── js/
│   │   └── archivos.js   # Session check, upload, list and download links
│   ├── admin.html        # Administration panel, now links to Archivos
│   ├── index.html        # Main page, now links to Archivos
│   ├── login.html        # Login form
│   ├── registro.html     # Alternative registration page
│   ├── styles.css        # Shared styles, including the file page
│   ├── app.js            # Login, session and role-aware main page
│   ├── css/
│   │   └── admin.css     # Administration panel styles
│   ├── js/
│   │   └── admin.js      # Administration panel logic
│   └── img/
│       └── logo.png      # School logo
├── data/
│   ├── .gitkeep          # Keeps the folder in the repository
│   └── uploads/
│       ├── .gitkeep      # Keeps the upload folder in the repository
│       └── index.txt     # Created at runtime; not committed
├── servidor.cpp          # Server, file repository and multipart parser
└── README.md
```

The uploaded files and `data/uploads/index.txt` are runtime data. Only the `.gitkeep` files are committed.

---

## Storage Model

Uploaded files live in `data/uploads/`. The folder is not inside `public/`, so a client cannot fetch a file by guessing its disk path.

Every upload receives two names:

| Name | Example | Purpose |
|------|---------|---------|
| Original name | `Tarea 1.pdf` | Shown in the list and used in `Content-Disposition` |
| Disk name | `1682345678_1_Tarea_1.pdf` | Unique file name inside `data/uploads/` |

The disk name combines a timestamp, the record ID and a sanitized version of the original name. This prevents collisions and keeps the file readable.

### Sanitizing the name

`sanitizarNombreArchivo` replaces path separators and other dangerous characters (`/`, `\`, `:`, `*`, `?`, `"`, `<`, `>`, `|`), spaces and control characters with `_`. It also removes leading dots, limits the result to 100 characters and falls back to `archivo` when nothing remains.

The original name is still useful for the user, so it is kept in the index. Characters that would break the text index (`|`, line breaks) are replaced before writing it.

### The index

`data/uploads/index.txt` contains one line per file:

```text
id|nombreOriginal|nombreDisco|mime|tamano|fecha|usuario
```

Example:

```text
1|Tarea 1.pdf|1682345678_1_Tarea_1.pdf|application/pdf|12345|2025-01-15|ana
2|foto.png|1682345700_2_foto.png|image/png|54321|2025-01-16|luis
```

`RepositorioArchivos` reads the index at startup to calculate the next ID, so the numbering continues after a restart. The list and the search by ID also use the index; the upload folder itself only stores the bytes.

Files are written and read in **binary mode** (`std::ios::binary`), which preserves images, PDFs and any other non-text content.

The MIME type is derived from the file extension with the existing `obtenerMIME` helper. The `Content-Type` sent by the browser is not trusted.

---

## Routes

| Route | Method | Access | Purpose |
|-------|--------|--------|---------|
| `/archivos.html` | GET | Static page | File management page |
| `/api/archivos` | GET | Any valid session | List the files in the index |
| `/api/subir` | POST | Admin and teacher | Upload a file with `multipart/form-data` |
| `/archivo/{id}` | GET | Public in this activity | Download a file by its record ID |

The upload and listing APIs follow the permission matrix from Activity 39. A request whose route and method are not explicitly allowed is denied by default.

The download route is kept public, as suggested by the activity statement. The listing still requires a session, so the IDs are not exposed to anonymous visitors through the API. A future activity could make downloads private as well.

### Listing files

```http
GET /api/archivos
```

The response is a JSON array:

```json
[
  {
    "id": 1,
    "nombre": "Tarea 1.pdf",
    "tamano": 12345,
    "fecha": "2025-01-15",
    "mime": "application/pdf",
    "usuario": "ana"
  }
]
```

The response includes the original name, size in bytes, date, MIME type and the user who uploaded the file. The frontend uses `textContent` when rendering the names, so a file called `<script>alert(1)</script>.txt` is displayed as text and is not executed.

### Uploading a file

```http
POST /api/subir
Content-Type: multipart/form-data; boundary=...
```

The browser sends the file through `FormData`; it must not set `Content-Type` manually, because the browser adds the boundary.

The server:

1. Rejects requests that are not `multipart/form-data` with `415`.
2. Reads the boundary from the header.
3. Parses the parts and finds the one with a `filename`.
4. Rejects an empty or missing file part with `400`.
5. Applies the 10 MB limit; a larger body returns `413 Payload Too Large`.
6. Sanitizes the original name and generates the disk name.
7. Writes the bytes in binary mode.
8. Appends a line to `index.txt`.
9. Responds with `201 Created` and the new record.

Example response:

```json
{
  "id": 3,
  "nombre": "documento.pdf",
  "tamano": 204800,
  "mime": "application/pdf",
  "fecha": "2025-01-15"
}
```

### Downloading a file

```http
GET /archivo/{id}
```

The ID must be a complete number. Invalid values return `400` and a missing record returns `404`. Before reading the file, the server checks that it exists and is a regular file.

A successful response includes:

```text
Content-Type: application/pdf
Content-Length: 204800
Content-Disposition: attachment; filename="documento.pdf"
Connection: close
```

`Content-Disposition: attachment` asks the browser to download the file instead of opening it. The body is sent as raw bytes, so null bytes and other binary data are preserved.

### Status codes

| Code | Meaning |
|------|---------|
| `201` | File uploaded |
| `400` | Invalid multipart data, empty file or invalid ID |
| `401` | No valid session |
| `403` | Valid session without permission to upload |
| `404` | File not found |
| `413` | File larger than 10 MB |
| `415` | Request is not `multipart/form-data` |
| `500` | The file could not be saved |

---

## The File Page

`archivos.html` follows the same visual style as the rest of the system. It adds a navigation link back to the main page and, for administrators, to the administration panel.

- The header shows the current user and a logout button.
- The upload section is visible only for `admin` and `maestro`; students can still see and download the available files.
- The table shows the original name, a readable size (B, KB or MB), the date and a **Descargar** link.
- The **Actualizar** button reloads the list without leaving the page.
- The status line shows how many files are available, for example `3 archivo(s)`.
- Upload messages use the shared success and error styles. The text is written with `textContent`.

`archivos.js` checks `/api/perfil` when the page loads. If the session is missing or has expired, it clears the local session data and redirects to `/login.html`. The same check runs before the list and upload requests.

After a successful upload, the input is cleared and the table is refreshed. The download links point to `/archivo/{id}` and also carry the `download` attribute as a second hint for the browser.

Logout calls `POST /api/logout`, clears `sessionStorage` and returns to the login page.

---

## Testing with curl

Compile and start the server from the activity folder:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic servidor.cpp -o servidor -lsqlite3
mkdir -p data/uploads
./servidor
```

Log in as the default administrator:

```bash
curl -c admin.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"admin","contrasena":"admin123"}'
```

Create a student to test permissions:

```bash
curl -b admin.txt -X POST http://localhost:8080/api/usuarios \
  -H "Content-Type: application/json" \
  -d '{"nombre":"Ana Lopez","usuario":"ana","contrasena":"ana123","rol":"alumno"}'
```

Upload a text file:

```bash
printf 'hola desde actividad 41\n' > /tmp/act41.txt
curl -b admin.txt -F "archivo=@/tmp/act41.txt" \
  http://localhost:8080/api/subir
```

Upload an image and a PDF:

```bash
curl -b admin.txt -F "archivo=@logo.png" \
  http://localhost:8080/api/subir

curl -b admin.txt -F "archivo=@documento.pdf" \
  http://localhost:8080/api/subir
```

List and download:

```bash
curl -b admin.txt http://localhost:8080/api/archivos

curl -s -D headers.txt -o descargado.pdf \
  http://localhost:8080/archivo/3

cmp documento.pdf descargado.pdf && echo "identical"
```

Check the security rules:

```bash
# Path traversal in the name: the file is stored sanitized
curl -b admin.txt -F "archivo=@/tmp/act41.txt;filename=../hack.txt" \
  http://localhost:8080/api/subir

# More than 10 MB: 413
dd if=/dev/zero of=/tmp/big.bin bs=1m count=11
curl -b admin.txt -F "archivo=@/tmp/big.bin" \
  http://localhost:8080/api/subir

# No session: 401
curl -F "archivo=@/tmp/act41.txt" \
  http://localhost:8080/api/subir

# Student: 403
curl -c ana.txt -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"usuario":"ana","contrasena":"ana123"}'

curl -b ana.txt -F "archivo=@/tmp/act41.txt" \
  http://localhost:8080/api/subir

# Student can still list and download
curl -b ana.txt http://localhost:8080/api/archivos

# Missing file: 404
curl -i http://localhost:8080/archivo/999
```

Restart the server and request the list again. The index is read at startup, so the files and their IDs remain available.

Remove the generated database, `index.txt` and uploaded test files when finished. Keep the two `.gitkeep` files.

---

## What Changed in This Activity

- Added `public/archivos.html` and `public/js/archivos.js`.
- Added the file page styles to `public/styles.css`.
- Added a link to **Archivos** on the main page and in the administration panel.
- Replaced the administration panel's Archivos placeholder with a real link.
- Added `RepositorioArchivos`, `InfoArchivo`, the index reader and binary file operations.
- Added the simplified `multipart/form-data` parser and the boundary/filename helpers.
- Added `GET /api/archivos`, `POST /api/subir` and `GET /archivo/{id}`.
- Added the 10 MB limit and the `413` status.
- Added name sanitization, unique disk names and `Content-Disposition: attachment`.
- Added role rules: all authenticated users can list files; only administrators and teachers can upload.
- Kept the previous sessions, roles and administration panel intact.
