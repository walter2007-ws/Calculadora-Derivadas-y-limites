#include "../include/DerivadaPasos.h"
#include "../include/Derivada.h"
#include "../include/Latex.h"
#include "../include/Simplificador.h"
#include <sstream>
#include <string>
#include <vector>

namespace calculo {

    static bool dependeDeX(const NodoPtr& n) {
        if (!n) return false;
        if (n->tipo == TipoNodo::Variable) return true;
        return dependeDeX(n->izq) || dependeDeX(n->der);
    }

    static std::string L(const NodoPtr& n) { return aLatex(n); }
    static std::string D(const NodoPtr& n) { return aLatex(derivar(n)); }

    // d/dx [ ... ]
    static std::string dd(const std::string& interior) {
        return "\\frac{d}{dx}\\left[" + interior + "\\right]";
    }

    static std::string formulaFuncion(const std::string& f) {
        if (f == "sin")  return R"TEX((\sin u)' = \cos(u) \cdot u')TEX";
        if (f == "cos")  return R"TEX((\cos u)' = -\sin(u) \cdot u')TEX";
        if (f == "tan")  return R"TEX((\tan u)' = \frac{u'}{\cos^{2}(u)})TEX";
        if (f == "cot")  return R"TEX((\cot u)' = -\frac{u'}{\sin^{2}(u)})TEX";
        if (f == "asin") return R"TEX((\arcsin u)' = \frac{u'}{\sqrt{1 - u^{2}}})TEX";
        if (f == "acos") return R"TEX((\arccos u)' = -\frac{u'}{\sqrt{1 - u^{2}}})TEX";
        if (f == "atan") return R"TEX((\arctan u)' = \frac{u'}{1 + u^{2}})TEX";
        if (f == "acot") return R"TEX((\operatorname{arccot} u)' = -\frac{u'}{1 + u^{2}})TEX";
        if (f == "ln")   return R"TEX((\ln u)' = \frac{u'}{u})TEX";
        if (f == "log")  return R"TEX((\log_{10} u)' = \frac{u'}{u \cdot \ln(10)})TEX";
        if (f == "exp")  return R"TEX((e^{u})' = e^{u} \cdot u')TEX";
        if (f == "sqrt") return R"TEX((\sqrt{u})' = \frac{u'}{2\sqrt{u}})TEX";
        if (f == "abs")  return R"TEX((|u|)' = \frac{u \cdot u'}{|u|})TEX";
        return R"TEX((f(u))' = f'(u) \cdot u')TEX";
    }

    static void recorrer(const NodoPtr& f, int nivel, std::vector<Paso>& out,
                         const std::string& etiqueta) {
        auto add = [&](const std::string& tipo, const std::string& texto,
                       const std::string& latex) {
            out.push_back(Paso{nivel, tipo, texto, latex});
        };
        auto cerrar = [&](const std::string& simp) {
            if (nivel == 0) add("final", "Resultado", "f'(x) = " + simp);
            else            add("paso", "Resultado", dd(L(f)) + " = " + simp);
        };

        add("paso",
            etiqueta.empty() ? std::string("Derivamos") : "Derivamos " + etiqueta,
            dd(L(f)));

        // Hojas y expresiones que no dependen de x
        if (f->tipo == TipoNodo::Variable) {
            add("regla", "Derivada de la variable", "(x)' = 1");
            cerrar("1");
            return;
        }
        if (!dependeDeX(f)) {
            add("regla", "Regla de la constante", "(c)' = 0");
            cerrar("0");
            return;
        }

        const NodoPtr& u = f->izq;
        const NodoPtr& v = f->der;   // nullptr en Negativo y Funcion

        std::string nombre, formula, nu = "u", nv = "v";
        bool derivaU = true, derivaV = true;

        switch (f->tipo) {
            case TipoNodo::Suma:
                nombre = "Regla de la suma";
                formula = R"TEX((u + v)' = u' + v')TEX";
                break;
            case TipoNodo::Resta:
                nombre = "Regla de la resta";
                formula = R"TEX((u - v)' = u' - v')TEX";
                break;
            case TipoNodo::Negativo:
                nombre = "Regla del signo";
                formula = R"TEX((-u)' = -u')TEX";
                break;
            case TipoNodo::Multiplicacion:
                nombre = "Regla del producto";
                formula = R"TEX((u \cdot v)' = u' \cdot v + u \cdot v')TEX";
                break;
            case TipoNodo::Division:
                nombre = "Regla del cociente";
                formula = R"TEX(\left(\frac{u}{v}\right)' = \frac{u' \cdot v - u \cdot v'}{v^{2}})TEX";
                break;
            case TipoNodo::Potencia:
                if (!dependeDeX(v)) {
                    nombre = "Regla de la potencia";
                    formula = R"TEX((u^{n})' = n \cdot u^{n-1} \cdot u')TEX";
                    nv = "n";
                    derivaV = false;
                } else if (!dependeDeX(u)) {
                    nombre = "Regla de la exponencial";
                    formula = R"TEX((a^{v})' = a^{v} \cdot \ln(a) \cdot v')TEX";
                    nu = "a";
                    derivaU = false;
                } else {
                    nombre = "Derivación logarítmica";
                    formula = R"TEX((u^{v})' = u^{v}\left(v' \ln(u) + \frac{v \cdot u'}{u}\right))TEX";
                }
                break;
            case TipoNodo::Funcion:
                nombre = "Regla de la cadena";
                formula = formulaFuncion(f->funcion);
                break;
            default:
                break;
        }

        add("regla", nombre, formula);

        // Identificar las partes
        std::string ident = nu + " = " + L(u);
        if (v) ident += ",\\quad " + nv + " = " + L(v);
        add("paso", "Identificamos las partes", ident);

        // Derivar primero las partes que no son triviales
        auto esSub = [&](const NodoPtr& n) {
            return n && n->tipo != TipoNodo::Variable && n->tipo != TipoNodo::Numero &&
                   dependeDeX(n);
        };
        if (derivaU && esSub(u)) recorrer(u, nivel + 1, out, nu);
        if (derivaV && v && esSub(v)) recorrer(v, nivel + 1, out, nv);

        std::string partes;
        if (derivaU) partes = nu + "' = " + D(u);
        if (v && derivaV) {
            if (!partes.empty()) partes += ",\\quad ";
            partes += nv + "' = " + D(v);
        }
        if (!partes.empty()) add("paso", "Derivadas de las partes", partes);

        // Sustituir y simplificar
        std::string crudo = L(derivarCrudo(f));
        std::string simp = D(f);
        add("paso", "Sustituimos en la regla", crudo);
        if (crudo != simp) add("paso", "Simplificamos", simp);

        cerrar(simp);
    }

    Derivacion derivarConPasos(const NodoPtr& f) {
        Derivacion d;
        d.crudo = derivarCrudo(f);
        d.simplificado = simplificar(d.crudo);
        recorrer(f, 0, d.pasos, "");
        return d;
    }

    static std::string limpio(std::string s) {
        for (char& c : s)
            if (c == '\t' || c == '\n' || c == '\r') c = ' ';
        return s;
    }

    std::string formatearPasos(const Derivacion& d) {
        std::ostringstream ss;
        for (const Paso& p : d.pasos)
            ss << p.nivel << '\t' << p.tipo << '\t' << limpio(p.texto) << '\t'
               << limpio(p.latex) << '\n';
        return ss.str();
    }
}