#include "Usuario.h"

#include "Utilidades.h"

#include <memory>
#include <string>

std::unique_ptr<Usuario> parsearUsuario(const std::string& cuerpo) {
    std::string nombre = extraerValorJSON(cuerpo, "nombre");
    std::string usuario = extraerValorJSON(cuerpo, "usuario");
    std::string contrasena = extraerValorJSON(cuerpo, "contrasena");
    std::string rol = extraerValorJSON(cuerpo, "rol");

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
