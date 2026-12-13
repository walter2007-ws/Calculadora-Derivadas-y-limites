#pragma once
#include <string>
#include "Nodo.h"

namespace calculo {

    enum class Lado { Izquierdo, Derecho, Ambos };

    enum class TipoLimite {
        Finito,         // el límite vale un número
        MasInfinito,    // tiende a +inf
        MenosInfinito,  // tiende a -inf
        Indefinido,     // f no está definida cerca del punto (por ese lado)
        NoExiste        // oscila, o los lados no coinciden
    };

    struct ResultadoLimite {
        TipoLimite tipo = TipoLimite::NoExiste;
        double valor = 0.0;
        std::string veredicto;  // "L = 2", "L = +∞", "NO existe"
        std::string motivo;     // una frase que explica el veredicto
        std::string tabla;      // aproximaciones numéricas (texto monoespaciado)
    };

    // Límite de f(x) cuando x -> a.
    // `a` puede ser +-infinito (std::numeric_limits<double>::infinity());
    // en ese caso `lado` se ignora.
    ResultadoLimite calcularLimite(const NodoPtr& f, double a, Lado lado);

    // Texto listo para la interfaz:
    //   <tabla>
    //
    //   Resultado: <veredicto>
    //   <motivo>
    std::string formatearLimite(const ResultadoLimite& r);
}