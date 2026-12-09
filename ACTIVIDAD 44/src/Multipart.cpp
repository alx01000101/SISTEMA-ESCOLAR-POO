#include "Multipart.h"

#include <cctype>
#include <string>

std::string extraerBoundary(const std::string& tipoContenido) {
    size_t pos = tipoContenido.find("boundary=");
    if (pos == std::string::npos) return "";

    size_t inicio = pos + std::string("boundary=").size();
    size_t fin = tipoContenido.find(';', inicio);
    if (fin == std::string::npos) fin = tipoContenido.size();

    std::string boundary = tipoContenido.substr(inicio, fin - inicio);
    while (!boundary.empty() && std::isspace((unsigned char)boundary.front())) {
        boundary.erase(boundary.begin());
    }
    while (!boundary.empty() && std::isspace((unsigned char)boundary.back())) {
        boundary.pop_back();
    }
    if (boundary.size() >= 2 && boundary.front() == '"' && boundary.back() == '"') {
        boundary = boundary.substr(1, boundary.size() - 2);
    }
    return boundary;
}

bool parsearMultipart(const std::string& cuerpo, const std::string& boundary,
                      std::string& nombreArchivo, std::string& mime,
                      std::string& contenido) {
    if (boundary.empty()) return false;

    std::string delim = "--" + boundary;
    size_t pos = 0;

    while ((pos = cuerpo.find(delim, pos)) != std::string::npos) {
        pos += delim.size();
        if (pos + 2 <= cuerpo.size() && cuerpo.substr(pos, 2) == "--") break;
        if (pos + 2 <= cuerpo.size() && cuerpo.substr(pos, 2) == "\r\n") pos += 2;

        size_t finCab = cuerpo.find("\r\n\r\n", pos);
        if (finCab == std::string::npos) return false;

        std::string cabecera = cuerpo.substr(pos, finCab - pos);
        size_t iniCont = finCab + 4;

        size_t finCont = cuerpo.find("\r\n" + delim, iniCont);
        if (finCont == std::string::npos) return false;

        size_t p = cabecera.find("filename=");
        if (p != std::string::npos) {
            size_t ini = p + std::string("filename=").size();
            if (ini < cabecera.size() && cabecera[ini] == '"') ini++;
            size_t fin = cabecera.find('"', ini);
            if (fin == std::string::npos) fin = cabecera.find("\r\n", ini);
            if (fin == std::string::npos) fin = cabecera.size();
            nombreArchivo = cabecera.substr(ini, fin - ini);

            size_t pc = cabecera.find("Content-Type:");
            if (pc != std::string::npos) {
                size_t inicioMime = pc + std::string("Content-Type:").size();
                size_t finMime = cabecera.find("\r\n", inicioMime);
                if (finMime == std::string::npos) finMime = cabecera.size();
                mime = cabecera.substr(inicioMime, finMime - inicioMime);
                size_t i = mime.find_first_not_of(" \t");
                if (i != std::string::npos) mime = mime.substr(i);
                while (!mime.empty() && std::isspace((unsigned char)mime.back())) {
                    mime.pop_back();
                }
            } else {
                mime = "application/octet-stream";
            }

            contenido = cuerpo.substr(iniCont, finCont - iniCont);
            return !nombreArchivo.empty();
        }

        pos = finCont + 2;
    }
    return false;
}
