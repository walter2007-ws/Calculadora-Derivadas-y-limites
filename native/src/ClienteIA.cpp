#include "../include/ClienteIA.h"
#include "../lib/json.hpp"
#include <algorithm>
#include <cctype>
#include <stdexcept>

using json = nlohmann::json;

namespace calculo {

    static const char* PROMPT_SISTEMA =
        "Eres un OCR matematico. Se te da la imagen de UNA funcion de x. "
        "Responde SOLO con la expresion en texto plano, sin explicaciones, sin LaTeX, "
        "sin comillas y sin 'f(x)='. Sintaxis permitida: variable x, numeros, "
        "+ - * / ^, parentesis, constantes pi y e, y las funciones "
        "sin cos tan cot asin acos atan acot ln log exp sqrt abs. "
        "Escribe la multiplicacion explicita con * y las raices como sqrt(...). "
        "Si la imagen no contiene una funcion legible, responde exactamente: ERROR";

    static std::string limpiar(std::string s) {
        s.erase(std::remove(s.begin(), s.end(), '`'), s.end());
        auto noEspacio = [](unsigned char c) { return !std::isspace(c); };
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), noEspacio));
        s.erase(std::find_if(s.rbegin(), s.rend(), noEspacio).base(), s.end());
        size_t igual = s.find('=');
        if (igual != std::string::npos) s = s.substr(igual + 1);
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), noEspacio));
        return s;
    }

    ClienteIA::ClienteIA(ConfigIA config, TransporteHttp transporte)
        : config_(std::move(config)), transporte_(std::move(transporte)) {}

    std::string ClienteIA::imagenAExpresion(const std::string& imagenBase64,
                                            const std::string& mediaType) const {
        json cuerpo = {
            {"model", config_.modelo},
            {"max_tokens", config_.maxTokens},
            {"system", PROMPT_SISTEMA},
            {"messages", json::array({
                {
                    {"role", "user"},
                    {"content", json::array({
                        {
                            {"type", "image"},
                            {"source", {
                                {"type", "base64"},
                                {"media_type", mediaType},
                                {"data", imagenBase64}
                            }}
                        },
                        {
                            {"type", "text"},
                            {"text", "Transcribe la funcion."}
                        }
                    })}
                }
            })}
        };

        Cabeceras cabeceras = {
            {"content-type", "application/json"},
            {"anthropic-version", "2023-06-01"}
        };
        if (!config_.apiKey.empty())
            cabeceras.push_back({"x-api-key", config_.apiKey});

        RespuestaHttp r = transporte_(config_.url, cabeceras, cuerpo.dump());

        json resp = json::parse(r.cuerpo, nullptr, false);
        if (resp.is_discarded())
            throw std::runtime_error("Respuesta del servidor no es JSON valido (HTTP " +
                                     std::to_string(r.estado) + ")");

        if (r.estado != 200) {
            std::string msg = "Error del servidor (HTTP " + std::to_string(r.estado) + ")";
            if (resp.contains("error") && resp["error"].contains("message"))
                msg += ": " + resp["error"]["message"].get<std::string>();
            throw std::runtime_error(msg);
        }

        std::string texto;
        for (const auto& bloque : resp.value("content", json::array()))
            if (bloque.value("type", "") == "text")
                texto += bloque.value("text", "");

        texto = limpiar(texto);
        if (texto.empty() || texto == "ERROR")
            throw std::runtime_error("No se pudo leer una funcion en la imagen");
        return texto;
    }

    std::string aBase64(const std::vector<unsigned char>& d) {
        static const char* tabla =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string out;
        out.reserve((d.size() + 2) / 3 * 4);
        size_t i = 0;
        for (; i + 2 < d.size(); i += 3) {
            unsigned n = (d[i] << 16) | (d[i + 1] << 8) | d[i + 2];
            out += tabla[(n >> 18) & 63]; out += tabla[(n >> 12) & 63];
            out += tabla[(n >> 6) & 63];  out += tabla[n & 63];
        }
        if (i + 1 == d.size()) {
            unsigned n = d[i] << 16;
            out += tabla[(n >> 18) & 63]; out += tabla[(n >> 12) & 63]; out += "==";
        } else if (i + 2 == d.size()) {
            unsigned n = (d[i] << 16) | (d[i + 1] << 8);
            out += tabla[(n >> 18) & 63]; out += tabla[(n >> 12) & 63];
            out += tabla[(n >> 6) & 63];  out += '=';
        }
        return out;
    }
}