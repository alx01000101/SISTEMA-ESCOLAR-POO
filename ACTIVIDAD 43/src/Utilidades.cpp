#include "Utilidades.h"

#include <cctype>
#include <ctime>
#include <fstream>
#include <iterator>
#include <string>

std::string escaparJSON(const std::string& s) {
    std::string r;
    for (char c : s) {
        switch (c) {
            case '"':  r += "\\\""; break;
            case '\\': r += "\\\\"; break;
            case '\n': r += "\\n";  break;
            case '\r': r += "\\r";  break;
            case '\t': r += "\\t";  break;
            default:   r += c;
        }
    }
    return r;
}

std::string extraerValorJSON(const std::string& cuerpo, const std::string& clave) {
    std::string buscar = "\"" + clave + "\"";
    size_t pos = cuerpo.find(buscar);
    if (pos == std::string::npos) return "";

    size_t dosPuntos = cuerpo.find(':', pos + buscar.size());
    if (dosPuntos == std::string::npos) return "";

    size_t i = dosPuntos + 1;
    while (i < cuerpo.size() && std::isspace((unsigned char)cuerpo[i])) i++;

    if (i < cuerpo.size() && cuerpo[i] == '"') {
        size_t fin = cuerpo.find('"', i + 1);
        if (fin == std::string::npos) return "";
        return cuerpo.substr(i + 1, fin - i - 1);
    }

    size_t fin = i;
    while (fin < cuerpo.size() && cuerpo[fin] != ',' && cuerpo[fin] != '}') fin++;
    std::string valor = cuerpo.substr(i, fin - i);
    while (!valor.empty() && std::isspace((unsigned char)valor.back())) valor.pop_back();
    return valor;
}

std::string obtenerHoraActual() {
    std::time_t ahora = std::time(nullptr);
    std::tm* t = std::localtime(&ahora);
    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", t);
    return std::string(buffer);
}

std::string leerArchivo(const std::string& ruta) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo.is_open()) return "";

    return std::string((std::istreambuf_iterator<char>(archivo)),
                       std::istreambuf_iterator<char>());
}
