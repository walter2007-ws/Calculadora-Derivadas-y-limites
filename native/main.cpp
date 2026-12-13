#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include "include/Utilidades.h"
#include "include/Evaluador.h"
#include "include/Derivada.h"
#include "include/DerivadaDefinicion.h"

using namespace calculo;

int main() {
    std::vector<std::string> casos = {
        "x^3 + 2x", "3x^2", "x*sin(x)", "1/x", "sin(x^2)", "2^x", "x^x",
        "e^x", "ln(x)", "log(x)", "ln(x)/ln(2)",
        "tg(x)", "cotg(x)", "sen(x)",
        "arcsin(x)", "arccos(x)", "arctg(x)", "arccot(x)",
        "2pi", "sqrt(x)", "abs(x)"
    };

    const double h = 1e-6, x0 = 0.5;
    std::cout << "=== Derivada simbolica vs numerica en x = " << x0 << " ===\n";
    for (const std::string& c : casos) {
        try {
            NodoPtr f = parsearTexto(c);
            NodoPtr d = derivar(f);
            double aprox  = (evaluar(f, x0 + h) - evaluar(f, x0 - h)) / (2 * h);
            double exacta = evaluar(d, x0);
            std::cout << c << "  =>  " << aTexto(d)
                      << "   (aprox " << aprox << ", exacta " << exacta << ")\n";
        } catch (const std::exception& e) {
            std::cout << c << "  =>  ERROR: " << e.what() << "\n";
        }
    }

    std::cout << "\n=== Derivada por definicion ===\n";
    std::cout << formatear(derivadaPorDefinicion(parsearTexto("x^3 + 2x"), 0.5));
    std::cout << "\n(simbolica: " << evaluar(derivar(parsearTexto("x^3 + 2x")), 0.5) << ")\n";

    std::cout << "\n=== Caso donde NO existe: abs(x) en 0 ===\n";
    std::cout << formatear(derivadaPorDefinicion(parsearTexto("abs(x)"), 0.0));

    return 0;
}