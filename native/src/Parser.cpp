#include "../include/Parser_App.h"
#include <stdexcept>
#include <utility>
#include <vector>

namespace calculo{
    Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

    NodoPtr Parser::parsear() {
        pos_ = 0;
        NodoPtr arbol = expresion();

        // Si sobran tokens, la expresion no era valida (ej: "2 3" o "x )")
        if (actual().tipo != tipoToken::Fin)
            throw std::runtime_error("Expresion invalida cerca de: " + actual().texto);

        return arbol;
    }

    const Token& Parser::actual() const {
        return tokens_[pos_];
    }

    void Parser::avanzar() {
        // Nunca se pasa del token Fin
        if (actual().tipo != tipoToken::Fin) pos_++;
    }

    bool Parser::esOperador(const std::string& op) const {
        return actual().tipo == tipoToken::Operador && actual().texto == op;
    }

    void Parser::esperarParentesisDer() {
        if (actual().tipo != tipoToken::ParentesisDer)
            throw std::runtime_error("Falta cerrar un parentesis ')'");
        avanzar();
    }

    // expresion -> termino (('+' | '-') termino)*
    NodoPtr Parser::expresion() {
        NodoPtr izq = termino();
        while (esOperador("+") || esOperador("-")) {
            bool esSuma = (actual().texto == "+");
            avanzar();
            NodoPtr der = termino();
            izq = crearBinario(esSuma ? TipoNodo::Suma : TipoNodo::Resta, izq, der);
        }
        return izq;
    }

    // termino -> unario (('*' | '/') unario)*
    NodoPtr Parser::termino() {
        NodoPtr izq = unario();
        while (esOperador("*") || esOperador("/")) {
            bool esMult = (actual().texto == "*");
            avanzar();
            NodoPtr der = unario();
            izq = crearBinario(esMult ? TipoNodo::Multiplicacion : TipoNodo::Division, izq, der);
        }
        return izq;
    }

    // unario -> '-' unario | potencia
    NodoPtr Parser::unario() {
        if (esOperador("-")) {
            avanzar();
            return crearNegativo(unario());
        }
        if (esOperador("+")) {
            avanzar();
            return unario();
        }
        return potencia();
    }

    // potencia -> primario ('^' unario)?
    NodoPtr Parser::potencia() {
        NodoPtr base = primario();
        if (esOperador("^")) {
            avanzar();
            NodoPtr exponente = unario();
            return crearBinario(TipoNodo::Potencia, base, exponente);
        }
        return base;
    }

    // primario -> Numero | Variable | Funcion '(' expresion ')' | '(' expresion ')'
    NodoPtr Parser::primario() {
        const Token& t = actual();

        if (t.tipo == tipoToken::Numero) {
            double valor = t.valor;
            avanzar();
            return crearNumero(valor);
        }

        if (t.tipo == tipoToken::Variable) {
            avanzar();
            return crearVariable();
        }

        if (t.tipo == tipoToken::Funcion) {
            std::string nombre = t.texto;
            avanzar();
            if (actual().tipo != tipoToken::ParentesisIzq)
                throw std::runtime_error("Se esperaba '(' despues de " + nombre);
            avanzar();
            NodoPtr argumento = expresion();
            esperarParentesisDer();
            return crearFuncion(nombre, argumento);
        }

        if (t.tipo == tipoToken::ParentesisIzq) {
            avanzar();
            NodoPtr interior = expresion();
            esperarParentesisDer();
            return interior;
        }

        std::string encontrado = (t.tipo == tipoToken::Fin) ? "el final de la expresion" : t.texto;
        throw std::runtime_error("Se esperaba un numero, 'x', una funcion o '(' pero se encontro " + encontrado);
    }
}
