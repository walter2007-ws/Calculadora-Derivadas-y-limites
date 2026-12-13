#include "../include/DerivadaDefinicion.h"
#include "../include/Evaluador.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace calculo {

    static bool converge(const std::vector<PasoLimite>& v, double& limite) {
        if (v.size() < 2) return false;
        double a = v[v.size() - 2].cociente;
        double b = v.back().cociente;
        if (!std::isfinite(a) || !std::isfinite(b)) return false;
        limite = b;
        return std::fabs(a - b) <= 1e-4 * (1.0 + std::fabs(b));
    }

    ResultadoDefinicion derivadaPorDefinicion(const NodoPtr& f, double x0, int pasos) {
        pasos = std::max(pasos, 2);

        ResultadoDefinicion r;
        r.x0 = x0;
        r.fx0 = evaluar(f, x0);

        if (!std::isfinite(r.fx0)) {
            r.motivo = "f no esta definida en x0, no se puede derivar ahi";
            return r;
        }

        for (int k = 1; k <= pasos; ++k) {
            double h = std::pow(10.0, -k);
            r.derecha.push_back({ h, (evaluar(f, x0 + h) - r.fx0) / h });
            r.izquierda.push_back({ -h, (evaluar(f, x0 - h) - r.fx0) / (-h) });
        }

        double limDer = 0.0, limIzq = 0.0;
        bool cDer = converge(r.derecha, limDer);
        bool cIzq = converge(r.izquierda, limIzq);

        if (cDer && cIzq) {
            if (std::fabs(limDer - limIzq) <= 1e-4 * (1.0 + std::fabs(limDer))) {
                r.existe = true;
                r.valor = (limDer + limIzq) / 2.0;
                r.motivo = "Los limites laterales coinciden";
            } else {
                r.motivo = "Los limites laterales son distintos (punto anguloso): "
                           "derecha = " + std::to_string(limDer) +
                           ", izquierda = " + std::to_string(limIzq);
            }
        } else {
            r.motivo = "Algun limite lateral no converge (discontinuidad, "
                       "tangente vertical o f no definida cerca de x0)";
        }
        return r;
    }

    std::string formatear(const ResultadoDefinicion& r) {
        std::ostringstream ss;
        ss << std::setprecision(10);
        ss << "f'(x0) por definicion, x0 = " << r.x0 << ", f(x0) = " << r.fx0 << "\n\n";
        ss << std::left << std::setw(14) << "h (derecha)" << std::setw(18) << "cociente"
           << std::setw(14) << "h (izquierda)" << "cociente\n";
        for (size_t i = 0; i < r.derecha.size(); ++i) {
            ss << std::setw(14) << r.derecha[i].h << std::setw(18) << r.derecha[i].cociente
               << std::setw(14) << r.izquierda[i].h << r.izquierda[i].cociente << "\n";
        }
        ss << "\n";
        if (r.existe) ss << "Resultado: f'(" << r.x0 << ") = " << r.valor << "\n";
        else          ss << "Resultado: la derivada NO existe en x0\n";
        ss << r.motivo << "\n";
        return ss.str();
    }
}