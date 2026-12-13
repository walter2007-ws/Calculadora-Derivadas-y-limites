#pragma once
#include <memory>
#include <string>

namespace calculo{
    enum class TipoNodo {
        Numero,
        Variable,
        Suma,
        Resta,
        Multiplicacion,
        Division,
        Potencia,
        Negativo,   
        Funcion     
    };

    struct Nodo;
    using NodoPtr = std::shared_ptr<Nodo>;

    struct Nodo {
        TipoNodo tipo;
        double valor = 0.0;      
        std::string funcion;     
        NodoPtr izq;             
        NodoPtr der;             

        explicit Nodo(TipoNodo t) : tipo(t) {}
    };

    NodoPtr crearNumero(double valor);
    NodoPtr crearVariable();
    NodoPtr crearBinario(TipoNodo tipo, NodoPtr izq, NodoPtr der);
    NodoPtr crearNegativo(NodoPtr hijo);
    NodoPtr crearFuncion(const std::string& nombre, NodoPtr argumento);
} 
