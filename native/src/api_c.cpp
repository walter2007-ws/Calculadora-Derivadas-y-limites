#include "../include/Utilidades.h"
#include "../include/Evaluador.h"
#include "../include/Derivada.h"
#include "../include/DerivadaDefinicion.h"
#include "../include/DerivadaPasos.h"
#include "../include/Latex.h"
#include "../include/Limites.h"
#include "../include/LimitePasos.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <limits>
#include <string>

#if defined(_WIN32)
  #define API extern "C" __declspec(dllexport)
#else
  #define API extern "C" __attribute__((visibility("default"))) __attribute__((used))
#endif

using namespace calculo;

static thread_local std::string g_error;

static char* copiar(const std::string& s) {
    char* p = static_cast<char*>(std::malloc(s.size() + 1));
    if (p) std::memcpy(p, s.c_str(), s.size() + 1);
    return p;
}

API char* calc_derivar(const char* expr) {
    try {
        g_error.clear();
        return copiar(aTexto(derivar(parsearTexto(expr))));
    } catch (const std::exception& e) {
        g_error = e.what();
        return nullptr;
    }
}

API char* calc_definicion(const char* expr, double x0) {
    try {
        g_error.clear();
        return copiar(formatear(derivadaPorDefinicion(parsearTexto(expr), x0)));
    } catch (const std::exception& e) {
        g_error = e.what();
        return nullptr;
    }
}

// Limite de f(x) cuando x -> a.
// lado: -1 = izquierda, 0 = ambos lados, 1 = derecha (se ignora si a es +-inf).
API char* calc_limite(const char* expr, double a, int lado) {
    try {
        g_error.clear();
        const Lado l = lado < 0 ? Lado::Izquierdo
                     : lado > 0 ? Lado::Derecho
                                : Lado::Ambos;
        return copiar(formatearLimite(calcularLimite(parsearTexto(expr), a, l)));
    } catch (const std::exception& e) {
        g_error = e.what();
        return nullptr;
    }
}

API char* calc_limite_pasos(const char* expr, double a) {
    try {
        g_error.clear();
        std::string s;
        if (std::isinf(a)) s = limiteInfinitoPasos(parsearTexto(expr), a > 0 ? 1 : -1);
        return copiar(s);
    } catch (const std::exception& e) {
        g_error = e.what();
        return nullptr;
    }
}

API char* calc_pasos(const char* expr) {
    try {
        g_error.clear();
        return copiar(formatearPasos(derivarConPasos(parsearTexto(expr))));
    } catch (const std::exception& e) {
        g_error = e.what();
        return nullptr;
    }
}

// La funcion tal como se escribio, en LaTeX (para la vista previa en vivo).
API char* calc_latex(const char* expr) {
    try {
        g_error.clear();
        return copiar(aLatex(parsearTexto(expr)));
    } catch (const std::exception& e) {
        g_error = e.what();
        return nullptr;
    }
}

// La derivada simplificada, en LaTeX.
API char* calc_derivada_latex(const char* expr) {
    try {
        g_error.clear();
        return copiar(aLatex(derivar(parsearTexto(expr))));
    } catch (const std::exception& e) {
        g_error = e.what();
        return nullptr;
    }
}

API double calc_evaluar(const char* expr, double x) {
    try {
        g_error.clear();
        return evaluar(parsearTexto(expr), x);
    } catch (const std::exception& e) {
        g_error = e.what();
        return std::numeric_limits<double>::quiet_NaN();
    }
}

API const char* calc_error() { return g_error.c_str(); }
API void calc_liberar(char* p) { std::free(p); }
