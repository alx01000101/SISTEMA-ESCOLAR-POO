#pragma once

#include <string>

std::string escaparJSON(const std::string& s);
std::string extraerValorJSON(const std::string& cuerpo, const std::string& clave);
std::string obtenerHoraActual();
std::string leerArchivo(const std::string& ruta);
