#pragma once

#include <string>

std::string extraerMetodo(const std::string& peticion);
std::string extraerRuta(const std::string& peticion);
std::string extraerCuerpo(const std::string& peticion);
std::string extraerContentType(const std::string& peticion);
std::string extraerCookie(const std::string& peticion, const std::string& nombre);
std::string normalizarRuta(std::string ruta);
bool rutaSegura(const std::string& ruta);
std::string obtenerMIME(const std::string& ruta);
std::string construirRespuesta(int codigo, const std::string& mime,
                               const std::string& cuerpo);
std::string construirRespuestaConCookie(int codigo, const std::string& mime,
                                        const std::string& cuerpo,
                                        const std::string& setCookie);
std::string construirRedireccion(const std::string& destino);
