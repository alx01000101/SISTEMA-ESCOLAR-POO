/**
 * @file Aplicacion.h
 * @brief Application layer for API handlers and file downloads.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "BaseDatosSQL.h"
#include "RepositorioArchivos.h"
#include "Router.h"
#include "Sesiones.h"
#include "Usuario.h"

/**
 * @class Aplicacion
 * @brief Coordinates authenticated API requests and uploaded file downloads.
 *
 * It receives already parsed request data from Servidor. Persistence and
 * file operations are delegated to the modules referenced by this class.
 */
class Aplicacion {
public:
    Aplicacion(BaseDatosSQL& baseDatos, RepositorioArchivos& repoArchivos,
               Sesiones& sesiones, Router& router);

    /**
     * @brief Dispatches an API request to the matching handler.
     * @param ruta Request path.
     * @param metodo HTTP method.
     * @param cuerpo Request body.
     * @param tipoContenido Value of the Content-Type header.
     * @param sessionId Session cookie value, or an empty string.
     * @return Serialized HTTP response; empty when no API handler matched.
     */
    std::string manejarAPI(const std::string& ruta, const std::string& metodo,
                           const std::string& cuerpo, const std::string& tipoContenido,
                           const std::string& sessionId);
    /**
     * @brief Builds a binary download response for an uploaded file.
     * @param ruta Request path in the form /archivo/{id}.
     * @return Serialized HTTP response with the file headers and bytes.
     */
    std::string servirArchivoSubido(const std::string& ruta);

private:
    BaseDatosSQL& baseDatos;
    RepositorioArchivos& repoArchivos;
    Sesiones& sesiones;
    Router& router;

    std::string usuariosAJSON(const std::vector<std::unique_ptr<Usuario>>& usuarios) const;
};
