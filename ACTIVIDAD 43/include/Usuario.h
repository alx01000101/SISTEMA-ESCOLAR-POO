/**
 * @file Usuario.h
 * @brief User hierarchy shared by the domain and persistence layers.
 */

#pragma once

#include <memory>
#include <string>
#include <utility>

#include "Utilidades.h"

/**
 * @class Usuario
 * @brief Abstract base class for every system user.
 *
 * It stores the common account data and requires derived classes to
 * provide the menu for their role.
 */
class Usuario {
protected:
    std::string nombre;
    std::string usuario;
    std::string contrasena;
    std::string rol;

public:
    Usuario(std::string n, std::string u, std::string c, std::string r)
        : nombre(std::move(n)), usuario(std::move(u)),
          contrasena(std::move(c)), rol(std::move(r)) {}

    virtual ~Usuario() = default;

    std::string getNombre() const { return nombre; }
    std::string getUsuario() const { return usuario; }
    std::string getContrasena() const { return contrasena; }
    std::string getRol() const { return rol; }

    void setNombre(const std::string& n) { nombre = n; }
    void setUsuario(const std::string& u) { usuario = u; }
    void setContrasena(const std::string& c) { contrasena = c; }
    void setRol(const std::string& r) { rol = r; }

    bool esValido() const {
        return !nombre.empty() && !usuario.empty()
            && !contrasena.empty() && !rol.empty();
    }

    virtual std::string obtenerMenu() const = 0;

    std::string aJSON() const {
        return "{\"nombre\":\""    + escaparJSON(nombre)
             + "\",\"usuario\":\"" + escaparJSON(usuario)
             + "\",\"rol\":\""     + escaparJSON(rol) + "\"}";
    }
};

/**
 * @class Alumno
 * @brief Student user with the student menu.
 */
class Alumno : public Usuario {
private:
    std::string matricula;
    std::string carrera;

public:
    Alumno(std::string n, std::string u, std::string c,
           std::string mat, std::string car)
        : Usuario(std::move(n), std::move(u), std::move(c), "alumno"),
          matricula(std::move(mat)), carrera(std::move(car)) {}

    std::string getMatricula() const { return matricula; }
    std::string getCarrera() const { return carrera; }

    std::string obtenerMenu() const override {
        return "[Menú Alumno]\n"
               "  1. Ver calificaciones\n"
               "  2. Ver materias\n"
               "  3. Ver horario";
    }
};

/**
 * @class Maestro
 * @brief Teacher user with the teacher menu.
 */
class Maestro : public Usuario {
private:
    std::string especialidad;
    std::string numeroEmpleado;

public:
    Maestro(std::string n, std::string u, std::string c,
            std::string esp, std::string emp)
        : Usuario(std::move(n), std::move(u), std::move(c), "maestro"),
          especialidad(std::move(esp)), numeroEmpleado(std::move(emp)) {}

    std::string getEspecialidad() const { return especialidad; }
    std::string getNumeroEmpleado() const { return numeroEmpleado; }

    std::string obtenerMenu() const override {
        return "[Menú Maestro]\n"
               "  1. Ver mis materias\n"
               "  2. Registrar calificaciones\n"
               "  3. Ver lista de alumnos";
    }
};

/**
 * @class Administrador
 * @brief Administrator user with the administration menu.
 */
class Administrador : public Usuario {
private:
    std::string departamento;

public:
    Administrador(std::string n, std::string u, std::string c, std::string dep)
        : Usuario(std::move(n), std::move(u), std::move(c), "admin"),
          departamento(std::move(dep)) {}

    std::string getDepartamento() const { return departamento; }

    std::string obtenerMenu() const override {
        return "[Menú Administrador]\n"
               "  1. Gestionar usuarios\n"
               "  2. Ver reportes\n"
               "  3. Configuración del sistema";
    }
};

/**
 * @brief Creates a user object from a JSON request body.
 * @param cuerpo JSON object with nombre, usuario, contrasena and rol.
 * @return The matching derived user, or nullptr for an unknown role.
 */
std::unique_ptr<Usuario> parsearUsuario(const std::string& cuerpo);
