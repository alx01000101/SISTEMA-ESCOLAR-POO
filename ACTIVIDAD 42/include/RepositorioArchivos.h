#pragma once

#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

std::string sanitizarNombreArchivo(const std::string& nombre);
std::string limpiarCampoIndice(const std::string& s);
std::string limpiarNombreCabecera(const std::string& s);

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
        std::filesystem::create_directories(this->carpeta, ec);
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
