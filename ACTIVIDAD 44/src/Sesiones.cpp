#include "Sesiones.h"

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <random>
#include <string>
#include <unordered_map>

std::string Sesiones::generarSessionId() const {
    // Session IDs are bearer credentials. Use a random source instead of
    // rand() so an attacker cannot predict another user's session.
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dist;

    uint64_t a = dist(gen);
    uint64_t b = dist(gen);

    char buffer[33];
    std::snprintf(buffer, sizeof(buffer), "%016llx%016llx",
                  (unsigned long long)a, (unsigned long long)b);
    return std::string(buffer);
}

std::string Sesiones::crear(const std::string& usuario, const std::string& nombre,
                            const std::string& rol) {
    std::string id = generarSessionId();
    std::time_t ahora = std::time(nullptr);

    sesiones[id] = Sesion{usuario, nombre, rol, ahora, ahora,
                          ahora + DURACION_SESION};
    return id;
}

bool Sesiones::validar(const std::string& id, Sesion& salida) {
    auto it = sesiones.find(id);
    if (it == sesiones.end()) return false;

    std::time_t ahora = std::time(nullptr);
    if (ahora > it->second.expira) {
        sesiones.erase(it);
        return false;
    }

    it->second.ultimaActividad = ahora;
    salida = it->second;
    return true;
}

void Sesiones::eliminar(const std::string& id) {
    sesiones.erase(id);
}
