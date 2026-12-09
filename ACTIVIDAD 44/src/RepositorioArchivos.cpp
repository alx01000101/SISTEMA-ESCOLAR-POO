#include "RepositorioArchivos.h"

#include <string>

// Client filenames are untrusted: remove path separators and reserved
// characters so a name cannot escape data/uploads/ or break the index.
std::string sanitizarNombreArchivo(const std::string& nombre) {
    std::string r;
    for (unsigned char c : nombre) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' ||
            c == '?' || c == '"' || c == '<' || c == '>' || c == '|' ||
            c == ' ' || c < 32) {
            r += '_';
        } else {
            r += static_cast<char>(c);
        }
    }
    while (!r.empty() && r.front() == '.') r.erase(r.begin());
    if (r.empty()) r = "archivo";
    if (r.size() > 100) r = r.substr(0, 100);
    return r;
}

std::string limpiarCampoIndice(const std::string& s) {
    std::string r;
    for (char c : s) {
        if (c == '|' || c == '\n' || c == '\r') r += '_';
        else r += c;
    }
    if (r.empty()) r = "archivo";
    return r;
}

std::string limpiarNombreCabecera(const std::string& s) {
    std::string r;
    for (char c : s) {
        if (c == '"' || c == '\\' || c == '\r' || c == '\n') r += '_';
        else r += c;
    }
    if (r.empty()) r = "archivo";
    return r;
}
