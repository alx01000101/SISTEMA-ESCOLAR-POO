/**
 * @file HTTP.h
 * @brief Helpers for parsing requests and building HTTP responses.
 */

#pragma once

#include <string>

/**
 * @brief Extracts the HTTP method from a raw request.
 * @param peticion Raw HTTP request.
 * @return The method, or an empty string when the request line is malformed.
 */
std::string extraerMetodo(const std::string& peticion);
std::string extraerRuta(const std::string& peticion);
std::string extraerCuerpo(const std::string& peticion);
std::string extraerContentType(const std::string& peticion);
std::string extraerCookie(const std::string& peticion, const std::string& nombre);
std::string normalizarRuta(std::string ruta);
bool rutaSegura(const std::string& ruta);
/**
 * @brief Resolves the MIME type from a file extension.
 * @param ruta File name or path.
 * @return The MIME type, or application/octet-stream when unknown.
 */
std::string obtenerMIME(const std::string& ruta);
/**
 * @brief Builds a complete HTTP response with content length and close header.
 * @param codigo HTTP status code.
 * @param mime Content-Type value.
 * @param cuerpo Response body.
 * @return The serialized response.
 */
std::string construirRespuesta(int codigo, const std::string& mime,
                               const std::string& cuerpo);
std::string construirRespuestaConCookie(int codigo, const std::string& mime,
                                        const std::string& cuerpo,
                                        const std::string& setCookie);
std::string construirRedireccion(const std::string& destino);
