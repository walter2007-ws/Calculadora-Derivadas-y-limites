// include/Derivada.h
#pragma once
#include "Nodo.h"

namespace calculo {
    NodoPtr derivarCrudo(const NodoPtr& f);
    NodoPtr derivar(const NodoPtr& f);
}