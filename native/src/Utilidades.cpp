#include "../include/Utilidades.h"
#include "../include/Lexer.h"
#include "../include/Parser_App.h"
#include <sstream>
#include <iomanip>

namespace calculo {
    std::string aTexto(const NodoPtr& n) {
        switch (n->tipo) {
            case TipoNodo::Numero: {
                std::ostringstream ss;
                ss << std::setprecision(10) << n->valor;
                return ss.str();
            }
            case TipoNodo::Variable:       return "x";
            case TipoNodo::Suma:           return "(" + aTexto(n->izq) + " + " + aTexto(n->der) + ")";
            case TipoNodo::Resta:          return "(" + aTexto(n->izq) + " - " + aTexto(n->der) + ")";
            case TipoNodo::Multiplicacion: return "(" + aTexto(n->izq) + " * " + aTexto(n->der) + ")";
            case TipoNodo::Division:       return "(" + aTexto(n->izq) + " / " + aTexto(n->der) + ")";
            case TipoNodo::Potencia:       return "(" + aTexto(n->izq) + " ^ " + aTexto(n->der) + ")";
            case TipoNodo::Negativo:       return "-(" + aTexto(n->izq) + ")";
            case TipoNodo::Funcion:        return n->funcion + "(" + aTexto(n->izq) + ")";
        }
        return "?";
    }

    NodoPtr parsearTexto(const std::string& expresion) {
        Lexer lexer(expresion);
        Parser parser(lexer.tokenizar());
        return parser.parsear();
    }
} 