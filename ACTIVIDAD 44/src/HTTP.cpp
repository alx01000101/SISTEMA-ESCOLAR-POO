#include "HTTP.h"

#include <cctype>
#include <map>
#include <sstream>
#include <string>

std::string extraerMetodo(const std::string& peticion) {
    size_t finLinea = peticion.find("\r\n");
    std::string primera = peticion.substr(0, finLinea);
    size_t p = primera.find(' ');
    return (p != std::string::npos) ? primera.substr(0, p) : "";
}

std::string extraerRuta(const std::string& peticion) {
    size_t finLinea = peticion.find("\r\n");
    std::string primera = peticion.substr(0, finLinea);

    size_t p1 = primera.find(' ');
    if (p1 == std::string::npos) return "/";

    size_t p2 = primera.find(' ', p1 + 1);
    if (p2 == std::string::npos) return "/";

    return primera.substr(p1 + 1, p2 - p1 - 1);
}

std::string extraerCuerpo(const std::string& peticion) {
    size_t pos = peticion.find("\r\n\r\n");
    if (pos == std::string::npos) return "";
    return peticion.substr(pos + 4);
}

std::string extraerContentType(const std::string& peticion) {
    size_t pos = peticion.find("Content-Type:");
    if (pos == std::string::npos) return "";

    pos += std::string("Content-Type:").size();
    size_t fin = peticion.find("\r\n", pos);
    if (fin == std::string::npos) fin = peticion.size();

    std::string valor = peticion.substr(pos, fin - pos);
    while (!valor.empty() && std::isspace((unsigned char)valor.front())) {
        valor.erase(valor.begin());
    }
    while (!valor.empty() && std::isspace((unsigned char)valor.back())) {
        valor.pop_back();
    }
    return valor;
}

std::string extraerCookie(const std::string& peticion, const std::string& nombre) {
    size_t pos = peticion.find("Cookie:");
    if (pos == std::string::npos) return "";

    pos += std::string("Cookie:").size();
    size_t fin = peticion.find("\r\n", pos);
    if (fin == std::string::npos) fin = peticion.size();

    std::string cookies = peticion.substr(pos, fin - pos);
    std::stringstream ss(cookies);
    std::string par;

    while (std::getline(ss, par, ';')) {
        size_t inicio = par.find_first_not_of(" \t");
        if (inicio == std::string::npos) continue;
        par = par.substr(inicio);

        size_t igual = par.find('=');
        if (igual == std::string::npos) continue;

        std::string clave = par.substr(0, igual);
        std::string valor = par.substr(igual + 1);

        if (clave == nombre) return valor;
    }

    return "";
}

std::string normalizarRuta(std::string ruta) {
    size_t q = ruta.find('?');
    if (q != std::string::npos) ruta = ruta.substr(0, q);

    size_t h = ruta.find('#');
    if (h != std::string::npos) ruta = ruta.substr(0, h);

    if (ruta == "/" || ruta.empty()) ruta = "/index.html";

    return ruta;
}

// Reject traversal before any path is joined with public/, otherwise a
// request such as /../data/sistema.db could expose files outside the web root.
bool rutaSegura(const std::string& ruta) {
    return ruta.find("..") == std::string::npos;
}

std::string obtenerMIME(const std::string& ruta) {
    size_t punto = ruta.find_last_of('.');
    if (punto == std::string::npos) return "application/octet-stream";

    std::string ext = ruta.substr(punto);

    static const std::map<std::string, std::string> mimes = {
        {".html", "text/html; charset=utf-8"},
        {".htm",  "text/html; charset=utf-8"},
        {".css",  "text/css; charset=utf-8"},
        {".js",   "application/javascript; charset=utf-8"},
        {".json", "application/json; charset=utf-8"},
        {".txt",  "text/plain; charset=utf-8"},
        {".xml",  "application/xml; charset=utf-8"},
        {".png",  "image/png"},
        {".jpg",  "image/jpeg"},
        {".jpeg", "image/jpeg"},
        {".gif",  "image/gif"},
        {".svg",  "image/svg+xml"},
        {".webp", "image/webp"},
        {".ico",  "image/x-icon"},
        {".woff", "font/woff"},
        {".woff2","font/woff2"},
        {".ttf",  "font/ttf"},
        {".pdf",  "application/pdf"},
        {".zip",  "application/zip"},
        {".mp3",  "audio/mpeg"},
        {".mp4",  "video/mp4"},
    };

    auto it = mimes.find(ext);
    return (it != mimes.end()) ? it->second : "application/octet-stream";
}

std::string construirRespuesta(int codigo, const std::string& mime, const std::string& cuerpo) {
    std::string estado;
    switch (codigo) {
        case 200: estado = "200 OK"; break;
        case 201: estado = "201 Created"; break;
        case 400: estado = "400 Bad Request"; break;
        case 401: estado = "401 Unauthorized"; break;
        case 403: estado = "403 Forbidden"; break;
        case 404: estado = "404 Not Found"; break;
        case 405: estado = "405 Method Not Allowed"; break;
        case 409: estado = "409 Conflict"; break;
        case 413: estado = "413 Payload Too Large"; break;
        case 415: estado = "415 Unsupported Media Type"; break;
        case 500: estado = "500 Internal Server Error"; break;
        default:  estado = "500 Internal Server Error";
    }

    return "HTTP/1.1 " + estado + "\r\n"
         + "Content-Type: " + mime + "\r\n"
         + "Content-Length: " + std::to_string(cuerpo.size()) + "\r\n"
         + "Connection: close\r\n"
         + "\r\n"
         + cuerpo;
}

std::string construirRespuestaConCookie(int codigo, const std::string& mime,
                                                  const std::string& cuerpo,
                                                  const std::string& setCookie) {
    std::string respuesta = construirRespuesta(codigo, mime, cuerpo);
    if (setCookie.empty()) return respuesta;

    size_t pos = respuesta.find("\r\n\r\n");
    if (pos == std::string::npos) return respuesta;

    return respuesta.substr(0, pos)
         + "\r\nSet-Cookie: " + setCookie
         + respuesta.substr(pos);
}

std::string construirRedireccion(const std::string& destino) {
    return "HTTP/1.1 302 Found\r\n"
           "Location: " + destino + "\r\n"
           "Content-Length: 0\r\n"
           "Connection: close\r\n"
           "\r\n";
}
