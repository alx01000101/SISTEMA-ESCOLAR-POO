#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  using socket_t = SOCKET;
  #define CLOSE_SOCKET closesocket
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  using socket_t = int;
  #define CLOSE_SOCKET close
  #define INVALID_SOCKET (-1)
#endif

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>
#include <ctime>
#include <cctype>
#include <cstdio>
#include <cstdint>
#include <random>
#include <filesystem>
#include <utility>
#include <memory>
#include <sqlite3.h>

namespace fs = std::filesystem;

const int PUERTO = 8080;

// ==================== UTILIDADES JSON ====================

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


// ==================== ARCHIVOS: UTILIDADES ====================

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

// ==================== USUARIO ====================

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

// ==================== BASE DE DATOS SQL ====================

class BaseDatosSQL {
private:
    sqlite3* db;
    std::string rutaArchivo;
    bool conectada;

    static std::string textoColumna(sqlite3_stmt* stmt, int columna) {
        const unsigned char* texto = sqlite3_column_text(stmt, columna);
        return texto ? reinterpret_cast<const char*>(texto) : "";
    }

    static std::unique_ptr<Usuario> crearUsuarioDesdeFila(sqlite3_stmt* stmt);

public:
    explicit BaseDatosSQL(const std::string& ruta)
        : db(nullptr), rutaArchivo(ruta), conectada(false) {}

    ~BaseDatosSQL() { desconectar(); }

    BaseDatosSQL(const BaseDatosSQL&) = delete;
    BaseDatosSQL& operator=(const BaseDatosSQL&) = delete;

    bool conectar();
    void desconectar();
    bool guardarUsuario(const Usuario& u);
    bool actualizarUsuario(const Usuario& u);
    bool eliminarUsuario(const std::string& usuario);
    std::unique_ptr<Usuario> buscarUsuario(const std::string& usuario);
    std::vector<std::unique_ptr<Usuario>> listarUsuarios();
    bool existeUsuario(const std::string& usuario);
    void sembrarAdmin();
};

bool BaseDatosSQL::conectar() {
    if (conectada) return true;

    int rc = sqlite3_open(rutaArchivo.c_str(), &db);
    if (rc != SQLITE_OK) {
        std::cerr << "[DB] Error al abrir " << rutaArchivo << ": "
                  << (db ? sqlite3_errmsg(db) : "no se pudo abrir") << "\n";
        if (db) {
            sqlite3_close(db);
            db = nullptr;
        }
        return false;
    }
    conectada = true;

    const char* sql =
        "CREATE TABLE IF NOT EXISTS usuarios ("
        " usuario TEXT PRIMARY KEY,"
        " nombre TEXT NOT NULL,"
        " contrasena TEXT NOT NULL,"
        " rol TEXT NOT NULL)";

    char* error = nullptr;
    rc = sqlite3_exec(db, sql, nullptr, nullptr, &error);
    if (rc != SQLITE_OK) {
        std::cerr << "[DB] Error al crear la tabla: "
                  << (error ? error : "error desconocido") << "\n";
        sqlite3_free(error);
        desconectar();
        return false;
    }

    std::cout << "[DB] Base de datos lista: " << rutaArchivo << "\n";
    return true;
}

void BaseDatosSQL::desconectar() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
    }
    conectada = false;
}

bool BaseDatosSQL::guardarUsuario(const Usuario& u) {
    if (!conectada) return false;

    const char* sql =
        "INSERT INTO usuarios (usuario, nombre, contrasena, rol) VALUES (?, ?, ?, ?)";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (INSERT): " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, u.getUsuario().c_str(),    -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, u.getNombre().c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, u.getContrasena().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, u.getRol().c_str(),        -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        std::cerr << "[DB] Error al insertar: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    return true;
}

bool BaseDatosSQL::actualizarUsuario(const Usuario& u) {
    if (!conectada) return false;

    const char* sql =
        "UPDATE usuarios SET nombre = ?, contrasena = ?, rol = ? WHERE usuario = ?";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (UPDATE): " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, u.getNombre().c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, u.getContrasena().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, u.getRol().c_str(),        -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, u.getUsuario().c_str(),    -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        std::cerr << "[DB] Error al actualizar: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    return true;
}

bool BaseDatosSQL::eliminarUsuario(const std::string& usuario) {
    if (!conectada) return false;

    const char* sql = "DELETE FROM usuarios WHERE usuario = ?";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (DELETE): " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        std::cerr << "[DB] Error al eliminar: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    return sqlite3_changes(db) > 0;
}

std::unique_ptr<Usuario> BaseDatosSQL::crearUsuarioDesdeFila(sqlite3_stmt* stmt) {
    std::string nombre = textoColumna(stmt, 0);
    std::string usuario = textoColumna(stmt, 1);
    std::string contrasena = textoColumna(stmt, 2);
    std::string rol = textoColumna(stmt, 3);

    if (rol == "alumno") {
        return std::make_unique<Alumno>(nombre, usuario, contrasena, "", "");
    }
    if (rol == "maestro") {
        return std::make_unique<Maestro>(nombre, usuario, contrasena, "", "");
    }
    if (rol == "admin") {
        return std::make_unique<Administrador>(nombre, usuario, contrasena, "");
    }

    return nullptr;
}

std::unique_ptr<Usuario> BaseDatosSQL::buscarUsuario(const std::string& usuario) {
    if (!conectada) return nullptr;

    const char* sql =
        "SELECT nombre, usuario, contrasena, rol FROM usuarios WHERE usuario = ?";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (SELECT): " << sqlite3_errmsg(db) << "\n";
        return nullptr;
    }

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);

    std::unique_ptr<Usuario> resultado;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        resultado = crearUsuarioDesdeFila(stmt);
    }

    sqlite3_finalize(stmt);
    return resultado;
}

std::vector<std::unique_ptr<Usuario>> BaseDatosSQL::listarUsuarios() {
    std::vector<std::unique_ptr<Usuario>> lista;
    if (!conectada) return lista;

    const char* sql = "SELECT nombre, usuario, contrasena, rol FROM usuarios";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (SELECT ALL): " << sqlite3_errmsg(db) << "\n";
        return lista;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (auto usuario = crearUsuarioDesdeFila(stmt)) {
            lista.push_back(std::move(usuario));
        }
    }

    sqlite3_finalize(stmt);
    return lista;
}

bool BaseDatosSQL::existeUsuario(const std::string& usuario) {
    if (!conectada) return false;

    const char* sql = "SELECT 1 FROM usuarios WHERE usuario = ? LIMIT 1";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error en prepare (EXISTS): " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);

    bool existe = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return existe;
}

// TODO (deuda técnica): almacenar contraseñas con hash + salt (bcrypt).
// Aceptable en entorno académico; inaceptable en producción.
void BaseDatosSQL::sembrarAdmin() {
    if (!conectada) return;
    if (existeUsuario("admin")) return;

    Administrador admin("Administrador", "admin", "admin123", "Sistema");
    if (guardarUsuario(admin)) {
        std::cout << "[DB] Administrador inicial creado (admin / admin123)\n";
    }
}


// ==================== REPOSITORIO DE ARCHIVOS ====================

struct InfoArchivo {
    int id = 0;
    std::string nombreOriginal;
    std::string nombreDisco;
    std::string mime;
    long tamano = 0;
    std::string fecha;
    std::string usuario;
};

class RepositorioArchivos {
private:
    std::string carpeta;
    std::string rutaIndice;
    int siguienteId = 1;

    void cargarIndice() {
        std::ifstream in(rutaIndice);
        if (!in.is_open()) return;

        std::string linea;
        int maxId = 0;
        while (std::getline(in, linea)) {
            if (linea.empty()) continue;

            size_t sep = linea.find('|');
            if (sep == std::string::npos) continue;

            try {
                int id = std::stoi(linea.substr(0, sep));
                if (id > maxId) maxId = id;
            } catch (...) {
            }
        }
        siguienteId = maxId + 1;
    }

public:
    RepositorioArchivos(std::string carpeta, std::string indice)
        : carpeta(std::move(carpeta)), rutaIndice(std::move(indice)) {
        if (!this->carpeta.empty() && this->carpeta.back() != '/') {
            this->carpeta += '/';
        }
        std::error_code ec;
        fs::create_directories(this->carpeta, ec);
        cargarIndice();
    }

    bool guardarArchivo(const std::string& nombreOriginal,
                        const std::string& mime,
                        const std::string& contenido,
                        const std::string& usuario,
                        InfoArchivo& out) {
        std::string original = limpiarCampoIndice(nombreOriginal);
        std::string nombreSanit = sanitizarNombreArchivo(original);
        std::string nombreDisco = std::to_string(std::time(nullptr))
                                + "_" + std::to_string(siguienteId)
                                + "_" + nombreSanit;
        std::string rutaFinal = carpeta + nombreDisco;

        std::ofstream archivo(rutaFinal, std::ios::binary);
        if (!archivo.is_open()) return false;
        archivo.write(contenido.data(), static_cast<std::streamsize>(contenido.size()));
        archivo.close();

        std::time_t ahora = std::time(nullptr);
        char fecha[32];
        std::strftime(fecha, sizeof(fecha), "%Y-%m-%d", std::localtime(&ahora));

        out.id = siguienteId;
        out.nombreOriginal = original;
        out.nombreDisco = nombreDisco;
        out.mime = mime.empty() ? "application/octet-stream" : mime;
        out.tamano = static_cast<long>(contenido.size());
        out.fecha = fecha;
        out.usuario = limpiarCampoIndice(usuario);

        std::ofstream idx(rutaIndice, std::ios::app);
        if (!idx.is_open()) return false;

        idx << out.id << "|" << out.nombreOriginal << "|" << out.nombreDisco
            << "|" << out.mime << "|" << out.tamano << "|" << out.fecha
            << "|" << out.usuario << "\n";
        idx.close();

        siguienteId++;
        return true;
    }

    std::vector<InfoArchivo> listar() const {
        std::vector<InfoArchivo> lista;
        std::ifstream in(rutaIndice);
        if (!in.is_open()) return lista;

        std::string linea;
        while (std::getline(in, linea)) {
            if (linea.empty()) continue;

            std::stringstream ss(linea);
            InfoArchivo a;
            std::string id, tam;
            if (!std::getline(ss, id, '|')) continue;
            if (!std::getline(ss, a.nombreOriginal, '|')) continue;
            if (!std::getline(ss, a.nombreDisco, '|')) continue;
            if (!std::getline(ss, a.mime, '|')) continue;
            if (!std::getline(ss, tam, '|')) continue;
            if (!std::getline(ss, a.fecha, '|')) continue;
            if (!std::getline(ss, a.usuario, '|')) continue;

            try {
                a.id = std::stoi(id);
                a.tamano = std::stol(tam);
            } catch (...) {
                continue;
            }
            lista.push_back(a);
        }
        return lista;
    }

    bool buscar(int id, InfoArchivo& out) const {
        for (const auto& a : listar()) {
            if (a.id == id) {
                out = a;
                return true;
            }
        }
        return false;
    }

    std::string leerContenido(int id) const {
        InfoArchivo a;
        if (!buscar(id, a)) return "";

        std::ifstream in(carpeta + a.nombreDisco, std::ios::binary);
        if (!in.is_open()) return "";
        return std::string((std::istreambuf_iterator<char>(in)),
                           std::istreambuf_iterator<char>());
    }

    std::string rutaFisica(const InfoArchivo& info) const {
        return carpeta + info.nombreDisco;
    }
};

// ==================== SESIÓN ====================

struct Sesion {
    std::string usuario;
    std::string nombre;
    std::string rol;
    std::time_t creada;
    std::time_t ultimaActividad;
    std::time_t expira;
};

// ==================== SERVIDOR ====================

// Composición: Servidor TIENE una BaseDatosSQL, no ES una.
//
//   Servidor --tiene--> BaseDatosSQL --usa--> Usuario
//
// - `baseDatos` es un atributo por valor: su ciclo de vida depende del
//   Servidor y su destructor cierra la conexión automáticamente.
// - El Servidor delega toda la persistencia en BaseDatosSQL y nunca
//   ejecuta SQL directamente.
// - No se usa herencia porque un servidor no es una base de datos:
//   heredar conectar() o guardarUsuario() mezclaría responsabilidades.
//
class Servidor {
public:
    Servidor(int puerto, std::string carpetaPublic, std::string rutaBD);
    ~Servidor();
    void iniciar();

private:
    int puerto;
    socket_t socketServidor;
    std::string carpetaPublic;
    BaseDatosSQL baseDatos;   // composición: el servidor tiene una BD
    RepositorioArchivos repoArchivos;
    bool redIniciada;

    // Sesiones en memoria
    std::unordered_map<std::string, Sesion> sesiones;
    static constexpr int DURACION_SESION = 3600;

    // Autorización: (ruta, método) -> roles permitidos
    std::map<std::pair<std::string, std::string>, std::set<std::string>> permisos;
    void cargarPermisos();
    bool autorizado(const std::string& ruta, const std::string& metodo,
                    const std::string& rol) const;

    // Red y ciclo de vida
    bool iniciarRed();
    void cerrarRed();
    socket_t crearSocketServidor();
    void aceptarClientes();
    void atenderCliente(socket_t cliente);
    std::string leerPeticionCompleta(socket_t cliente);
    void enviarRespuesta(socket_t cliente, const std::string& respuesta);

    // HTTP
    std::string extraerMetodo(const std::string& peticion);
    std::string extraerRuta(const std::string& peticion);
    std::string extraerCuerpo(const std::string& peticion);
    std::string extraerContentType(const std::string& peticion);
    std::string extraerCookie(const std::string& peticion, const std::string& nombre);
    std::string normalizarRuta(std::string ruta);
    bool rutaSegura(const std::string& ruta);
    std::string obtenerMIME(const std::string& ruta);
    std::string construirRespuesta(int codigo, const std::string& mime, const std::string& cuerpo);
    std::string construirRespuestaConCookie(int codigo, const std::string& mime,
                                            const std::string& cuerpo,
                                            const std::string& setCookie);
    std::string construirRedireccion(const std::string& destino);

    // Aplicación
    std::string manejarAPI(const std::string& ruta, const std::string& metodo,
                           const std::string& cuerpo, const std::string& tipoContenido,
                           const std::string& sessionId);
    std::string servirArchivo(const std::string& ruta);
    std::string servirArchivoSubido(const std::string& ruta);
    std::string usuariosAJSON(const std::vector<std::unique_ptr<Usuario>>& usuarios);

    // Sesiones
    std::string generarSessionId();
    std::string crearSesion(const std::string& usuario, const std::string& nombre,
                            const std::string& rol);
    bool validarSesion(const std::string& id, Sesion& salida);
    void eliminarSesion(const std::string& id);

    // Auxiliares
    std::string extraerValorJSON(const std::string& cuerpo, const std::string& clave);
    std::unique_ptr<Usuario> parsearUsuario(const std::string& cuerpo);
    std::string obtenerHoraActual();
    std::string leerArchivo(const std::string& ruta);
};

Servidor::Servidor(int puerto, std::string carpetaPublic, std::string rutaBD)
    : puerto(puerto), socketServidor(INVALID_SOCKET),
      carpetaPublic(std::move(carpetaPublic)), baseDatos(rutaBD),
      repoArchivos("data/uploads/", "data/uploads/index.txt"),
      redIniciada(false) {
    cargarPermisos();
}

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
        respuesta = manejarAPI(ruta, metodo, cuerpo, tipoContenido, sessionId);
    } else if (ruta == "/admin.html") {
        Sesion sesion;
        if (sessionId.empty() || !validarSesion(sessionId, sesion)) {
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
            respuesta = servirArchivoSubido(ruta);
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

// ==================== CAPA HTTP ====================

std::string Servidor::extraerMetodo(const std::string& peticion) {
    size_t finLinea = peticion.find("\r\n");
    std::string primera = peticion.substr(0, finLinea);
    size_t p = primera.find(' ');
    return (p != std::string::npos) ? primera.substr(0, p) : "";
}

std::string Servidor::extraerRuta(const std::string& peticion) {
    size_t finLinea = peticion.find("\r\n");
    std::string primera = peticion.substr(0, finLinea);

    size_t p1 = primera.find(' ');
    if (p1 == std::string::npos) return "/";

    size_t p2 = primera.find(' ', p1 + 1);
    if (p2 == std::string::npos) return "/";

    return primera.substr(p1 + 1, p2 - p1 - 1);
}

std::string Servidor::extraerCuerpo(const std::string& peticion) {
    size_t pos = peticion.find("\r\n\r\n");
    if (pos == std::string::npos) return "";
    return peticion.substr(pos + 4);
}

std::string Servidor::extraerContentType(const std::string& peticion) {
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

std::string Servidor::extraerCookie(const std::string& peticion, const std::string& nombre) {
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

std::string Servidor::normalizarRuta(std::string ruta) {
    size_t q = ruta.find('?');
    if (q != std::string::npos) ruta = ruta.substr(0, q);

    size_t h = ruta.find('#');
    if (h != std::string::npos) ruta = ruta.substr(0, h);

    if (ruta == "/" || ruta.empty()) ruta = "/index.html";

    return ruta;
}

bool Servidor::rutaSegura(const std::string& ruta) {
    return ruta.find("..") == std::string::npos;
}

std::string Servidor::obtenerMIME(const std::string& ruta) {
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

std::string Servidor::construirRespuesta(int codigo, const std::string& mime, const std::string& cuerpo) {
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

std::string Servidor::construirRespuestaConCookie(int codigo, const std::string& mime,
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

std::string Servidor::construirRedireccion(const std::string& destino) {
    return "HTTP/1.1 302 Found\r\n"
           "Location: " + destino + "\r\n"
           "Content-Length: 0\r\n"
           "Connection: close\r\n"
           "\r\n";
}

std::string Servidor::generarSessionId() {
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

std::string Servidor::crearSesion(const std::string& usuario, const std::string& nombre,
                                  const std::string& rol) {
    std::string id = generarSessionId();
    std::time_t ahora = std::time(nullptr);

    sesiones[id] = Sesion{usuario, nombre, rol, ahora, ahora, ahora + DURACION_SESION};
    return id;
}

bool Servidor::validarSesion(const std::string& id, Sesion& salida) {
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

void Servidor::eliminarSesion(const std::string& id) {
    sesiones.erase(id);
}

void Servidor::cargarPermisos() {
    auto add = [this](const std::string& ruta, const std::string& metodo,
                      std::initializer_list<std::string> roles) {
        permisos[{ruta, metodo}] = std::set<std::string>(roles);
    };

    // Rutas del ejercicio
    add("/api/eliminarUsuario", "DELETE", {"admin"});
    add("/api/calificaciones",  "GET",    {"admin", "maestro"});
    add("/api/calificaciones",  "POST",   {"admin", "maestro"});
    add("/api/perfil",          "GET",    {"admin", "maestro", "alumno"});

    // Gestión de usuarios: solo administradores
    add("/api/usuarios", "GET",    {"admin"});
    add("/api/usuarios", "POST",   {"admin"});
    add("/api/usuarios", "PUT",    {"admin"});
    add("/api/usuarios", "DELETE", {"admin"});

    // Rutas que se implementarán en actividades posteriores
    add("/api/archivos", "GET",  {"admin", "maestro", "alumno"});
    add("/api/subir",    "POST", {"admin", "maestro"});

    // Rutas existentes que deben seguir funcionando para cualquier sesión
    add("/api/menus",   "GET", {"admin", "maestro", "alumno"});
    add("/api/hola",    "GET", {"admin", "maestro", "alumno"});
    add("/api/hora",    "GET", {"admin", "maestro", "alumno"});
    add("/api/version", "GET", {"admin", "maestro", "alumno"});
    add("/api/status",  "GET", {"admin", "maestro", "alumno"});
}

bool Servidor::autorizado(const std::string& ruta, const std::string& metodo,
                          const std::string& rol) const {
    std::string rutaBase = ruta;
    if (ruta.rfind("/api/usuarios/", 0) == 0) {
        rutaBase = "/api/usuarios";
    }

    auto it = permisos.find({rutaBase, metodo});
    if (it == permisos.end()) {
        return false;
    }

    return it->second.count(rol) > 0;
}

std::string Servidor::usuariosAJSON(const std::vector<std::unique_ptr<Usuario>>& usuarios) {
    std::string json = "[";
    for (size_t i = 0; i < usuarios.size(); i++) {
        if (i > 0) json += ",";
        json += usuarios[i]->aJSON();
    }
    json += "]";
    return json;
}

// ==================== CAPA DE APLICACIÓN ====================

std::string Servidor::manejarAPI(const std::string& ruta, const std::string& metodo,
                                 const std::string& cuerpo, const std::string& tipoContenido,
                                 const std::string& sessionId) {
    bool esLogin = (ruta == "/api/login");

    Sesion sesionActual;
    bool autenticado = false;
    if (!sessionId.empty()) {
        autenticado = validarSesion(sessionId, sesionActual);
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

        std::string nuevoSessionId = crearSesion(encontrado->getUsuario(),
                                                 encontrado->getNombre(),
                                                 encontrado->getRol());

        std::string setCookie = "sessionId=" + nuevoSessionId
                              + "; Path=/; HttpOnly; SameSite=Lax; Max-Age="
                              + std::to_string(DURACION_SESION);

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
            eliminarSesion(sessionId);
            std::cout << "[LOGOUT] " << sessionId.substr(0, 8) << "...\n";
        }

        std::string setCookie = "sessionId=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0";
        return construirRespuestaConCookie(200, "application/json; charset=utf-8",
                                           "{\"ok\":true}", setCookie);
    }

    if (!autorizado(ruta, metodo, sesionActual.rol)) {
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

    return servirArchivo(ruta);
}


std::string Servidor::servirArchivoSubido(const std::string& ruta) {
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
    if (!fs::exists(rutaFisica) || !fs::is_regular_file(rutaFisica)) {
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

std::string Servidor::servirArchivo(const std::string& ruta) {
    if (!rutaSegura(ruta)) {
        return construirRespuesta(400, "text/plain; charset=utf-8",
                                  "Ruta no permitida");
    }

    std::string rutaDisco = carpetaPublic + ruta;
    if (!fs::exists(rutaDisco) || !fs::is_regular_file(rutaDisco)) {
        return construirRespuesta(404, "text/html; charset=utf-8",
                                  "<h1>404 Not Found</h1><p>Recurso no encontrado</p>");
    }

    std::string contenido = leerArchivo(rutaDisco);
    std::string mime = obtenerMIME(rutaDisco);

    std::cout << "[200] " << ruta << " (" << mime << ")\n";
    return construirRespuesta(200, mime, contenido);
}

// ==================== AUXILIARES ====================

std::string Servidor::extraerValorJSON(const std::string& cuerpo, const std::string& clave) {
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

std::unique_ptr<Usuario> Servidor::parsearUsuario(const std::string& cuerpo) {
    std::string nombre = extraerValorJSON(cuerpo, "nombre");
    std::string usuario = extraerValorJSON(cuerpo, "usuario");
    std::string contrasena = extraerValorJSON(cuerpo, "contrasena");
    std::string rol = extraerValorJSON(cuerpo, "rol");

    if (rol == "alumno") {
        return std::make_unique<Alumno>(nombre, usuario, contrasena, "", "");
    }
    if (rol == "maestro") {
        return std::make_unique<Maestro>(nombre, usuario, contrasena, "", "");
    }
    if (rol == "admin") {
        return std::make_unique<Administrador>(nombre, usuario, contrasena, "");
    }

    return nullptr;
}

std::string Servidor::obtenerHoraActual() {
    std::time_t ahora = std::time(nullptr);
    std::tm* t = std::localtime(&ahora);
    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", t);
    return std::string(buffer);
}

std::string Servidor::leerArchivo(const std::string& ruta) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo.is_open()) return "";

    return std::string((std::istreambuf_iterator<char>(archivo)),
                       std::istreambuf_iterator<char>());
}

// ==================== MAIN ====================

int main() {
    Servidor servidor(PUERTO, "public", "data/sistema.db");
    servidor.iniciar();
    return 0;
}
