cmake_minimum_required(VERSION 3.18)
project(calculo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(FUENTES
    src/Nodo.cpp
    src/Lexer.cpp
    src/Parser.cpp
    src/Evaluador.cpp
    src/Derivada.cpp
    src/Simplificador.cpp
    src/Utilidades.cpp
    src/DerivadaDefinicion.cpp
    src/DerivadaPasos.cpp
    src/Latex.cpp
    src/Limites.cpp
    src/LimitePasos.cpp
    src/Trigonometria.cpp
)

add_library(calculo SHARED ${FUENTES} src/api_c.cpp)
target_include_directories(calculo PRIVATE include)

if(NOT ANDROID)
    add_executable(prueba main.cpp ${FUENTES})
    target_include_directories(prueba PRIVATE include)
endif()
