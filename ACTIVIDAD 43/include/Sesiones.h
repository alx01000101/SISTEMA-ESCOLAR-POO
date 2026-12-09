/**
 * @file Sesiones.h
 * @brief In-memory session creation, validation and expiration.
 */

#pragma once

#include <ctime>
#include <string>
#include <unordered_map>

/**
 * @struct Sesion
 * @brief Data attached to an authenticated browser session.
 */
struct Sesion {
    std::string usuario;
    std::string nombre;
    std::string rol;
    std::time_t creada;
    std::time_t ultimaActividad;
    std::time_t expira;
};

/**
 * @class Sesiones
 * @brief Stores active sessions and removes expired ones on access.
 */
class Sesiones {
public:
    static constexpr int DURACION_SESION = 3600;

    /**
     * @brief Creates a new session and returns its random identifier.
     */
    std::string crear(const std::string& usuario, const std::string& nombre,
                      const std::string& rol);
    /**
     * @brief Validates a session ID and refreshes its last activity.
     * @param id Session cookie value.
     * @param[out] salida Session data when valid.
     * @return false when the ID is unknown or expired.
     */
    bool validar(const std::string& id, Sesion& salida);
    void eliminar(const std::string& id);

private:
    std::unordered_map<std::string, Sesion> sesiones;
    std::string generarSessionId() const;
};
