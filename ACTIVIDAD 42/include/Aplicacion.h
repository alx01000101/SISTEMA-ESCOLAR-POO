#pragma once

#include <memory>
#include <string>
#include <vector>

#include "BaseDatosSQL.h"
#include "RepositorioArchivos.h"
#include "Router.h"
#include "Sesiones.h"
#include "Usuario.h"

class Aplicacion {
public:
    Aplicacion(BaseDatosSQL& baseDatos, RepositorioArchivos& repoArchivos,
               Sesiones& sesiones, Router& router);

    std::string manejarAPI(const std::string& ruta, const std::string& metodo,
                           const std::string& cuerpo, const std::string& tipoContenido,
                           const std::string& sessionId);
    std::string servirArchivoSubido(const std::string& ruta);

private:
    BaseDatosSQL& baseDatos;
    RepositorioArchivos& repoArchivos;
    Sesiones& sesiones;
    Router& router;

    std::string usuariosAJSON(const std::vector<std::unique_ptr<Usuario>>& usuarios) const;
};
