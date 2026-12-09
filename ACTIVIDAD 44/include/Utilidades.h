/**
 * @file Utilidades.h
 * @brief Small shared helpers for JSON, time and file reads.
 */

#pragma once

#include <string>

/**
 * @brief Escapes a string for inclusion in a JSON value.
 */
std::string escaparJSON(const std::string& s);
/**
 * @brief Extracts a flat string or scalar value from a JSON object.
 * @param cuerpo JSON text.
 * @param clave Key to search.
 * @return The value, or an empty string when it is not present.
 */
std::string extraerValorJSON(const std::string& cuerpo, const std::string& clave);
std::string obtenerHoraActual();
/**
 * @brief Reads a complete file in binary mode.
 */
std::string leerArchivo(const std::string& ruta);
