#include "Aplicacion.h"

#include "HTTP.h"
#include "Multipart.h"
#include "Utilidades.h"

#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

Aplicacion::Aplicacion(BaseDatosSQL& baseDatos, RepositorioArchivos& repoArchivos,
                       Sesiones& sesiones, Router& router)
    : baseDatos(baseDatos), repoArchivos(repoArchivos),
      sesiones(sesiones), router(router) {}

std::string Aplicacion::usuariosAJSON(const std::vector<std::unique_ptr<Usuario>>& usuarios) const {
    std::string json = "[";
    for (size_t i = 0; i < usuarios.size(); i++) {
        if (i > 0) json += ",";
        json += usuarios[i]->aJSON();
    }
    json += "]";
    return json;
}

std::string Aplicacion::manejarAPI(const std::string& ruta, const std::string& metodo,
                                 const std::string& cuerpo, const std::string& tipoContenido,
                                 const std::string& sessionId) {
    bool esLogin = (ruta == "/api/login");

    Sesion sesionActual;
    bool autenticado = false;
    if (!sessionId.empty()) {
        autenticado = sesiones.validar(sessionId, sesionActual);
    }

    if (!esLogin && !autenticado) {
        return construirRespuesta(401, "application/json; charset=utf-8",
                                  "{\"ok\":false,\"error\":\"No autenticado\"}");
    }

    if (ruta == "/api/login") {
        if (metodo != "POST") {
            return construirRespuesta(405, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Método no permitido\"}");
        }

        if (tipoContenido.find("application/json") == std::string::npos) {
            return construirRespuesta(415, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Formato no soportado\"}");
        }

        std::string usuarioLogin = extraerValorJSON(cuerpo, "usuario");
        std::string contrasenaLogin = extraerValorJSON(cuerpo, "contrasena");

        if (usuarioLogin.empty() || contrasenaLogin.empty()) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Datos incompletos\"}");
        }

        auto encontrado = baseDatos.buscarUsuario(usuarioLogin);

        if (!encontrado || encontrado->getContrasena() != contrasenaLogin) {
            std::cout << "[LOGIN FALLIDO] " << usuarioLogin << "\n";
            return construirRespuesta(401, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Credenciales inválidas\"}");
        }

        std::string nuevoSessionId = sesiones.crear(encontrado->getUsuario(),
                                                 encontrado->getNombre(),
                                                 encontrado->getRol());

        std::string setCookie = "sessionId=" + nuevoSessionId
                              + "; Path=/; HttpOnly; SameSite=Lax; Max-Age="
                              + std::to_string(Sesiones::DURACION_SESION);

        std::cout << "[LOGIN OK] " << encontrado->getUsuario()
                  << " (" << encontrado->getRol() << ") sesión="
                  << nuevoSessionId.substr(0, 8) << "...\n";

        std::string json = "{\"ok\":true,"
                           "\"usuario\":\"" + escaparJSON(encontrado->getUsuario()) + "\","
                           "\"nombre\":\""  + escaparJSON(encontrado->getNombre())  + "\","
                           "\"rol\":\""     + escaparJSON(encontrado->getRol())     + "\"}";

        return construirRespuestaConCookie(200, "application/json; charset=utf-8",
                                           json, setCookie);
    }

    if (ruta == "/api/logout") {
        if (metodo != "POST") {
            return construirRespuesta(405, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Método no permitido\"}");
        }

        if (!sessionId.empty()) {
            sesiones.eliminar(sessionId);
            std::cout << "[LOGOUT] " << sessionId.substr(0, 8) << "...\n";
        }

        std::string setCookie = "sessionId=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0";
        return construirRespuestaConCookie(200, "application/json; charset=utf-8",
                                           "{\"ok\":true}", setCookie);
    }

    if (!router.autorizado(ruta, metodo, sesionActual.rol)) {
        std::cout << "[403] " << sesionActual.usuario << " (" << sesionActual.rol
                  << ") intentó acceder a " << metodo << " " << ruta << "\n";
        return construirRespuesta(403, "application/json; charset=utf-8",
                                  "{\"ok\":false,\"error\":\"Acceso denegado\"}");
    }

    if (ruta == "/api/perfil" && metodo == "GET") {
        std::string json = "{\"usuario\":\"" + escaparJSON(sesionActual.usuario) + "\","
                           "\"nombre\":\""  + escaparJSON(sesionActual.nombre)  + "\","
                           "\"rol\":\""     + escaparJSON(sesionActual.rol)     + "\"}";

        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }

    if (ruta == "/api/calificaciones" && metodo == "GET") {
        std::cout << "[GET] /api/calificaciones (" << sesionActual.rol << ")\n";
        return construirRespuesta(200, "application/json; charset=utf-8", "[]");
    }

    if (ruta == "/api/calificaciones" && metodo == "POST") {
        std::cout << "[POST] /api/calificaciones (" << sesionActual.rol << ")\n";
        return construirRespuesta(200, "application/json; charset=utf-8",
                                  "{\"ok\":true}");
    }


    if (ruta == "/api/archivos" && metodo == "GET") {
        auto lista = repoArchivos.listar();

        std::string json = "[";
        for (size_t i = 0; i < lista.size(); i++) {
            if (i > 0) json += ",";
            json += "{\"id\":" + std::to_string(lista[i].id)
                  + ",\"nombre\":\"" + escaparJSON(lista[i].nombreOriginal) + "\","
                  + "\"tamano\":" + std::to_string(lista[i].tamano) + ","
                  + "\"fecha\":\"" + escaparJSON(lista[i].fecha) + "\","
                  + "\"mime\":\"" + escaparJSON(lista[i].mime) + "\","
                  + "\"usuario\":\"" + escaparJSON(lista[i].usuario) + "\"}";
        }
        json += "]";

        std::cout << "[GET] /api/archivos → " << lista.size() << " archivo(s)\n";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }

    if (ruta == "/api/subir" && metodo == "POST") {
        if (tipoContenido.find("multipart/form-data") == std::string::npos) {
            return construirRespuesta(415, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Se esperaba multipart/form-data\"}");
        }

        std::string boundary = extraerBoundary(tipoContenido);
        if (boundary.empty()) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Boundary inválido\"}");
        }

        std::string nombre, mimeCliente, contenido;
        if (!parsearMultipart(cuerpo, boundary, nombre, mimeCliente, contenido)) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"No se encontró archivo\"}");
        }

        // Check the size before writing so an oversized request cannot fill
        // the upload folder or the index.
        if (contenido.size() > static_cast<size_t>(10 * 1024 * 1024)) {
            return construirRespuesta(413, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Archivo demasiado grande (máx 10 MB)\"}");
        }

        std::string mime = obtenerMIME(nombre);
        InfoArchivo info;
        if (!repoArchivos.guardarArchivo(nombre, mime, contenido,
                                         sesionActual.usuario, info)) {
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Error al guardar\"}");
        }

        std::cout << "[SUBIR] " << info.nombreOriginal << " -> " << info.nombreDisco
                  << " (" << info.tamano << " bytes, " << sesionActual.usuario << ")\n";

        std::string json = "{\"id\":" + std::to_string(info.id)
                         + ",\"nombre\":\"" + escaparJSON(info.nombreOriginal) + "\","
                         + "\"tamano\":" + std::to_string(info.tamano) + ","
                         + "\"mime\":\"" + escaparJSON(info.mime) + "\","
                         + "\"fecha\":\"" + escaparJSON(info.fecha) + "\"}";

        return construirRespuesta(201, "application/json; charset=utf-8", json);
    }

    if (ruta == "/api/eliminarUsuario" && metodo == "DELETE") {
        std::string usuarioEliminar = extraerValorJSON(cuerpo, "usuario");

        if (usuarioEliminar.empty()) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Falta el usuario\"}");
        }

        if (usuarioEliminar == sesionActual.usuario) {
            return construirRespuesta(403, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"No puedes eliminarte a ti mismo\"}");
        }

        if (!baseDatos.existeUsuario(usuarioEliminar)) {
            return construirRespuesta(404, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Usuario no encontrado\"}");
        }

        if (!baseDatos.eliminarUsuario(usuarioEliminar)) {
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Error al eliminar\"}");
        }

        std::cout << "[DELETE] /api/eliminarUsuario → " << usuarioEliminar << "\n";
        return construirRespuesta(200, "application/json; charset=utf-8",
                                  "{\"ok\":true}");
    }

    if (ruta == "/api/usuarios" && metodo == "GET") {
        auto lista = baseDatos.listarUsuarios();
        std::string json = usuariosAJSON(lista);

        std::cout << "[GET] /api/usuarios → " << lista.size() << " registros\n";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }

    if (ruta == "/api/menus" && metodo == "GET") {
        auto lista = baseDatos.listarUsuarios();

        std::string json = "[";
        for (size_t i = 0; i < lista.size(); i++) {
            if (i > 0) json += ",";
            json += "{\"usuario\":\"" + escaparJSON(lista[i]->getUsuario()) + "\",";
            json += "\"menu\":\"" + escaparJSON(lista[i]->obtenerMenu()) + "\"}";
        }
        json += "]";

        std::cout << "[GET] /api/menus → " << lista.size() << " menús\n";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }

    if (ruta == "/api/usuarios" && metodo == "POST") {
        auto u = parsearUsuario(cuerpo);

        if (!u || !u->esValido()) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"error\":\"Datos inválidos\"}");
        }

        if (baseDatos.existeUsuario(u->getUsuario())) {
            return construirRespuesta(409, "application/json; charset=utf-8",
                                      "{\"error\":\"El usuario ya existe\"}");
        }

        if (!baseDatos.guardarUsuario(*u)) {
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"error\":\"Error al guardar\"}");
        }

        std::cout << "[POST] Usuario guardado: " << u->getUsuario() << "\n";
        return construirRespuesta(201, "application/json; charset=utf-8",
                                  "{\"ok\":true}");
    }

    if (ruta.rfind("/api/usuarios/", 0) == 0 && metodo == "PUT"
        && ruta.size() > 18 && ruta.compare(ruta.size() - 4, 4, "/rol") == 0) {
        std::string resto = ruta.substr(14);
        std::string usuario = resto.substr(0, resto.size() - 4);
        std::string nuevoRol = extraerValorJSON(cuerpo, "rol");

        if (usuario.empty() || nuevoRol.empty()) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Datos incompletos\"}");
        }

        if (nuevoRol != "alumno" && nuevoRol != "maestro" && nuevoRol != "admin") {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Rol inválido\"}");
        }

        if (usuario == sesionActual.usuario) {
            return construirRespuesta(403, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"No puedes cambiar tu propio rol\"}");
        }

        auto encontrado = baseDatos.buscarUsuario(usuario);
        if (!encontrado) {
            return construirRespuesta(404, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Usuario no encontrado\"}");
        }

        encontrado->setRol(nuevoRol);
        if (!baseDatos.actualizarUsuario(*encontrado)) {
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"Error al actualizar el rol\"}");
        }

        std::cout << "[ROL] " << usuario << " → " << nuevoRol << "\n";
        return construirRespuesta(200, "application/json; charset=utf-8",
                                  "{\"ok\":true}");
    }

    if (ruta.rfind("/api/usuarios/", 0) == 0 && metodo == "PUT") {
        std::string usuario = ruta.substr(14);
        auto existente = baseDatos.buscarUsuario(usuario);

        if (!existente) {
            return construirRespuesta(404, "application/json; charset=utf-8",
                                      "{\"error\":\"Usuario no encontrado\"}");
        }

        auto datos = parsearUsuario(cuerpo);

        if (!datos || datos->getNombre().empty()) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"error\":\"Datos inválidos\"}");
        }

        if (usuario == sesionActual.usuario && datos->getRol() != existente->getRol()) {
            return construirRespuesta(403, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"No puedes cambiar tu propio rol\"}");
        }

        std::string contrasena = datos->getContrasena().empty()
                               ? existente->getContrasena()
                               : datos->getContrasena();

        datos->setUsuario(usuario);
        datos->setContrasena(contrasena);

        if (!baseDatos.actualizarUsuario(*datos)) {
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"error\":\"Error al actualizar\"}");
        }

        std::cout << "[PUT] Usuario actualizado: " << usuario << "\n";
        return construirRespuesta(200, "application/json; charset=utf-8",
                                  datos->aJSON());
    }

    if (ruta.rfind("/api/usuarios/", 0) == 0 && metodo == "DELETE") {
        std::string usuario = ruta.substr(14);

        if (usuario == sesionActual.usuario) {
            return construirRespuesta(403, "application/json; charset=utf-8",
                                      "{\"ok\":false,\"error\":\"No puedes eliminarte a ti mismo\"}");
        }

        if (!baseDatos.existeUsuario(usuario)) {
            return construirRespuesta(404, "application/json; charset=utf-8",
                                      "{\"error\":\"Usuario no encontrado\"}");
        }

        if (!baseDatos.eliminarUsuario(usuario)) {
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"error\":\"Error al eliminar\"}");
        }

        std::cout << "[DELETE] Usuario eliminado: " << usuario << "\n";
        return construirRespuesta(200, "application/json; charset=utf-8",
                                  "{\"ok\":true}");
    }

    if (ruta == "/api/hola") {
        std::cout << "[200] /api/hola (text/plain)\n";
        return construirRespuesta(200, "text/plain; charset=utf-8", "Hola desde C++");
    }

    if (ruta == "/api/hora") {
        std::cout << "[200] /api/hora (text/plain)\n";
        return construirRespuesta(200, "text/plain; charset=utf-8", obtenerHoraActual());
    }

    if (ruta == "/api/version") {
        std::cout << "[200] /api/version (text/plain)\n";
        return construirRespuesta(200, "text/plain; charset=utf-8", "v1.0.0");
    }

    if (ruta == "/api/status") {
        std::cout << "[200] /api/status (text/plain)\n";
        return construirRespuesta(200, "text/plain; charset=utf-8", "OK");
    }

    return "";
}

std::string Aplicacion::servirArchivoSubido(const std::string& ruta) {
    std::string idTexto = ruta.substr(9);
    if (idTexto.empty()) {
        return construirRespuesta(400, "text/plain; charset=utf-8", "ID inválido");
    }

    int id = 0;
    try {
        size_t pos = 0;
        id = std::stoi(idTexto, &pos);
        if (pos != idTexto.size()) {
            return construirRespuesta(400, "text/plain; charset=utf-8", "ID inválido");
        }
    } catch (...) {
        return construirRespuesta(400, "text/plain; charset=utf-8", "ID inválido");
    }

    InfoArchivo info;
    if (!repoArchivos.buscar(id, info)) {
        return construirRespuesta(404, "text/plain; charset=utf-8", "Archivo no encontrado");
    }

    std::string rutaFisica = repoArchivos.rutaFisica(info);
    if (!std::filesystem::exists(rutaFisica) || !std::filesystem::is_regular_file(rutaFisica)) {
        return construirRespuesta(404, "text/plain; charset=utf-8", "Archivo no encontrado");
    }

    std::string contenido = repoArchivos.leerContenido(id);
    std::string nombre = limpiarNombreCabecera(info.nombreOriginal);
    std::string mime = info.mime.empty() ? "application/octet-stream" : info.mime;

    std::string cabeceras =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: " + mime + "\r\n"
        "Content-Length: " + std::to_string(contenido.size()) + "\r\n"
        "Content-Disposition: attachment; filename=\"" + nombre + "\"\r\n"
        "Connection: close\r\n\r\n";

    std::cout << "[DESCARGA] " << info.nombreOriginal
              << " (" << contenido.size() << " bytes)\n";

    return cabeceras + contenido;
}
