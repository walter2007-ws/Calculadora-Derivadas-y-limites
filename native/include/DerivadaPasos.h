#pragma once
#include <string>
#include <vector>
#include "Nodo.h"

namespace calculo {
    struct Paso {
        int nivel;
        std::string tipo;
        std::string texto;
        std::string latex;
    };

    struct Derivacion {
        std::vector<Paso> pasos;
        NodoPtr crudo;         
        NodoPtr simplificado;  
    };

    Derivacion derivarConPasos(const NodoPtr& f);
    std::string formatearPasos(const Derivacion& d);
}