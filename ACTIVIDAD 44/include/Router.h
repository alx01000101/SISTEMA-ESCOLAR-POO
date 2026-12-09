/**
 * @file Router.h
 * @brief Role-based route permissions.
 */

#pragma once

#include <map>
#include <set>
#include <string>
#include <utility>

/**
 * @class Router
 * @brief Decides whether a role can use a method on a route.
 *
 * Unknown combinations are denied by default. Routes under
 * /api/usuarios/{usuario} share the /api/usuarios permissions.
 */
class Router {
public:
    Router();

    /**
     * @brief Checks a role against the permission map.
     * @param ruta Request path.
     * @param metodo HTTP method.
     * @param rol Role stored in the session.
     * @return true when the role is explicitly allowed.
     */
    bool autorizado(const std::string& ruta, const std::string& metodo,
                    const std::string& rol) const;
    bool esRutaAPI(const std::string& ruta) const;

private:
    std::map<std::pair<std::string, std::string>, std::set<std::string>> permisos;
};
