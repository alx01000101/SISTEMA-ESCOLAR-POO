#pragma once

#include <string>

std::string extraerBoundary(const std::string& tipoContenido);
bool parsearMultipart(const std::string& cuerpo, const std::string& boundary,
                      std::string& nombreArchivo, std::string& mime,
                      std::string& contenido);
