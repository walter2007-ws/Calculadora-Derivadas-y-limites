#include "../include/Lexer.h"
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace calculo {

    static void reemplazarTodo(std::string& s, const std::string& de, const std::string& a) {
        if (de.empty()) return;
        size_t pos = 0;
        while ((pos = s.find(de, pos)) != std::string::npos) {
            s.replace(pos, de.size(), a);
            pos += a.size();
        }
    }

    static std::string normalizar(std::string s) {
   
        static const std::vector<std::pair<std::string, std::string>> reemplazos = {
            {"\xC2\xB2", "^2"},          
            {"\xC2\xB3", "^3"},          
            {"\xE2\x81\xB4", "^4"},      
            {"\xC3\x97", "*"},           
            {"\xC2\xB7", "*"},           
            {"\xE2\x8B\x85", "*"},       
            {"\xC3\xB7", "/"},           
            {"\xE2\x88\x92", "-"},       
            {"\xE2\x80\x93", "-"},       
            {"\xE2\x80\x94", "-"},       
            {"\xCF\x80", "pi"},          
            {"\xC2\xA0", " "}            
        };
        for (const auto& r : reemplazos) reemplazarTodo(s, r.first, r.second);


        static const std::string RAIZ = "\xE2\x88\x9A";
        std::string out;
        for (size_t i = 0; i < s.size();) {
            if (s.compare(i, RAIZ.size(), RAIZ) == 0) {
                i += RAIZ.size();
                out += "sqrt";
                while (i < s.size() && s[i] == ' ') i++;
                if (i < s.size() && s[i] != '(') {
                    size_t j = i;
                    while (j < s.size() &&
                           (std::isalnum(static_cast<unsigned char>(s[j])) || s[j] == '.'))
                        j++;
                    out += "(" + s.substr(i, j - i) + ")";
                    i = j;
                }
            } else {
                out += s[i++];
            }
        }
        s = out;

     
        for (size_t i = 0; i < s.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if (c < 128) s[i] = static_cast<char>(std::tolower(c));
            if (c == ',' && i > 0 && i + 1 < s.size() &&
                std::isdigit(static_cast<unsigned char>(s[i - 1])) &&
                std::isdigit(static_cast<unsigned char>(s[i + 1])))
                s[i] = '.';
        }
        return s;
    }

    static std::string normalizarNombre(const std::string& p) {
        static const std::map<std::string, std::string> alias = {
            {"sen", "sin"}, {"tg", "tan"}, {"ctg", "cot"}, {"cotg", "cot"},
            {"arcsin", "asin"}, {"arcsen", "asin"}, {"arccos", "acos"},
            {"arctan", "atan"}, {"arctg", "atan"},
            {"arccot", "acot"}, {"arcctg", "acot"}, {"arccotg", "acot"}
        };
        auto it = alias.find(p);
        return it != alias.end() ? it->second : p;
    }

    static bool esLiteral(const Token& t) {
        return t.tipo == tipoToken::Numero && !t.texto.empty() &&
               (std::isdigit(static_cast<unsigned char>(t.texto[0])) || t.texto[0] == '.');
    }

    Lexer::Lexer(std::string entrada) : entrada_(normalizar(std::move(entrada))) {}

    std::vector<Token> Lexer::tokenizar() {
        std::vector<Token> tokens;
        pos_ = 0;

        while (pos_ < entrada_.size()) {
            char c = entrada_[pos_];

            if (std::isspace(static_cast<unsigned char>(c))) { pos_++; continue; }

            Token actual(tipoToken::Fin);

            if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') {
                actual = leerNumero();
            } else if (std::isalpha(static_cast<unsigned char>(c))) {
                actual = leerPalabra();
            } else if (std::string("+-*/^").find(c) != std::string::npos) {
                actual = Token(tipoToken::Operador, std::string(1, c));
                pos_++;
            } else if (c == '(') {
                actual = Token(tipoToken::ParentesisIzq, "(");
                pos_++;
            } else if (c == ')') {
                actual = Token(tipoToken::ParentesisDer, ")");
                pos_++;
            } else if (static_cast<unsigned char>(c) >= 128) {
                throw std::runtime_error("Simbolo no reconocido en la expresion");
            } else {
                throw std::runtime_error(std::string("Caracter no valido: ") + c);
            }

            if (!tokens.empty() && necesitaMultiplicacion(tokens.back(), actual))
                tokens.push_back(Token(tipoToken::Operador, "*"));

            tokens.push_back(actual);
        }
        tokens.push_back(Token(tipoToken::Fin));
        return tokens;
    }

    Token Lexer::leerNumero() {
        size_t inicio = pos_;
        while (pos_ < entrada_.size() &&
               (std::isdigit(static_cast<unsigned char>(entrada_[pos_])) || entrada_[pos_] == '.'))
            pos_++;
        std::string texto = entrada_.substr(inicio, pos_ - inicio);

        size_t usados = 0;
        double valor = 0.0;
        try { valor = std::stod(texto, &usados); }
        catch (...) { throw std::runtime_error("Numero mal formado: " + texto); }
        if (usados != texto.size())
            throw std::runtime_error("Numero mal formado: " + texto);

        return Token(tipoToken::Numero, texto, valor);
    }

    Token Lexer::leerPalabra() {
        size_t inicio = pos_;
        size_t fin = pos_;
        while (fin < entrada_.size() && std::isalpha(static_cast<unsigned char>(entrada_[fin])))
            fin++;
        std::string corrida = entrada_.substr(inicio, fin - inicio);

        for (size_t len = corrida.size(); len > 0; --len) {
            std::string nombre = normalizarNombre(corrida.substr(0, len));

            Token* encontrado = nullptr;
            Token t(tipoToken::Fin);
            if (nombre == "x")       { t = Token(tipoToken::Variable, nombre); encontrado = &t; }
            else if (nombre == "pi") { t = Token(tipoToken::Numero, nombre, std::acos(-1.0)); encontrado = &t; }
            else if (nombre == "e")  { t = Token(tipoToken::Numero, nombre, std::exp(1.0)); encontrado = &t; }
            else if (esFuncion(nombre)) { t = Token(tipoToken::Funcion, nombre); encontrado = &t; }

            if (encontrado) {
                pos_ = inicio + len;
                return t;
            }
        }
        pos_ = fin;
        throw std::runtime_error("Palabra no reconocida: " + corrida);
    }

    bool Lexer::esFuncion(const std::string& palabra) const {
        static const std::set<std::string> funciones =
            {"sin", "cos", "tan", "cot", "asin", "acos", "atan", "acot",
             "ln", "log", "exp", "sqrt", "abs"};
        return funciones.count(palabra) > 0;
    }

    bool Lexer::necesitaMultiplicacion(const Token& anterior, const Token& actual) const {
        bool izquierdaOk = anterior.tipo == tipoToken::Numero ||
                           anterior.tipo == tipoToken::Variable ||
                           anterior.tipo == tipoToken::ParentesisDer;

        bool derechaOk = actual.tipo == tipoToken::Numero ||
                         actual.tipo == tipoToken::Variable ||
                         actual.tipo == tipoToken::Funcion ||
                         actual.tipo == tipoToken::ParentesisIzq;

        if (esLiteral(anterior) && esLiteral(actual)) return false;

        return izquierdaOk && derechaOk;
    }
}
