#pragma once

#include <memory>
#include <string>
#include <vector>

#include <sqlite3.h>

#include "Usuario.h"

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

    bool conectar();
    void desconectar();
    bool guardarUsuario(const Usuario& u);
    bool actualizarUsuario(const Usuario& u);
    bool eliminarUsuario(const std::string& usuario);
    std::unique_ptr<Usuario> buscarUsuario(const std::string& usuario);
    std::vector<std::unique_ptr<Usuario>> listarUsuarios();
    bool existeUsuario(const std::string& usuario);
    void sembrarAdmin();
};
