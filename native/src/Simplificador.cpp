#include "../include/Simplificador.h"
#include "../include/Evaluador.h"
#include "../include/Trigonometria.h"
#include <cmath>

namespace calculo {
    static bool esNumero(const NodoPtr& n) {
        return n->tipo == TipoNodo::Numero;
    }

    static bool esValor(const NodoPtr& n, double v) {
        return esNumero(n) && n->valor == v;
    }

    NodoPtr simplificar(const NodoPtr& nodo) {
        if (nodo->tipo == TipoNodo::Numero || nodo->tipo == TipoNodo::Variable)
            return nodo;

        NodoPtr izq = simplificar(nodo->izq);
        NodoPtr der = nodo->der ? simplificar(nodo->der) : nullptr;

        NodoPtr nuevo = std::make_shared<Nodo>(nodo->tipo);
        nuevo->funcion = nodo->funcion;
        nuevo->izq = izq;
        nuevo->der = der;

        if (esNumero(izq) && (!der || esNumero(der))) {
            double r = evaluar(nuevo, 0);
            if (std::isfinite(r))
                return crearNumero(std::fabs(r) < 1e-12 ? 0 : r);
            return nuevo;
        }

        switch (nodo->tipo) {
            case TipoNodo::Suma:
                if (esValor(izq, 0)) return der;
                if (esValor(der, 0)) return izq;
                break;

            case TipoNodo::Resta:
                if (esValor(der, 0)) return izq;
                if (esValor(izq, 0)) return crearNegativo(der);
                break;

            case TipoNodo::Multiplicacion:
                if (esValor(izq, 0) || esValor(der, 0)) return crearNumero(0);
                if (esValor(izq, 1)) return der;
                if (esValor(der, 1)) return izq;
                break;

            case TipoNodo::Division:
                if (esValor(der, 1)) return izq;
                if (esValor(izq, 0)) return crearNumero(0);
                break;

            case TipoNodo::Potencia:
                if (esValor(der, 0)) return crearNumero(1);
                if (esValor(der, 1)) return izq;
                if (esValor(izq, 1)) return crearNumero(1);
                break;

            case TipoNodo::Negativo:
                if (izq->tipo == TipoNodo::Negativo) return izq->izq;
                break;

            default:
                break;
        }

        // Identidades trigonométricas (devuelve `nuevo` si ninguna aplica)
        return simplificarTrig(nuevo);
    }

}