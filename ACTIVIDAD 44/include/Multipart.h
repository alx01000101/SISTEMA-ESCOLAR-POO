/**
 * @file Multipart.h
 * @brief Simplified multipart/form-data parsing for file uploads.
 */

#pragma once

#include <string>

/**
 * @brief Extracts the boundary value from a multipart Content-Type header.
 * @param tipoContenido Full Content-Type value.
 * @return The boundary without quotes, or an empty string.
 */
std::string extraerBoundary(const std::string& tipoContenido);
/**
 * @brief Finds the first file part in a multipart body.
 * @param cuerpo Complete request body.
 * @param boundary Boundary value extracted from the header.
 * @param[out] nombreArchivo Original filename declared by the client.
 * @param[out] mime Client-declared MIME type.
 * @param[out] contenido Raw file bytes.
 * @return true when a file part with a non-empty filename was found.
 */
bool parsearMultipart(const std::string& cuerpo, const std::string& boundary,
                      std::string& nombreArchivo, std::string& mime,
                      std::string& contenido);
