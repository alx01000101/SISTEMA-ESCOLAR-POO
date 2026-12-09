#include "Router.h"

#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <utility>

Router::Router() {
    auto add = [this](const std::string& ruta, const std::string& metodo,
                      std::initializer_list<std::string> roles) {
        permisos[{ruta, metodo}] = std::set<std::string>(roles);
    };

    add("/api/eliminarUsuario", "DELETE", {"admin"});
    add("/api/calificaciones",  "GET",    {"admin", "maestro"});
    add("/api/calificaciones",  "POST",   {"admin", "maestro"});
    add("/api/perfil",          "GET",    {"admin", "maestro", "alumno"});

    add("/api/usuarios", "GET",    {"admin"});
    add("/api/usuarios", "POST",   {"admin"});
    add("/api/usuarios", "PUT",    {"admin"});
    add("/api/usuarios", "DELETE", {"admin"});

    add("/api/archivos", "GET",  {"admin", "maestro", "alumno"});
    add("/api/subir",    "POST", {"admin", "maestro"});

    add("/api/menus",   "GET", {"admin", "maestro", "alumno"});
    add("/api/hola",    "GET", {"admin", "maestro", "alumno"});
    add("/api/hora",    "GET", {"admin", "maestro", "alumno"});
    add("/api/version", "GET", {"admin", "maestro", "alumno"});
    add("/api/status",  "GET", {"admin", "maestro", "alumno"});
}

bool Router::autorizado(const std::string& ruta, const std::string& metodo,
                        const std::string& rol) const {
    std::string rutaBase = ruta;
    if (ruta.rfind("/api/usuarios/", 0) == 0) {
        rutaBase = "/api/usuarios";
    }

    auto it = permisos.find({rutaBase, metodo});
    if (it == permisos.end()) return false;

    return it->second.count(rol) > 0;
}

bool Router::esRutaAPI(const std::string& ruta) const {
    return ruta.rfind("/api/", 0) == 0;
}
