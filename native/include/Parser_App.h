#pragma once
#include <string>
#include <vector>
#include "Token.h"
#include "Nodo.h"

namespace calculo {

    class Parser {
    public:
        explicit Parser(std::vector<Token> tokens);
        NodoPtr parsear();

    private:
        std::vector<Token> tokens_;
        size_t pos_ = 0;

        const Token& actual() const;
        void avanzar();
        bool esOperador(const std::string& op) const;
        void esperarParentesisDer();

        NodoPtr expresion();
        NodoPtr termino();
        NodoPtr unario();
        NodoPtr potencia();
        NodoPtr primario();
    };

}