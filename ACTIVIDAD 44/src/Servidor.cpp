#include "Servidor.h"

#include "HTTP.h"
#include "Utilidades.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <utility>


Servidor::Servidor(int puerto, std::string carpetaPublic, std::string rutaBD)
    : puerto(puerto), socketServidor(INVALID_SOCKET),
      carpetaPublic(std::move(carpetaPublic)), baseDatos(rutaBD),
      repoArchivos("data/uploads/", "data/uploads/index.txt"),
      router(), sesiones(),
      aplicacion(baseDatos, repoArchivos, sesiones, router),
      redIniciada(false) {}

Servidor::~Servidor() {
    if (socketServidor != INVALID_SOCKET) {
        CLOSE_SOCKET(socketServidor);
    }
    cerrarRed();
}

void Servidor::iniciar() {
    redIniciada = iniciarRed();
    if (!redIniciada) return;

    if (!baseDatos.conectar()) {
        std::cerr << "No se pudo conectar a la base de datos\n";
        return;
    }

    baseDatos.sembrarAdmin();

    socketServidor = crearSocketServidor();
    if (socketServidor == INVALID_SOCKET) return;

    std::cout << "Servidor escuchando en http://localhost:" << puerto << "\n";
    aceptarClientes();
}

bool Servidor::iniciarRed() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "Error al inicializar Winsock\n";
        return false;
    }
#endif
    return true;
}

void Servidor::cerrarRed() {
#ifdef _WIN32
    if (redIniciada) {
        WSACleanup();
        redIniciada = false;
    }
#endif
}

socket_t Servidor::crearSocketServidor() {
    socket_t servidor = socket(AF_INET, SOCK_STREAM, 0);
    if (servidor == INVALID_SOCKET) {
        std::cerr << "Error al crear el socket\n";
        return INVALID_SOCKET;
    }

    int opt = 1;
    setsockopt(servidor, SOL_SOCKET, SO_REUSEADDR,
               (const char*)&opt, sizeof(opt));

    sockaddr_in direccion{};
    direccion.sin_family = AF_INET;
    direccion.sin_addr.s_addr = INADDR_ANY;
    direccion.sin_port = htons(puerto);

    if (bind(servidor, (struct sockaddr*)&direccion, sizeof(direccion)) != 0) {
        std::cerr << "Error en bind (¿puerto ocupado?)\n";
        CLOSE_SOCKET(servidor);
        return INVALID_SOCKET;
    }

    if (listen(servidor, 10) != 0) {
        std::cerr << "Error en listen\n";
        CLOSE_SOCKET(servidor);
        return INVALID_SOCKET;
    }

    return servidor;
}

void Servidor::aceptarClientes() {
    while (true) {
        sockaddr_in clienteDir{};
#ifdef _WIN32
        int tam = sizeof(clienteDir);
#else
        socklen_t tam = sizeof(clienteDir);
#endif

        socket_t cliente = accept(socketServidor, (struct sockaddr*)&clienteDir, &tam);
        if (cliente == INVALID_SOCKET) {
            std::cerr << "Error en accept\n";
            continue;
        }

        // Requests are handled sequentially on purpose: this keeps the
        // in-memory session map and SQLite access free of locking for the
        // scope of the course.
        atenderCliente(cliente);
    }
}

void Servidor::atenderCliente(socket_t cliente) {
    std::string peticion = leerPeticionCompleta(cliente);
    if (peticion.empty()) {
        CLOSE_SOCKET(cliente);
        return;
    }

    std::string metodo = extraerMetodo(peticion);
    std::string ruta = normalizarRuta(extraerRuta(peticion));
    std::string cuerpo = extraerCuerpo(peticion);
    std::string tipoContenido = extraerContentType(peticion);
    std::string sessionId = extraerCookie(peticion, "sessionId");

    std::cout << "[REQ] " << metodo << " " << ruta << "\n";

    std::string respuesta;
    if (!rutaSegura(ruta)) {
        respuesta = construirRespuesta(400, "text/plain; charset=utf-8",
                                      "Ruta no permitida");
    } else if (ruta.rfind("/api/", 0) == 0) {
        respuesta = aplicacion.manejarAPI(ruta, metodo, cuerpo, tipoContenido, sessionId);
        if (respuesta.empty()) respuesta = servirArchivo(ruta);
    } else if (ruta == "/admin.html") {
        Sesion sesion;
        if (sessionId.empty() || !sesiones.validar(sessionId, sesion)) {
            respuesta = construirRedireccion("/login.html");
        } else if (sesion.rol != "admin") {
            respuesta = construirRedireccion("/index.html");
        } else {
            respuesta = servirArchivo(ruta);
        }
    } else if (ruta.rfind("/archivo/", 0) == 0) {
        if (metodo != "GET") {
            respuesta = construirRespuesta(405, "text/plain; charset=utf-8",
                                          "Método no permitido");
        } else {
            respuesta = aplicacion.servirArchivoSubido(ruta);
        }
    } else {
        respuesta = servirArchivo(ruta);
    }

    enviarRespuesta(cliente, respuesta);
    CLOSE_SOCKET(cliente);
}

std::string Servidor::leerPeticionCompleta(socket_t cliente) {
    std::string peticion;
    char buffer[4096];

    while (peticion.find("\r\n\r\n") == std::string::npos) {
        int bytes = recv(cliente, buffer, sizeof(buffer), 0);
        if (bytes <= 0) return peticion;
        peticion.append(buffer, bytes);
    }

    size_t posCabecerasFin = peticion.find("\r\n\r\n");
    std::string cabeceras = peticion.substr(0, posCabecerasFin);

    int contentLength = 0;
    size_t p = cabeceras.find("Content-Length:");
    if (p != std::string::npos) {
        size_t fin = cabeceras.find("\r\n", p);
        if (fin == std::string::npos) fin = cabeceras.size();
        std::string valor = cabeceras.substr(p + 15, fin - (p + 15));
        size_t i = valor.find_first_not_of(" \t");
        if (i != std::string::npos) valor = valor.substr(i);
        try { contentLength = std::stoi(valor); } catch (...) { contentLength = 0; }
    }

    size_t bodyInicio = posCabecerasFin + 4;
    size_t bytesCuerpo = peticion.size() - bodyInicio;

    while (bytesCuerpo < (size_t)contentLength) {
        int bytes = recv(cliente, buffer, sizeof(buffer), 0);
        if (bytes <= 0) break;
        peticion.append(buffer, bytes);
        bytesCuerpo = peticion.size() - bodyInicio;
    }

    return peticion;
}

void Servidor::enviarRespuesta(socket_t cliente, const std::string& respuesta) {
    size_t enviado = 0;
    while (enviado < respuesta.size()) {
        int bytes = send(cliente, respuesta.data() + enviado,
                         (int)(respuesta.size() - enviado), 0);
        if (bytes <= 0) break;
        enviado += (size_t)bytes;
    }
}

std::string Servidor::servirArchivo(const std::string& ruta) {
    if (!rutaSegura(ruta)) {
        return construirRespuesta(400, "text/plain; charset=utf-8",
                                  "Ruta no permitida");
    }

    std::string rutaDisco = carpetaPublic + ruta;
    if (!std::filesystem::exists(rutaDisco) || !std::filesystem::is_regular_file(rutaDisco)) {
        return construirRespuesta(404, "text/html; charset=utf-8",
                                  "<h1>404 Not Found</h1><p>Recurso no encontrado</p>");
    }

    std::string contenido = leerArchivo(rutaDisco);
    std::string mime = obtenerMIME(rutaDisco);

    std::cout << "[200] " << ruta << " (" << mime << ")\n";
    return construirRespuesta(200, mime, contenido);
}
