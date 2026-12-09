/**
 * @file Servidor.h
 * @brief TCP server that accepts requests and serves static files.
 */

#pragma once

#include <string>

#include "Aplicacion.h"
#include "BaseDatosSQL.h"
#include "Red.h"
#include "RepositorioArchivos.h"
#include "Router.h"
#include "Sesiones.h"

/**
 * @class Servidor
 * @brief Orchestrates the network loop and delegates API work.
 *
 * It owns the listening socket and the database, router, session store
 * and application handler. Static files are read from the public folder;
 * /admin.html is protected by the session role.
 */
class Servidor {
public:
    Servidor(int puerto, std::string carpetaPublic, std::string rutaBD);
    ~Servidor();
    /**
     * @brief Starts the network loop and blocks while the server runs.
     */
    void iniciar();

private:
    int puerto;
    socket_t socketServidor;
    std::string carpetaPublic;
    BaseDatosSQL baseDatos;
    RepositorioArchivos repoArchivos;
    Router router;
    Sesiones sesiones;
    Aplicacion aplicacion;
    bool redIniciada;

    bool iniciarRed();
    void cerrarRed();
    socket_t crearSocketServidor();
    void aceptarClientes();
    void atenderCliente(socket_t cliente);
    std::string leerPeticionCompleta(socket_t cliente);
    void enviarRespuesta(socket_t cliente, const std::string& respuesta);
    std::string servirArchivo(const std::string& ruta);
};
