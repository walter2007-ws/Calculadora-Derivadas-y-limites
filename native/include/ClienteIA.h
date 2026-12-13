#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace calculo {

    using Cabeceras = std::vector<std::pair<std::string, std::string>>;

    struct RespuestaHttp {
        int estado = 0;
        std::string cuerpo;
    };

    using TransporteHttp = std::function<RespuestaHttp(
        const std::string& url, const Cabeceras& cabeceras, const std::string& cuerpo)>;

    struct ConfigIA {
        std::string url = "https://api.anthropic.com/v1/messages";
        std::string apiKey;                       // vacio si usas tu propio backend
        std::string modelo = "claude-sonnet-5-5";
        int maxTokens = 300;
    };

    class ClienteIA {
    public:
        ClienteIA(ConfigIA config, TransporteHttp transporte);
        std::string imagenAExpresion(const std::string& imagenBase64,
                                     const std::string& mediaType) const;

    private:
        ConfigIA config_;
        TransporteHttp transporte_;
    };

    std::string aBase64(const std::vector<unsigned char>& datos);
}