#include "../include/Trigonometria.h"
#include "../include/Simplificador.h"

#include <cmath>
#include <string>
#include <vector>

namespace calculo {

    namespace {

        bool igual(const NodoPtr& a, const NodoPtr& b) {
            if (a == b) return true;
            if (!a || !b) return false;
            if (a->tipo != b->tipo) return false;
            if (a->tipo == TipoNodo::Numero) return a->valor == b->valor;
            if (a->tipo == TipoNodo::Funcion && a->funcion != b->funcion) return false;
            return igual(a->izq, b->izq) && igual(a->der, b->der);
        }

        bool esFunc(const NodoPtr& n, const char* nombre) {
            return n && n->tipo == TipoNodo::Funcion && n->funcion == nombre;
        }

        bool casi(double a, double b) {
            return std::fabs(a - b) <= 1e-12 * (1.0 + std::fabs(a) + std::fabs(b));
        }

        // 2u, absorbiendo el coeficiente numérico si ya lo hay (2*(3x) -> 6x)
        NodoPtr doble(const NodoPtr& u) {
            if (u->tipo == TipoNodo::Numero) return crearNumero(2.0 * u->valor);
            if (u->tipo == TipoNodo::Multiplicacion && u->izq->tipo == TipoNodo::Numero)
                return crearBinario(TipoNodo::Multiplicacion,
                                    crearNumero(2.0 * u->izq->valor), u->der);
            return crearBinario(TipoNodo::Multiplicacion, crearNumero(2), u);
        }

        // ------------------------------------------------------------------
        // Términos de una suma:  coef * f[0] * f[1] * ...
        // ------------------------------------------------------------------
        struct Termino {
            int sgn = 1;          // signo con el que aparece en la suma original
            NodoPtr expr;         // nodo original (si no fue generado)
            double coef = 1.0;    // coeficiente numérico (incluye el signo)
            std::vector<NodoPtr> f;
            bool generado = false;
        };

        void descomponer(const NodoPtr& n, double& coef, std::vector<NodoPtr>& f) {
            switch (n->tipo) {
                case TipoNodo::Numero:
                    coef *= n->valor;
                    return;
                case TipoNodo::Negativo:
                    coef *= -1.0;
                    descomponer(n->izq, coef, f);
                    return;
                case TipoNodo::Multiplicacion:
                    descomponer(n->izq, coef, f);
                    descomponer(n->der, coef, f);
                    return;
                case TipoNodo::Potencia:
                    // g(u)^2, g(u)^3 ... con g una función: se cuenta como factores repetidos
                    if (n->izq->tipo == TipoNodo::Funcion && n->der &&
                        n->der->tipo == TipoNodo::Numero) {
                        const double e = n->der->valor;
                        if (e >= 2.0 && e <= 4.0 && e == std::floor(e)) {
                            for (int i = 0; i < static_cast<int>(e); ++i) f.push_back(n->izq);
                            return;
                        }
                    }
                    f.push_back(n);
                    return;
                default:
                    f.push_back(n);
                    return;
            }
        }

        void aplanar(const NodoPtr& n, int sgn, std::vector<Termino>& out) {
            switch (n->tipo) {
                case TipoNodo::Suma:
                    aplanar(n->izq, sgn, out);
                    aplanar(n->der, sgn, out);
                    return;
                case TipoNodo::Resta:
                    aplanar(n->izq, sgn, out);
                    aplanar(n->der, -sgn, out);
                    return;
                case TipoNodo::Negativo:
                    aplanar(n->izq, -sgn, out);
                    return;
                default: {
                    Termino t;
                    t.sgn = sgn;
                    t.expr = n;
                    t.coef = sgn;
                    descomponer(n, t.coef, t.f);
                    out.push_back(t);
                }
            }
        }

        // Producto de los factores, agrupando repetidos como potencias.
        NodoPtr producto(const std::vector<NodoPtr>& f) {
            std::vector<NodoPtr> base;
            std::vector<int> veces;
            for (const NodoPtr& x : f) {
                bool hallado = false;
                for (size_t i = 0; i < base.size(); ++i) {
                    if (igual(base[i], x)) { ++veces[i]; hallado = true; break; }
                }
                if (!hallado) { base.push_back(x); veces.push_back(1); }
            }
            NodoPtr acc;
            for (size_t i = 0; i < base.size(); ++i) {
                NodoPtr t = veces[i] == 1
                    ? base[i]
                    : crearBinario(TipoNodo::Potencia, base[i], crearNumero(veces[i]));
                acc = acc ? crearBinario(TipoNodo::Multiplicacion, acc, t) : t;
            }
            return acc;
        }

        NodoPtr escalar(double coefAbs, const NodoPtr& prod) {
            if (!prod) return crearNumero(coefAbs);
            if (casi(coefAbs, 1.0)) return prod;
            return crearBinario(TipoNodo::Multiplicacion, crearNumero(coefAbs), prod);
        }

        // coef * prod con el signo incluido
        NodoPtr conSigno(double coef, const NodoPtr& prod) {
            NodoPtr e = escalar(std::fabs(coef), prod);
            return coef < 0 ? crearNegativo(e) : e;
        }

        Termino generar(double coef, std::vector<NodoPtr> f) {
            Termino t;
            t.generado = true;
            t.coef = coef;
            t.f = std::move(f);
            return t;
        }

        NodoPtr reconstruir(const std::vector<Termino>& T) {
            NodoPtr acc;
            for (const Termino& t : T) {
                int sg;
                NodoPtr e;
                if (!t.generado) {
                    sg = t.sgn;
                    e = t.expr;
                } else {
                    sg = t.coef < 0 ? -1 : 1;
                    e = escalar(std::fabs(t.coef), producto(t.f));
                }
                if (!acc) acc = sg > 0 ? e : crearNegativo(e);
                else      acc = crearBinario(sg > 0 ? TipoNodo::Suma : TipoNodo::Resta, acc, e);
            }
            return acc ? acc : crearNumero(0);
        }

        // ------------------------------------------------------------------
        // Reconocimiento de patrones en un término
        // ------------------------------------------------------------------
        // [fn(u), fn(u)]  ->  u
        NodoPtr cuadradoDe(const Termino& t, const char* fn) {
            if (t.f.size() == 2 && esFunc(t.f[0], fn) && igual(t.f[0], t.f[1]))
                return t.f[0]->izq;
            return nullptr;
        }

        // [sin(u), cos(u)] en cualquier orden  ->  u
        NodoPtr senoPorCoseno(const Termino& t) {
            if (t.f.size() != 2) return nullptr;
            const NodoPtr& a = t.f[0];
            const NodoPtr& b = t.f[1];
            if (esFunc(a, "sin") && esFunc(b, "cos") && igual(a->izq, b->izq)) return a->izq;
            if (esFunc(a, "cos") && esFunc(b, "sin") && igual(a->izq, b->izq)) return a->izq;
            return nullptr;
        }

        NodoPtr crearF(const char* nombre, const NodoPtr& u) {
            return crearFuncion(nombre, u);
        }

        // ------------------------------------------------------------------
        // Reglas sobre sumas / productos
        // ------------------------------------------------------------------
        void fusionarConstantes(std::vector<Termino>& T) {
            double suma = 0.0;
            int n = 0;
            for (size_t i = 0; i < T.size();) {
                if (T[i].f.empty()) {
                    suma += T[i].coef;
                    ++n;
                    T.erase(T.begin() + i);
                } else {
                    ++i;
                }
            }
            if (n > 0 && !casi(suma, 0.0)) T.push_back(generar(suma, {}));
        }

        bool esTrig(const NodoPtr& x) {
            return esFunc(x, "sin") || esFunc(x, "cos") || esFunc(x, "tan") || esFunc(x, "cot");
        }

        // Mismos factores (sin importar el orden) y todos son funciones trigonométricas
        bool semejantes(const Termino& a, const Termino& b) {
            if (a.f.empty() || a.f.size() != b.f.size()) return false;
            std::vector<bool> usado(b.f.size(), false);
            for (const NodoPtr& x : a.f) {
                if (!esTrig(x)) return false;
                bool hallado = false;
                for (size_t j = 0; j < b.f.size(); ++j) {
                    if (!usado[j] && igual(x, b.f[j])) { usado[j] = true; hallado = true; break; }
                }
                if (!hallado) return false;
            }
            return true;
        }

        // Aplica una regla; true si cambió algo.
        bool unaRegla(std::vector<Termino>& T) {
            const size_t n = T.size();

            // R0  a·g + b·g -> (a+b)·g   (g: producto de funciones trigonométricas)
            for (size_t i = 0; i < n; ++i) {
                for (size_t j = i + 1; j < n; ++j) {
                    if (semejantes(T[i], T[j])) {
                        const double c = T[i].coef + T[j].coef;
                        std::vector<NodoPtr> f = T[i].f;
                        T.erase(T.begin() + j);
                        T.erase(T.begin() + i);
                        if (!casi(c, 0.0)) T.push_back(generar(c, f));
                        return true;
                    }
                }
            }

            // R1  a·sin²u + a·cos²u -> a
            for (size_t i = 0; i < n; ++i) {
                NodoPtr us = cuadradoDe(T[i], "sin");
                if (!us) continue;
                for (size_t j = 0; j < n; ++j) {
                    if (i == j) continue;
                    NodoPtr uc = cuadradoDe(T[j], "cos");
                    if (uc && igual(us, uc) && casi(T[i].coef, T[j].coef)) {
                        const double a = T[i].coef;
                        const size_t mayor = i > j ? i : j, menor = i > j ? j : i;
                        T.erase(T.begin() + mayor);
                        T.erase(T.begin() + menor);
                        T.push_back(generar(a, {}));
                        return true;
                    }
                }
            }

            // R2  a·cos²u - a·sin²u -> a·cos(2u)
            for (size_t i = 0; i < n; ++i) {
                NodoPtr uc = cuadradoDe(T[i], "cos");
                if (!uc) continue;
                for (size_t j = 0; j < n; ++j) {
                    if (i == j) continue;
                    NodoPtr us = cuadradoDe(T[j], "sin");
                    if (us && igual(us, uc) && casi(T[j].coef, -T[i].coef)) {
                        const double a = T[i].coef;
                        const size_t mayor = i > j ? i : j, menor = i > j ? j : i;
                        T.erase(T.begin() + mayor);
                        T.erase(T.begin() + menor);
                        T.push_back(generar(a, {crearF("cos", doble(uc))}));
                        return true;
                    }
                }
            }

            // R3  constante c0 junto a un término con cuadrado
            size_t k = n;
            for (size_t i = 0; i < n; ++i)
                if (T[i].f.empty()) { k = i; break; }
            if (k < n) {
                const double c0 = T[k].coef;
                for (size_t i = 0; i < n; ++i) {
                    if (i == k) continue;
                    const double s = T[i].coef;
                    std::vector<Termino> nuevo;
                    bool aplica = false;

                    if (NodoPtr u = cuadradoDe(T[i], "sin")) {
                        if (casi(s, -c0)) {                       // c0 - c0·sin² = c0·cos²
                            nuevo.push_back(generar(c0, {crearF("cos", u), crearF("cos", u)}));
                            aplica = true;
                        } else if (casi(s, -2.0 * c0)) {          // c0 - 2c0·sin² = c0·cos(2u)
                            nuevo.push_back(generar(c0, {crearF("cos", doble(u))}));
                            aplica = true;
                        }
                    } else if (NodoPtr u = cuadradoDe(T[i], "cos")) {
                        if (casi(s, -c0)) {                       // c0 - c0·cos² = c0·sin²
                            nuevo.push_back(generar(c0, {crearF("sin", u), crearF("sin", u)}));
                            aplica = true;
                        } else if (casi(s, -2.0 * c0)) {          // c0 - 2c0·cos² = -c0·cos(2u)
                            nuevo.push_back(generar(-c0, {crearF("cos", doble(u))}));
                            aplica = true;
                        }
                    } else if (NodoPtr u = cuadradoDe(T[i], "tan")) {
                        if (casi(s, c0)) {                        // c0 + c0·tan² = c0/cos²
                            NodoPtr sec2 = crearBinario(
                                TipoNodo::Division, crearNumero(1),
                                crearBinario(TipoNodo::Potencia, crearF("cos", u), crearNumero(2)));
                            nuevo.push_back(generar(c0, {sec2}));
                            aplica = true;
                        }
                    } else if (NodoPtr u = cuadradoDe(T[i], "cot")) {
                        if (casi(s, c0)) {                        // c0 + c0·cot² = c0/sin²
                            NodoPtr csc2 = crearBinario(
                                TipoNodo::Division, crearNumero(1),
                                crearBinario(TipoNodo::Potencia, crearF("sin", u), crearNumero(2)));
                            nuevo.push_back(generar(c0, {csc2}));
                            aplica = true;
                        }
                    }

                    if (aplica) {
                        const size_t mayor = i > k ? i : k, menor = i > k ? k : i;
                        T.erase(T.begin() + mayor);
                        T.erase(T.begin() + menor);
                        T.push_back(nuevo[0]);
                        return true;
                    }
                }
            }

            // R4  c·sin u·cos u -> (c/2)·sin(2u)   (solo si c es par)
            for (size_t i = 0; i < n; ++i) {
                NodoPtr u = senoPorCoseno(T[i]);
                if (!u) continue;
                const double m = T[i].coef / 2.0;
                if (m != 0.0 && std::fabs(m - std::round(m)) < 1e-12) {
                    T[i] = generar(m, {crearF("sin", doble(u))});
                    return true;
                }
            }

            return false;
        }

        NodoPtr reglasDeSuma(const NodoPtr& nodo) {
            std::vector<Termino> T;
            aplanar(nodo, 1, T);

            bool cambio = false;
            for (int guardia = 0; guardia < 30; ++guardia) {
                fusionarConstantes(T);
                if (!unaRegla(T)) break;
                cambio = true;
            }
            if (!cambio) return nullptr;
            fusionarConstantes(T);
            return reconstruir(T);
        }

        NodoPtr reglaDivision(const NodoPtr& nodo) {
            Termino a, b;
            a.coef = 1.0; b.coef = 1.0;
            descomponer(nodo->izq, a.coef, a.f);
            descomponer(nodo->der, b.coef, b.f);
            if (b.coef == 0.0 || a.f.empty() || a.f.size() != b.f.size()) return nullptr;

            auto todas = [](const std::vector<NodoPtr>& f, const char* fn, const NodoPtr& u) {
                for (const NodoPtr& x : f)
                    if (!esFunc(x, fn) || !igual(x->izq, u)) return false;
                return true;
            };

            const char* destino = nullptr;
            NodoPtr u;
            if (esFunc(a.f[0], "sin") && esFunc(b.f[0], "cos")) {
                u = a.f[0]->izq; destino = "tan";
                if (!todas(a.f, "sin", u) || !todas(b.f, "cos", u)) return nullptr;
            } else if (esFunc(a.f[0], "cos") && esFunc(b.f[0], "sin")) {
                u = a.f[0]->izq; destino = "cot";
                if (!todas(a.f, "cos", u) || !todas(b.f, "sin", u)) return nullptr;
            } else {
                return nullptr;
            }

            std::vector<NodoPtr> f(a.f.size(), crearF(destino, u));
            return conSigno(a.coef / b.coef, producto(f));
        }

        NodoPtr reglaFuncion(const NodoPtr& nodo) {
            const std::string& fn = nodo->funcion;
            const NodoPtr& arg = nodo->izq;

            if ((fn == "sin" && esFunc(arg, "asin")) ||
                (fn == "cos" && esFunc(arg, "acos")) ||
                (fn == "tan" && esFunc(arg, "atan")) ||
                (fn == "cot" && esFunc(arg, "acot")))
                return arg->izq;

            const bool impar = fn == "sin" || fn == "tan" || fn == "cot" ||
                               fn == "asin" || fn == "atan";
            const bool par = fn == "cos";
            if (!impar && !par) return nullptr;

            NodoPtr w;
            if (arg->tipo == TipoNodo::Negativo) {
                w = arg->izq;
            } else if (arg->tipo == TipoNodo::Multiplicacion &&
                       arg->izq->tipo == TipoNodo::Numero && arg->izq->valor < 0) {
                w = crearBinario(TipoNodo::Multiplicacion, crearNumero(-arg->izq->valor), arg->der);
            }
            if (!w) return nullptr;

            NodoPtr f = crearFuncion(fn, w);
            return impar ? crearNegativo(f) : f;
        }

        struct Guardia {
            static int& nivel() { static thread_local int n = 0; return n; }
            Guardia() { ++nivel(); }
            ~Guardia() { --nivel(); }
        };
    } // namespace

    NodoPtr simplificarTrig(const NodoPtr& nodo) {
        if (Guardia::nivel() >= 6) return nodo;

        NodoPtr r;
        switch (nodo->tipo) {
            case TipoNodo::Suma:
            case TipoNodo::Resta:
            case TipoNodo::Negativo:
            case TipoNodo::Multiplicacion:
                r = reglasDeSuma(nodo);
                break;
            case TipoNodo::Division:
                r = reglaDivision(nodo);
                break;
            case TipoNodo::Funcion:
                r = reglaFuncion(nodo);
                break;
            default:
                break;
        }
        if (!r) return nodo;

        Guardia g;
        return simplificar(r);
    }
}