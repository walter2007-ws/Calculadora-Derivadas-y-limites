#include "../include/Derivada.h"
#include "../include/Simplificador.h"
#include <stdexcept>

namespace calculo {

    static NodoPtr num(double v)                  { return crearNumero(v); }
    static NodoPtr sum(NodoPtr a, NodoPtr b)      { return crearBinario(TipoNodo::Suma, a, b); }
    static NodoPtr res(NodoPtr a, NodoPtr b)      { return crearBinario(TipoNodo::Resta, a, b); }
    static NodoPtr mul(NodoPtr a, NodoPtr b)      { return crearBinario(TipoNodo::Multiplicacion, a, b); }
    static NodoPtr div(NodoPtr a, NodoPtr b)      { return crearBinario(TipoNodo::Division, a, b); }
    static NodoPtr pot(NodoPtr a, NodoPtr b)      { return crearBinario(TipoNodo::Potencia, a, b); }
    static NodoPtr fn(const std::string& n, NodoPtr a) { return crearFuncion(n, a); }

    static bool dependeDeX(const NodoPtr& n) {
        if (!n) return false;
        if (n->tipo == TipoNodo::Variable) return true;
        return dependeDeX(n->izq) || dependeDeX(n->der);
    }

    NodoPtr derivarCrudo(const NodoPtr& f) {
        switch (f->tipo) {
            case TipoNodo::Numero:   return num(0);
            case TipoNodo::Variable: return num(1);

            case TipoNodo::Suma:  return sum(derivarCrudo(f->izq), derivarCrudo(f->der));
            case TipoNodo::Resta: return res(derivarCrudo(f->izq), derivarCrudo(f->der));
            case TipoNodo::Negativo: return crearNegativo(derivarCrudo(f->izq));

            case TipoNodo::Multiplicacion: {
                NodoPtr u = f->izq, v = f->der;
                return sum(mul(derivarCrudo(u), v), mul(u, derivarCrudo(v)));
            }

            case TipoNodo::Division: {
                NodoPtr u = f->izq, v = f->der;
                NodoPtr numerador = res(mul(derivarCrudo(u), v), mul(u, derivarCrudo(v)));
                return div(numerador, pot(v, num(2)));
            }

            case TipoNodo::Potencia: {
                NodoPtr u = f->izq, v = f->der;
                if (!dependeDeX(v)) {   
                    return mul(mul(v, pot(u, res(v, num(1)))), derivarCrudo(u));
                }
                if (!dependeDeX(u)) {   
                    return mul(mul(f, fn("ln", u)), derivarCrudo(v));
                }
                NodoPtr interior = sum(mul(derivarCrudo(v), fn("ln", u)),
                                    div(mul(v, derivarCrudo(u)), u));
                return mul(f, interior);
            }

            case TipoNodo::Funcion: {
                NodoPtr u = f->izq;
                NodoPtr du = derivarCrudo(u);
                const std::string& n = f->funcion;

                if (n == "sin")  return mul(fn("cos", u), du);
                if (n == "cos")  return mul(crearNegativo(fn("sin", u)), du);
                if (n == "tan")  return div(du, pot(fn("cos", u), num(2)));
                if (n == "ln")   return div(du, u);
                if (n == "exp")  return mul(f, du);
                if (n == "sqrt") return div(du, mul(num(2), f));
                if (n == "abs")  return div(mul(u, du), f);
                if (n == "cot")  return crearNegativo(div(du, pot(fn("sin", u), num(2))));
                if (n == "asin") return div(du, fn("sqrt", res(num(1), pot(u, num(2)))));
                if (n == "acos") return crearNegativo(div(du, fn("sqrt", res(num(1), pot(u, num(2))))));
                if (n == "atan") return div(du, sum(num(1), pot(u, num(2))));
                if (n == "acot") return crearNegativo(div(du, sum(num(1), pot(u, num(2)))));
                if (n == "log")  return div(du, mul(u, fn("ln", num(10))));
                throw std::runtime_error("No se como derivar la funcion: " + n);
            }
        }
        throw std::runtime_error("Tipo de nodo desconocido");
    }

    NodoPtr derivar(const NodoPtr& f) {
        return simplificar(derivarCrudo(f));
    }

} 