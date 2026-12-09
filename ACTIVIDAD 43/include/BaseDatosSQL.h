/**
 * @file BaseDatosSQL.h
 * @brief SQLite persistence for system users.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <sqlite3.h>

#include "Usuario.h"

/**
 * @class BaseDatosSQL
 * @brief Owns the SQLite connection and all user persistence operations.
 *
 * The class hides SQL from the rest of the application and recreates the
 * users table on connection when necessary.
 */
class BaseDatosSQL {
private:
    sqlite3* db;
    std::string rutaArchivo;
    bool conectada;

    static std::string textoColumna(sqlite3_stmt* stmt, int columna) {
        const unsigned char* texto = sqlite3_column_text(stmt, columna);
        return texto ? reinterpret_cast<const char*>(texto) : "";
    }

    static std::unique_ptr<Usuario> crearUsuarioDesdeFila(sqlite3_stmt* stmt);

public:
    explicit BaseDatosSQL(const std::string& ruta)
        : db(nullptr), rutaArchivo(ruta), conectada(false) {}

    ~BaseDatosSQL() { desconectar(); }

    BaseDatosSQL(const BaseDatosSQL&) = delete;
    BaseDatosSQL& operator=(const BaseDatosSQL&) = delete;

    /**
     * @brief Opens the database and creates the users table if needed.
     * @return true when the connection is ready.
     */
    bool conectar();
    void desconectar();
    /**
     * @brief Inserts a new user.
     * @param u User with a unique username and a complete role.
     * @return true when the row was inserted.
     */
    bool guardarUsuario(const Usuario& u);
    bool actualizarUsuario(const Usuario& u);
    bool eliminarUsuario(const std::string& usuario);
    /**
     * @brief Finds a user by username.
     * @param usuario Username to search.
     * @return The matching user or nullptr when it does not exist.
     */
    std::unique_ptr<Usuario> buscarUsuario(const std::string& usuario);
    std::vector<std::unique_ptr<Usuario>> listarUsuarios();
    bool existeUsuario(const std::string& usuario);
    void sembrarAdmin();
};
