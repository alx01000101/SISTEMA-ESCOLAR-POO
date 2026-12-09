#pragma once

#include <map>
#include <set>
#include <string>
#include <utility>

class Router {
public:
    Router();

    bool autorizado(const std::string& ruta, const std::string& metodo,
                    const std::string& rol) const;
    bool esRutaAPI(const std::string& ruta) const;

private:
    std::map<std::pair<std::string, std::string>, std::set<std::string>> permisos;
};
