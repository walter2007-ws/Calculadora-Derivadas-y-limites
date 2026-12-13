#include "../include/Nodo.h"
#include <utility>

namespace calculo {

    NodoPtr crearNumero(double valor) {
        auto nodo = std::make_shared<Nodo>(TipoNodo::Numero);
        nodo->valor = valor;
        return nodo;
    }

    NodoPtr crearVariable() {
        return std::make_shared<Nodo>(TipoNodo::Variable);
    }

    NodoPtr crearBinario(TipoNodo tipo, NodoPtr izq, NodoPtr der) {
        auto nodo = std::make_shared<Nodo>(tipo);
        nodo->izq = std::move(izq);
        nodo->der = std::move(der);
        return nodo;
    }

    NodoPtr crearNegativo(NodoPtr hijo) {
        auto nodo = std::make_shared<Nodo>(TipoNodo::Negativo);
        nodo->izq = std::move(hijo);
        return nodo;
    }

    NodoPtr crearFuncion(const std::string& nombre, NodoPtr argumento) {
        auto nodo = std::make_shared<Nodo>(TipoNodo::Funcion);
        nodo->funcion = nombre;
        nodo->izq = std::move(argumento);
        return nodo;
    }

}