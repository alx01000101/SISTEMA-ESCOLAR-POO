#pragma once

#include <string>

#include "Aplicacion.h"
#include "BaseDatosSQL.h"
#include "Red.h"
#include "RepositorioArchivos.h"
#include "Router.h"
#include "Sesiones.h"

class Servidor {
public:
    Servidor(int puerto, std::string carpetaPublic, std::string rutaBD);
    ~Servidor();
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
