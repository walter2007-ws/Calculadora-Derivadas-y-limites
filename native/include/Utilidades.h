#pragma once
#include <string>
#include "Nodo.h"

namespace calculo {
    std::string aTexto(const NodoPtr& nodo);
    NodoPtr parsearTexto(const std::string& expresion);
} 