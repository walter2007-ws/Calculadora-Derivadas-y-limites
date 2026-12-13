#include "../include/Latex.h"
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace calculo {

    static std::string par(const std::string& s) {
        return "\\left(" + s + "\\right)";
    }

    static std::string numTex(double v) {
        if (!std::isfinite(v)) return "\\text{?}";

        const double PI = std::acos(-1.0);
        const double E = std::exp(1.0);
        if (std::fabs(v - PI) < 1e-12) return "\\pi";
        if (std::fabs(v - E) < 1e-12) return "e";

        std::ostringstream ss;
        ss << std::setprecision(10) << v;
        std::string s = ss.str();

        // notacion cientifica: 1e-05 -> 1 \cdot 10^{-5}
        size_t p = s.find('e');
        if (p != std::string::npos) {
            int exp10 = std::stoi(s.substr(p + 1));
            return s.substr(0, p) + " \\cdot 10^{" + std::to_string(exp10) + "}";
        }
        return s;
    }

    static bool esNegativo(const NodoPtr& n) {
        return n->tipo == TipoNodo::Negativo ||
               (n->tipo == TipoNodo::Numero && n->valor < 0);
    }

    static int prec(const NodoPtr& n) {
        switch (n->tipo) {
            case TipoNodo::Numero:         return n->valor < 0 ? 3 : 5;
            case TipoNodo::Variable:       return 5;
            case TipoNodo::Suma:
            case TipoNodo::Resta:          return 1;
            case TipoNodo::Multiplicacion: return 2;
            case TipoNodo::Negativo:       return 3;
            case TipoNodo::Potencia:       return 4;
            case TipoNodo::Division:       return 5;   
            case TipoNodo::Funcion:        return n->funcion == "exp" ? 4 : 5;
        }
        return 5;
    }

    static const char* nombreFun(const std::string& f) {
        if (f == "sin")  return "\\sin";
        if (f == "cos")  return "\\cos";
        if (f == "tan")  return "\\tan";
        if (f == "cot")  return "\\cot";
        if (f == "asin") return "\\arcsin";
        if (f == "acos") return "\\arccos";
        if (f == "atan") return "\\arctan";
        if (f == "acot") return "\\operatorname{arccot}";
        if (f == "ln")   return "\\ln";
        if (f == "log")  return "\\log";
        return nullptr;
    }

    static std::string tex(const NodoPtr& n) {
        switch (n->tipo) {
            case TipoNodo::Numero:
                if (n->valor < 0 && std::isfinite(n->valor)) return "-" + numTex(-n->valor);
                return numTex(n->valor);

            case TipoNodo::Variable:
                return "x";

            case TipoNodo::Suma: {
                std::string l = tex(n->izq);
                const NodoPtr& r = n->der;
                
                if (r->tipo == TipoNodo::Negativo) {
                    const NodoPtr& o = r->izq;
                    std::string s = tex(o);
                    if (prec(o) <= 1 || esNegativo(o)) s = par(s);
                    return l + " - " + s;
                }
                if (r->tipo == TipoNodo::Numero && r->valor < 0 && std::isfinite(r->valor))
                    return l + " - " + numTex(-r->valor);
                return l + " + " + tex(r);
            }

            case TipoNodo::Resta: {
                std::string l = tex(n->izq);
                std::string r = tex(n->der);
                if (prec(n->der) <= 1 || esNegativo(n->der)) r = par(r);
                return l + " - " + r;
            }

            case TipoNodo::Multiplicacion: {
                std::string l = tex(n->izq);
                std::string r = tex(n->der);
                if (prec(n->izq) < 2) l = par(l);
                if (prec(n->der) < 2 || esNegativo(n->der)) r = par(r);

                char c = r.empty() ? ' ' : r[0];
                bool empiezaNumero = std::isdigit(static_cast<unsigned char>(c)) || c == '.';
                bool esFraccion = r.compare(0, 5, "\\frac") == 0;
                if (empiezaNumero || esFraccion) return l + " \\cdot " + r;
                return l + " " + r;
            }

            case TipoNodo::Division:
                return "\\frac{" + tex(n->izq) + "}{" + tex(n->der) + "}";

            case TipoNodo::Potencia: {
                const NodoPtr& b = n->izq;
                std::string e = tex(n->der);

                if (b->tipo == TipoNodo::Funcion && nombreFun(b->funcion))
                    return std::string(nombreFun(b->funcion)) + "^{" + e + "}" + par(tex(b->izq));

                std::string bs = tex(b);
                if (prec(b) < 5 || b->tipo == TipoNodo::Division) bs = par(bs);
                return bs + "^{" + e + "}";
            }

            case TipoNodo::Negativo: {
                const NodoPtr& o = n->izq;
                std::string s = tex(o);
                if (prec(o) <= 1 || esNegativo(o)) s = par(s);
                return "-" + s;
            }

            case TipoNodo::Funcion: {
                const std::string& f = n->funcion;
                std::string u = tex(n->izq);
                if (f == "exp")  return "e^{" + u + "}";
                if (f == "sqrt") return "\\sqrt{" + u + "}";
                if (f == "abs")  return "\\left|" + u + "\\right|";
                if (const char* nombre = nombreFun(f)) return std::string(nombre) + par(u);
                return "\\operatorname{" + f + "}" + par(u);
            }
        }
        return "?";
    }

    std::string aLatex(const NodoPtr& nodo) {
        return tex(nodo);
    }
}