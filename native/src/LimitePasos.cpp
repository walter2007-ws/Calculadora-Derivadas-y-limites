#include "../include/LimitePasos.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

namespace calculo {
namespace {

using Poly = std::vector<double>;   // Poly[k] = coeficiente de x^k

void recortar(Poly& p) {
    while (p.size() > 1 && std::fabs(p.back()) < 1e-12) p.pop_back();
}

Poly multiplicar(const Poly& a, const Poly& b) {
    Poly r(a.size() + b.size() - 1, 0.0);
    for (size_t i = 0; i < a.size(); ++i)
        for (size_t j = 0; j < b.size(); ++j) r[i + j] += a[i] * b[j];
    return r;
}

// Convierte el árbol en polinomio. false si no es un polinomio.
bool aPoly(const NodoPtr& n, Poly& out) {
    if (!n) return false;
    switch (n->tipo) {
        case TipoNodo::Numero:   out = {n->valor}; return true;
        case TipoNodo::Variable: out = {0.0, 1.0}; return true;
        case TipoNodo::Negativo: {
            Poly a; if (!aPoly(n->izq, a)) return false;
            for (double& c : a) c = -c;
            out = a; return true;
        }
        case TipoNodo::Suma:
        case TipoNodo::Resta: {
            Poly a, b;
            if (!aPoly(n->izq, a) || !aPoly(n->der, b)) return false;
            const double s = n->tipo == TipoNodo::Suma ? 1.0 : -1.0;
            out.assign(std::max(a.size(), b.size()), 0.0);
            for (size_t i = 0; i < a.size(); ++i) out[i] += a[i];
            for (size_t i = 0; i < b.size(); ++i) out[i] += s * b[i];
            return true;
        }
        case TipoNodo::Multiplicacion: {
            Poly a, b;
            if (!aPoly(n->izq, a) || !aPoly(n->der, b)) return false;
            out = multiplicar(a, b); return true;
        }
        case TipoNodo::Division: {   // solo división entre constante
            Poly a, b;
            if (!aPoly(n->izq, a) || !aPoly(n->der, b)) return false;
            recortar(b);
            if (b.size() != 1 || std::fabs(b[0]) < 1e-12) return false;
            for (double& c : a) c /= b[0];
            out = a; return true;
        }
        case TipoNodo::Potencia: {
            if (!n->der || n->der->tipo != TipoNodo::Numero) return false;
            const double k = n->der->valor;
            if (k < 0 || k > 30 || std::fabs(k - std::round(k)) > 1e-12) return false;
            Poly base; if (!aPoly(n->izq, base)) return false;
            Poly r = {1.0};
            for (int i = 0; i < static_cast<int>(std::round(k)); ++i) r = multiplicar(r, base);
            out = r; return true;
        }
        default: return false;
    }
}

std::string numS(double v) {
    char buf[48];
    const double r = std::round(v);
    if (std::fabs(v - r) < 1e-9) std::snprintf(buf, sizeof buf, "%.0f", r == 0 ? 0.0 : r);
    else                         std::snprintf(buf, sizeof buf, "%.6g", v);
    return buf;
}

std::string xpow(int k) {
    if (k == 0) return "";
    if (k == 1) return "x";
    return "x^{" + std::to_string(k) + "}";
}

std::string cuerpo(double a, int k) {   // a = |coeficiente|
    if (k == 0) return numS(a);
    if (std::fabs(a - 1.0) < 1e-12) return xpow(k);
    return numS(a) + xpow(k);
}

long long mcd(long long a, long long b) {
    a = std::llabs(a); b = std::llabs(b);
    while (b) { long long t = a % b; a = b; b = t; }
    return a == 0 ? 1 : a;
}

// a/b como fracción reducida en LaTeX (entera si es posible)
std::string fracTex(double a, double b) {
    const double ra = std::round(a), rb = std::round(b);
    if (std::fabs(a - ra) < 1e-9 && std::fabs(b - rb) < 1e-9 && rb != 0) {
        long long ia = static_cast<long long>(ra), ib = static_cast<long long>(rb);
        if (ib < 0) { ia = -ia; ib = -ib; }
        const long long g = mcd(ia, ib);
        ia /= g; ib /= g;
        if (ib == 1) return std::to_string(ia);
        return std::string(ia < 0 ? "-" : "") + "\\frac{" +
               std::to_string(std::llabs(ia)) + "}{" + std::to_string(ib) + "}";
    }
    return numS(a / b);
}

struct T { bool neg; std::string s; };

std::string unir(const std::vector<T>& v) {
    if (v.empty()) return "0";
    std::string r;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i == 0) r += (v[i].neg ? "-" : "") + v[i].s;
        else        r += (v[i].neg ? " - " : " + ") + v[i].s;
    }
    return r;
}

enum class Forma { Original, Dividido, Sustituido };

// Escribe el polinomio p. m = potencia entre la que se divide.
std::string escribir(const Poly& p, int m, Forma forma) {
    std::vector<T> ts;
    for (int k = static_cast<int>(p.size()) - 1; k >= 0; --k) {
        const double c = p[k];
        if (std::fabs(c) < 1e-12) continue;
        const double a = std::fabs(c);
        const bool neg = c < 0;
        const int d = m - k;
        if (forma == Forma::Original) {
            ts.push_back({neg, cuerpo(a, k)});
        } else if (forma == Forma::Dividido) {
            if (d > 0)       ts.push_back({neg, "\\frac{" + numS(a) + "}{" + xpow(d) + "}"});
            else if (d == 0) ts.push_back({neg, numS(a)});
            else             ts.push_back({neg, cuerpo(a, -d)});
        } else {
            if (d > 0)       ts.push_back({neg, "0"});
            else if (d == 0) ts.push_back({neg, numS(a)});
        }
    }
    return unir(ts);
}

void linea(std::ostringstream& ss, int nivel, const char* tipo,
           const std::string& texto, const std::string& latex) {
    ss << nivel << '\t' << tipo << '\t' << texto << '\t' << latex << '\n';
}

} // namespace

std::string limiteInfinitoPasos(const NodoPtr& f, int s) {
    if (!f || f->tipo != TipoNodo::Division) return "";

    Poly P, Q;
    if (!aPoly(f->izq, P) || !aPoly(f->der, Q)) return "";
    recortar(P); recortar(Q);

    const int n = static_cast<int>(P.size()) - 1;   // grado del numerador
    const int m = static_cast<int>(Q.size()) - 1;   // grado del denominador
    if (m < 1) return "";
    if (n == 0 && std::fabs(P[0]) < 1e-12) return "";
    if (std::fabs(Q[m]) < 1e-12) return "";

    const std::string lim = std::string("\\lim_{x\\to ") + (s > 0 ? "+\\infty" : "-\\infty") + "}";
    const std::string N0 = escribir(P, m, Forma::Original);
    const std::string D0 = escribir(Q, m, Forma::Original);
    const std::string N1 = escribir(P, m, Forma::Dividido);
    const std::string D1 = escribir(Q, m, Forma::Dividido);

    std::ostringstream ss;

    linea(ss, 0, "paso", "Límite a resolver",
          lim + "\\frac{" + N0 + "}{" + D0 + "}");

    linea(ss, 0, "regla",
          "Dividimos numerador y denominador entre " + std::string(m == 1 ? "x" : "x^" + std::to_string(m)) +
          " (la mayor potencia del denominador)",
          lim + "\\frac{\\frac{" + N0 + "}{" + xpow(m) + "}}{\\frac{" + D0 + "}{" + xpow(m) + "}}");

    linea(ss, 0, "paso", "Simplificamos cada término",
          lim + "\\frac{" + N1 + "}{" + D1 + "}");

    if (n <= m) {
        linea(ss, 0, "regla", "Si k > 0, cada término c/x^k tiende a 0",
              lim + "\\frac{c}{x^{k}} = 0,\\quad k>0");

        linea(ss, 0, "paso", "Sustituimos los términos que tienden a 0",
              "\\frac{" + escribir(P, m, Forma::Sustituido) + "}{" +
              escribir(Q, m, Forma::Sustituido) + "}");

        const std::string valor = (n < m) ? "0" : fracTex(P[n], Q[m]);
        linea(ss, 0, "final", "Resultado", valor);
    } else {
        linea(ss, 0, "regla", "Comparamos los grados",
              "\\operatorname{gr}(N) = " + std::to_string(n) + " > " + std::to_string(m) +
              " = \\operatorname{gr}(D)");

        linea(ss, 0, "paso", "Domina el cociente de los términos de mayor grado",
              lim + "\\left(" + fracTex(P[n], Q[m]) + "\\right)" + xpow(n - m));

        const double signo = (P[n] / Q[m] > 0 ? 1.0 : -1.0) *
                             ((s < 0 && ((n - m) % 2 != 0)) ? -1.0 : 1.0);
        linea(ss, 0, "final", "Resultado", signo > 0 ? "+\\infty" : "-\\infty");
    }
    return ss.str();
}

} // namespace calculo
