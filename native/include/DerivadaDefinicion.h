#pragma once
#include <string>
#include <vector>
#include "Nodo.h"

namespace calculo {

    struct PasoLimite {
        double h;          
        double cociente;   
    };

    struct ResultadoDefinicion {
        double x0 = 0.0;
        double fx0 = 0.0;
        std::vector<PasoLimite> derecha;    
        std::vector<PasoLimite> izquierda;   
        bool existe = false;
        double valor = 0.0;                 
        std::string motivo;                  
    };
    
    ResultadoDefinicion derivadaPorDefinicion(const NodoPtr& f, double x0, int pasos = 7);
    std::string formatear(const ResultadoDefinicion& r);
}