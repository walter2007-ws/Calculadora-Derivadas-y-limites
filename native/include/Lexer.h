#pragma once
#include <vector>
#include <string>
#include "Token.h"


namespace calculo{
    class Lexer{
    public:
        explicit Lexer(std::string entrada);
        std::vector<Token> tokenizar();
    private:
        std::string entrada_;
        size_t pos_=0;

        Token leerNumero();
        Token leerPalabra();
        bool esFuncion(const std::string& palabra) const;
        bool necesitaMultiplicacion(const Token& anterior, const Token& actual) const;
    };
}
