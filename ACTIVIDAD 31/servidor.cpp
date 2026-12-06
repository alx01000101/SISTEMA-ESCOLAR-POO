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
#include <vector>
#include <ctime>
#include <cctype>

const int PUERTO = 8080;
const std::string CARPETA_PUBLICA = "public";
const std::string ARCHIVO_DATOS = "data/usuarios.txt";

struct DatosAlumno {
    std::string nombre;
    int edad = 0;
    std::string matricula;
    bool valido = false;
};

struct Alumno {
    std::string nombre;
    int edad;
    std::string matricula;
};

std::vector<Alumno> alumnos;

void cargarAlumnos() {
    alumnos.clear();

    std::ifstream archivo(ARCHIVO_DATOS);
    if (!archivo.is_open()) {
        std::cout << "[DATA] No hay archivo previo. Arrancando vacío.\n";
        return;
    }

    std::string linea;
    while (std::getline(archivo, linea)) {
        if (linea.empty()) continue;

        std::stringstream ss(linea);
        std::string nombre, edadStr, matricula;

        std::getline(ss, nombre,    '|');
        std::getline(ss, edadStr,   '|');
        std::getline(ss, matricula, '|');

        if (nombre.empty() || edadStr.empty() || matricula.empty()) {
            std::cerr << "[DATA] Línea inválida ignorada: " << linea << "\n";
            continue;
        }

        try {
            int edad = std::stoi(edadStr);
            alumnos.push_back({nombre, edad, matricula});
        } catch (...) {
            std::cerr << "[DATA] Edad no numérica en: " << linea << "\n";
        }
    }

    archivo.close();
    std::cout << "[DATA] " << alumnos.size() << " alumnos cargados.\n";
}

bool guardarAlumnos() {
    std::ofstream archivo(ARCHIVO_DATOS);
    if (!archivo.is_open()) {
        std::cerr << "[DATA] No se pudo abrir " << ARCHIVO_DATOS << " para escritura\n";
        return false;
    }

    for (const auto& a : alumnos) {
        archivo << a.nombre << "|" << a.edad << "|" << a.matricula << "\n";
    }

    archivo.close();
    return true;
}

int buscarPorMatricula(const std::string& matricula) {
    for (size_t i = 0; i < alumnos.size(); i++) {
        if (alumnos[i].matricula == matricula) return (int)i;
    }
    return -1;
}

std::string escapingJSON(const std::string& s) {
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

std::string alumnosAJSON() {
    std::string json = "[";
    for (size_t i = 0; i < alumnos.size(); i++) {
        if (i > 0) json += ",";
        const auto& a = alumnos[i];
        json += "{";
        json += "\"nombre\":\""    + escapingJSON(a.nombre)    + "\",";
        json += "\"edad\":"        + std::to_string(a.edad)    + ",";
        json += "\"matricula\":\"" + escapingJSON(a.matricula) + "\"";
        json += "}";
    }
    json += "]";
    return json;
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
        case 403: estado = "403 Forbidden"; break;
        case 404: estado = "404 Not Found"; break;
        case 405: estado = "405 Method Not Allowed"; break;
        case 409: estado = "409 Conflict"; break;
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

std::string leerPeticionCompleta(socket_t cliente) {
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

std::string extraerCuerpo(const std::string& peticion) {
    size_t pos = peticion.find("\r\n\r\n");
    if (pos == std::string::npos) return "";
    return peticion.substr(pos + 4);
}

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

std::string normalizarRuta(std::string ruta) {
    size_t q = ruta.find('?');
    if (q != std::string::npos) ruta = ruta.substr(0, q);

    size_t h = ruta.find('#');
    if (h != std::string::npos) ruta = ruta.substr(0, h);

    if (ruta == "/" || ruta.empty()) ruta = "/index.html";

    return ruta;
}

bool rutaSegura(const std::string& ruta) {
    return ruta.find("..") == std::string::npos;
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

DatosAlumno parsearAlumno(const std::string& cuerpo) {
    DatosAlumno d;
    d.nombre    = extraerValorJSON(cuerpo, "nombre");
    d.matricula = extraerValorJSON(cuerpo, "matricula");

    std::string edadStr = extraerValorJSON(cuerpo, "edad");
    try { d.edad = std::stoi(edadStr); } catch (...) { d.edad = 0; }

    d.valido = !d.nombre.empty() && !d.matricula.empty() && d.edad > 0;
    return d;
}

std::string obtenerHoraActual() {
    std::time_t ahora = std::time(nullptr);
    std::tm* t = std::localtime(&ahora);
    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", t);
    return std::string(buffer);
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "Error al inicializar Winsock" << std::endl;
        return 1;
    }
#endif

    socket_t servidor = socket(AF_INET, SOCK_STREAM, 0);
    if (servidor == INVALID_SOCKET) {
        std::cerr << "Error al crear el socket" << std::endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    sockaddr_in direccion{};
    direccion.sin_family = AF_INET;
    direccion.sin_addr.s_addr = INADDR_ANY;
    direccion.sin_port = htons(PUERTO);

    if (::bind(servidor, (struct sockaddr*)&direccion, sizeof(direccion)) != 0) {
        std::cerr << "Error en bind (¿puerto ocupado?)" << std::endl;
        CLOSE_SOCKET(servidor);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (listen(servidor, 10) != 0) {
        std::cerr << "Error en listen" << std::endl;
        CLOSE_SOCKET(servidor);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    cargarAlumnos();
    std::cout << "Servidor escuchando en http://localhost:" << PUERTO << std::endl;

    while (true) {
        sockaddr_in clienteDir{};
#ifdef _WIN32
        int tam = sizeof(clienteDir);
#else
        socklen_t tam = sizeof(clienteDir);
#endif

        socket_t cliente = accept(servidor, (struct sockaddr*)&clienteDir, &tam);
        if (cliente == INVALID_SOCKET) {
            std::cerr << "Error en accept" << std::endl;
            continue;
        }

        std::string peticion = leerPeticionCompleta(cliente);
        if (peticion.empty()) {
            CLOSE_SOCKET(cliente);
            continue;
        }

        std::string metodo = extraerMetodo(peticion);
        std::string ruta = normalizarRuta(extraerRuta(peticion));
        std::string cuerpo = extraerCuerpo(peticion);

        std::cout << "[REQ] " << metodo << " " << ruta << std::endl;

        if (!rutaSegura(ruta)) {
            std::string cuerpoErr = "Ruta no permitida";
            std::string resp = construirRespuesta(400, "text/plain; charset=utf-8", cuerpoErr);
            send(cliente, resp.c_str(), resp.size(), 0);
            CLOSE_SOCKET(cliente);
            continue;
        }

        // Endpoint GET /api/alumnos para devolver JSON
        if (ruta == "/api/alumnos" && metodo == "GET") {
            std::string json = alumnosAJSON();
            std::cout << "[GET] /api/alumnos → " << alumnos.size() << " registros\n";
            std::string resp = construirRespuesta(200, "application/json; charset=utf-8", json);
            send(cliente, resp.c_str(), resp.size(), 0);
            CLOSE_SOCKET(cliente);
            continue;
        }

        // Endpoint POST /api/alumnos
        if (ruta == "/api/alumnos" && metodo == "POST") {
            DatosAlumno d = parsearAlumno(cuerpo);

            if (!d.valido) {
                std::string respErr = construirRespuesta(400, "application/json; charset=utf-8",
                                                         "{\"error\":\"Datos inválidos\"}");
                send(cliente, respErr.c_str(), respErr.size(), 0);
                CLOSE_SOCKET(cliente);
                continue;
            }

            if (buscarPorMatricula(d.matricula) != -1) {
                std::string respDup = construirRespuesta(409, "application/json; charset=utf-8",
                                                         "{\"error\":\"Matrícula duplicada\"}");
                send(cliente, respDup.c_str(), respDup.size(), 0);
                CLOSE_SOCKET(cliente);
                continue;
            }

            Alumno nuevo{d.nombre, d.edad, d.matricula};
            alumnos.push_back(nuevo);

            if (!guardarAlumnos()) {
                alumnos.pop_back();
                std::string respErr = construirRespuesta(500, "application/json; charset=utf-8",
                                                         "{\"error\":\"Error al guardar\"}");
                send(cliente, respErr.c_str(), respErr.size(), 0);
                CLOSE_SOCKET(cliente);
                continue;
            }

            std::cout << "[POST] Alumno guardado: " << d.nombre << " (" << d.matricula << ")\n";

            std::string json = "{\"nombre\":\""    + escapingJSON(nuevo.nombre)    + "\","
                             + "\"edad\":"        + std::to_string(nuevo.edad)     + ","
                             + "\"matricula\":\"" + escapingJSON(nuevo.matricula) + "\"}";
            std::string resp = construirRespuesta(201, "application/json; charset=utf-8", json);
            send(cliente, resp.c_str(), resp.size(), 0);
            CLOSE_SOCKET(cliente);
            continue;
        }

        // Endpoint PUT /api/alumnos/{matricula}
        if (ruta.rfind("/api/alumnos/", 0) == 0 && metodo == "PUT") {
            std::string matricula = ruta.substr(13);
            int idx = buscarPorMatricula(matricula);

            if (idx == -1) {
                std::string respErr = construirRespuesta(404, "application/json; charset=utf-8",
                                                         "{\"error\":\"Alumno no encontrado\"}");
                send(cliente, respErr.c_str(), respErr.size(), 0);
                CLOSE_SOCKET(cliente);
                continue;
            }

            DatosAlumno d = parsearAlumno(cuerpo);

            if (!d.valido) {
                std::string respErr = construirRespuesta(400, "application/json; charset=utf-8",
                                                         "{\"error\":\"Datos inválidos\"}");
                send(cliente, respErr.c_str(), respErr.size(), 0);
                CLOSE_SOCKET(cliente);
                continue;
            }

            Alumno respaldo = alumnos[idx];
            alumnos[idx].nombre = d.nombre;
            alumnos[idx].edad   = d.edad;

            if (!guardarAlumnos()) {
                alumnos[idx] = respaldo;
                std::string respErr = construirRespuesta(500, "application/json; charset=utf-8",
                                                         "{\"error\":\"Error al guardar\"}");
                send(cliente, respErr.c_str(), respErr.size(), 0);
                CLOSE_SOCKET(cliente);
                continue;
            }

            std::string json = "{\"nombre\":\""    + escapingJSON(alumnos[idx].nombre)    + "\","
                             + "\"edad\":"        + std::to_string(alumnos[idx].edad)      + ","
                             + "\"matricula\":\"" + escapingJSON(alumnos[idx].matricula) + "\"}";
            std::string resp = construirRespuesta(200, "application/json; charset=utf-8", json);
            send(cliente, resp.c_str(), resp.size(), 0);
            CLOSE_SOCKET(cliente);
            continue;
        }

        // Endpoint DELETE /api/alumnos/{matricula}
        if (ruta.rfind("/api/alumnos/", 0) == 0 && metodo == "DELETE") {
            std::string matricula = ruta.substr(13);
            int idx = buscarPorMatricula(matricula);

            if (idx == -1) {
                std::string respErr = construirRespuesta(404, "application/json; charset=utf-8",
                                                         "{\"error\":\"Alumno no encontrado\"}");
                send(cliente, respErr.c_str(), respErr.size(), 0);
                CLOSE_SOCKET(cliente);
                continue;
            }

            Alumno respaldo = alumnos[idx];
            alumnos.erase(alumnos.begin() + idx);

            if (!guardarAlumnos()) {
                alumnos.insert(alumnos.begin() + idx, respaldo);
                std::string respErr = construirRespuesta(500, "application/json; charset=utf-8",
                                                         "{\"error\":\"Error al guardar\"}");
                send(cliente, respErr.c_str(), respErr.size(), 0);
                CLOSE_SOCKET(cliente);
                continue;
            }

            std::cout << "[DELETE] Alumno eliminado: " << matricula << "\n";

            std::string resp = construirRespuesta(200, "application/json; charset=utf-8",
                                                  "{\"ok\":true}");
            send(cliente, resp.c_str(), resp.size(), 0);
            CLOSE_SOCKET(cliente);
            continue;
        }

        // Endpoints API en C++
        if (ruta == "/api/hola") {
            std::string cuerpoRes = "Hola desde C++";
            std::string resp = construirRespuesta(200, "text/plain; charset=utf-8", cuerpoRes);
            send(cliente, resp.c_str(), resp.size(), 0);
            std::cout << "[200] /api/hola (text/plain)" << std::endl;
            CLOSE_SOCKET(cliente);
            continue;
        }
        else if (ruta == "/api/hora") {
            std::string cuerpoRes = obtenerHoraActual();
            std::string resp = construirRespuesta(200, "text/plain; charset=utf-8", cuerpoRes);
            send(cliente, resp.c_str(), resp.size(), 0);
            std::cout << "[200] /api/hora (text/plain)" << std::endl;
            CLOSE_SOCKET(cliente);
            continue;
        }
        else if (ruta == "/api/version") {
            std::string cuerpoRes = "v1.0.0";
            std::string resp = construirRespuesta(200, "text/plain; charset=utf-8", cuerpoRes);
            send(cliente, resp.c_str(), resp.size(), 0);
            std::cout << "[200] /api/version (text/plain)" << std::endl;
            CLOSE_SOCKET(cliente);
            continue;
        }
        else if (ruta == "/api/status") {
            std::string cuerpoRes = "OK";
            std::string resp = construirRespuesta(200, "text/plain; charset=utf-8", cuerpoRes);
            send(cliente, resp.c_str(), resp.size(), 0);
            std::cout << "[200] /api/status (text/plain)" << std::endl;
            CLOSE_SOCKET(cliente);
            continue;
        }

        std::string rutaDisco = CARPETA_PUBLICA + ruta;

        std::ifstream archivo(rutaDisco, std::ios::binary);
        if (!archivo.is_open()) {
            std::string cuerpoRes = "<h1>404 Not Found</h1><p>Recurso no encontrado</p>";
            std::string resp = construirRespuesta(404, "text/html; charset=utf-8", cuerpoRes);
            send(cliente, resp.c_str(), resp.size(), 0);
            CLOSE_SOCKET(cliente);
            continue;
        }

        std::string contenido((std::istreambuf_iterator<char>(archivo)), std::istreambuf_iterator<char>());
        std::string mime = obtenerMIME(rutaDisco);

        std::string resp = construirRespuesta(200, mime, contenido);
        send(cliente, resp.c_str(), resp.size(), 0);

        std::cout << "[200] " << ruta << " (" << mime << ")" << std::endl;
        CLOSE_SOCKET(cliente);
    }

    CLOSE_SOCKET(servidor);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}