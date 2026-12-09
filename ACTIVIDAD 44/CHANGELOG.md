# Changelog

All notable changes to Sistema Escolar are documented in this file.

The project was developed as a sequence of academic activities. Dates use the
`YYYY-MM-DD` format.

## [1.0.0] - 2026-12-09

### Added

- Complete project README with installation, execution, structure, usage, API, data format, and error reference.
- Screenshots for the login page, administration panel, and file management page.
- Architecture document with request flow, authorization rules, persistence notes, and limitations.
- Doxygen-style comments for the main classes and functions.
- This changelog.
- Git Flow branch layout with `develop` and a `feature/*` branch.
- Root and activity-level `.gitignore` files for build artifacts and runtime data.

### Changed

- Project documentation now reflects the layered structure introduced in the previous release.
- Page footers identify Activity 44.
- Integrated the final changes through pull requests and released the project as `v1.0.0`.

## [0.9.0] - 2026-12-09

### Changed

- Split the monolithic `servidor.cpp` into `src/` and `include/` modules.
- Moved HTTP parsing and response building into `HTTP`.
- Moved route permissions into `Router`.
- Moved session storage into `Sesiones`.
- Moved user and database code into `Usuario` and `BaseDatosSQL`.
- Moved file storage and multipart parsing into `RepositorioArchivos` and `Multipart`.
- Moved API handlers and downloads into `Aplicacion`.
- Replaced the manual compilation command with a `Makefile`.
- Reduced `main.cpp` to server construction and startup.

### Fixed

- Added the missing `413 Payload Too Large` reason phrase to HTTP responses.

## [0.8.0] - 2026-12-09

### Added

- File upload endpoint for administrators and teachers.
- File listing endpoint for authenticated users.
- Public file download route by numeric ID.
- Multipart form-data parsing.
- File storage under `data/uploads/` with a metadata index.
- File upload interface and navigation links.
- File size limit of 10 MB.
- Sanitization of uploaded filenames and path traversal protection.

## [0.7.0] - 2026-12-09

### Added

- Administration panel with user listing, search, creation, editing, and deletion.
- Role selection and role changes through the API and interface.
- Self-protection rules for deleting an administrator account or changing their own role.
- Server-side protection for `/admin.html`.
- Role-aware interface and navigation.

## [0.6.0] - 2026-12-05

### Added

- Login endpoint with username and password validation.
- In-memory sessions with random identifiers.
- HttpOnly `sessionId` cookie with one-hour expiration.
- Logout endpoint.
- Profile endpoint for the current session.
- Authentication checks on protected API routes.

## [0.5.0] - 2026-12-05

### Added

- User hierarchy with an abstract `Usuario` base class.
- `Alumno`, `Maestro`, and `Administrador` derived classes.
- SQLite persistence for users.
- Automatic creation of the users table and default administrator.
- Menu endpoint for role-specific menus.

### Changed

- Replaced the previous text-file user storage with SQLite.

## [0.1.0] - 2026-12-05

### Added

- Initial C++ HTTP server based on TCP sockets.
- Static file serving.
- Student CRUD endpoints.
- Modularisation of the server into separate source files.
- Encapsulation of the server in a class.
- Basic frontend pages for the main view and user management.
