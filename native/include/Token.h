#pragma once
#include <string>
#include <utility>

namespace calculo{
    enum class tipoToken{
        Numero,
        Variable,
        Operador,
        Funcion,
        ParentesisIzq,
        ParentesisDer,
        Fin
    };

    struct Token{
        tipoToken tipo;
        std::string texto;
        double valor;

        Token(tipoToken t, std::string txt="", double v=0.0)
            : tipo(t),texto(std::move(txt)),valor(v){}
    };

    inline std::string nombreTipo(tipoToken t) {
    switch (t) {
        case tipoToken::Numero:        return "Numero";
        case tipoToken::Variable:      return "Variable";
        case tipoToken::Operador:      return "Operador";
        case tipoToken::Funcion:       return "Funcion";
        case tipoToken::ParentesisIzq: return "ParentesisIzq";
        case tipoToken::ParentesisDer: return "ParentesisDer";
        case tipoToken::Fin:           return "Fin";
    }
    return "Desconocido";
}
}



