#include "BaseDatosSQL.h"

#include <iostream>
#include <memory>
#include <string>
#include <vector>

bool BaseDatosSQL::conectar() {
    if (conectada) return true;

    int rc = sqlite3_open(rutaArchivo.c_str(), &db);
    if (rc != SQLITE_OK) {
        std::cerr << "[DB] Error al abrir " << rutaArchivo << ": "
                  << (db ? sqlite3_errmsg(db) : "no se pudo abrir") << "\n";
        if (db) {
            sqlite3_close(db);
            db = nullptr;
        }
        return false;
    }
    conectada = true;

    const char* sql =
        "CREATE TABLE IF NOT EXISTS usuarios ("
        " usuario TEXT PRIMARY KEY,"
        " nombre TEXT NOT NULL,"
        " contrasena TEXT NOT NULL,"
        " rol TEXT NOT NULL)";

    char* error = nullptr;
    rc = sqlite3_exec(db, sql, nullptr, nullptr, &error);
    if (rc != SQLITE_OK) {
        std::cerr << "[DB] Error al crear la tabla: "
                  << (error ? error : "error desconocido") << "\n";
        sqlite3_free(error);
        desconectar();
        return false;
    }

    std::cout << "[DB] Base de datos lista: " << rutaArchivo << "\n";
    return true;
}

void BaseDatosSQL::desconectar() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
    }
    conectada = false;
}

bool BaseDatosSQL::guardarUsuario(const Usuario& u) {
    if (!conectada) return false;

    const char* sql =
        "INSERT INTO usuarios (usuario, nombre, contrasena, rol) VALUES (?, ?, ?, ?)";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (INSERT): " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    // SQLITE_TRANSIENT makes SQLite copy each string now because the
    // referenced Usuario fields may disappear before the statement is reset.
    sqlite3_bind_text(stmt, 1, u.getUsuario().c_str(),    -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, u.getNombre().c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, u.getContrasena().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, u.getRol().c_str(),        -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        std::cerr << "[DB] Error al insertar: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    return true;
}

bool BaseDatosSQL::actualizarUsuario(const Usuario& u) {
    if (!conectada) return false;

    const char* sql =
        "UPDATE usuarios SET nombre = ?, contrasena = ?, rol = ? WHERE usuario = ?";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (UPDATE): " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, u.getNombre().c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, u.getContrasena().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, u.getRol().c_str(),        -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, u.getUsuario().c_str(),    -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        std::cerr << "[DB] Error al actualizar: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    return true;
}

bool BaseDatosSQL::eliminarUsuario(const std::string& usuario) {
    if (!conectada) return false;

    const char* sql = "DELETE FROM usuarios WHERE usuario = ?";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (DELETE): " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        std::cerr << "[DB] Error al eliminar: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    return sqlite3_changes(db) > 0;
}

std::unique_ptr<Usuario> BaseDatosSQL::crearUsuarioDesdeFila(sqlite3_stmt* stmt) {
    std::string nombre = textoColumna(stmt, 0);
    std::string usuario = textoColumna(stmt, 1);
    std::string contrasena = textoColumna(stmt, 2);
    std::string rol = textoColumna(stmt, 3);

    if (rol == "alumno") {
        return std::make_unique<Alumno>(nombre, usuario, contrasena, "", "");
    }
    if (rol == "maestro") {
        return std::make_unique<Maestro>(nombre, usuario, contrasena, "", "");
    }
    if (rol == "admin") {
        return std::make_unique<Administrador>(nombre, usuario, contrasena, "");
    }

    return nullptr;
}

std::unique_ptr<Usuario> BaseDatosSQL::buscarUsuario(const std::string& usuario) {
    if (!conectada) return nullptr;

    const char* sql =
        "SELECT nombre, usuario, contrasena, rol FROM usuarios WHERE usuario = ?";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (SELECT): " << sqlite3_errmsg(db) << "\n";
        return nullptr;
    }

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);

    std::unique_ptr<Usuario> resultado;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        resultado = crearUsuarioDesdeFila(stmt);
    }

    sqlite3_finalize(stmt);
    return resultado;
}

std::vector<std::unique_ptr<Usuario>> BaseDatosSQL::listarUsuarios() {
    std::vector<std::unique_ptr<Usuario>> lista;
    if (!conectada) return lista;

    const char* sql = "SELECT nombre, usuario, contrasena, rol FROM usuarios";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (SELECT ALL): " << sqlite3_errmsg(db) << "\n";
        return lista;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (auto usuario = crearUsuarioDesdeFila(stmt)) {
            lista.push_back(std::move(usuario));
        }
    }

    sqlite3_finalize(stmt);
    return lista;
}

bool BaseDatosSQL::existeUsuario(const std::string& usuario) {
    if (!conectada) return false;

    const char* sql = "SELECT 1 FROM usuarios WHERE usuario = ? LIMIT 1";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (EXISTS): " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);

    bool existe = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return existe;
}

// TODO (deuda técnica): almacenar contraseñas con hash + salt (bcrypt).
// Aceptable en entorno académico; inaceptable en producción.
void BaseDatosSQL::sembrarAdmin() {
    if (!conectada) return;
    if (existeUsuario("admin")) return;

    Administrador admin("Administrador", "admin", "admin123", "Sistema");
    if (guardarUsuario(admin)) {
        std::cout << "[DB] Administrador inicial creado (admin / admin123)\n";
    }
}
