#pragma once

#include <ctime>
#include <string>
#include <unordered_map>

struct Sesion {
    std::string usuario;
    std::string nombre;
    std::string rol;
    std::time_t creada;
    std::time_t ultimaActividad;
    std::time_t expira;
};

class Sesiones {
public:
    static constexpr int DURACION_SESION = 3600;

    std::string crear(const std::string& usuario, const std::string& nombre,
                      const std::string& rol);
    bool validar(const std::string& id, Sesion& salida);
    void eliminar(const std::string& id);

private:
    std::unordered_map<std::string, Sesion> sesiones;
    std::string generarSessionId() const;
};
