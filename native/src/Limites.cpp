#include "../include/Limites.h"
#include "../include/Evaluador.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <sstream>
#include <vector>

namespace calculo {

    namespace {

        constexpr int PUNTOS = 8;

        struct Lateral {
            TipoLimite tipo = TipoLimite::Indefinido;
            double valor = 0.0;
            std::vector<double> xs;
            std::vector<double> ys;
        };

        int signo(double v) { return v > 0 ? 1 : (v < 0 ? -1 : 0); }

        std::string num(double v) {
            if (std::isnan(v)) return "indefinido";
            if (std::isinf(v)) return v > 0 ? "+inf" : "-inf";
            char buf[48];
            std::snprintf(buf, sizeof buf, "%.10g", v);
            return buf;
        }

        // 1.9999999 -> 2 ; evita imprimir -0
        double limpiar(double v) {
            const double r = std::round(v);
            if (std::fabs(v - r) < 1e-6) return r == 0 ? 0.0 : r;
            return v;
        }

        std::string numLimpio(double v) {
            char buf[48];
            std::snprintf(buf, sizeof buf, "%.6g", limpiar(v));
            return buf;
        }

        // Decide hacia dónde va la sucesión usando 4 valores consecutivos
        // y[fin-4 .. fin-1] (cada vez más cerca del punto).
        void clasificarVentana(Lateral& L, size_t fin) {
            const std::vector<double>& y = L.ys;
            const double y5 = y[fin - 4], y6 = y[fin - 3], y7 = y[fin - 2], y8 = y[fin - 1];

            L.tipo = TipoLimite::NoExiste;

            // f no existe cerca del punto
            if (std::isnan(y6) || std::isnan(y7) || std::isnan(y8) || std::isnan(y5)) {
                L.tipo = TipoLimite::Indefinido;
                return;
            }

            // Desbordamiento a infinito
            if (std::isinf(y8)) {
                const int s = signo(y8);
                if (signo(y7) == s && signo(y6) == s) {
                    L.tipo = s > 0 ? TipoLimite::MasInfinito : TipoLimite::MenosInfinito;
                }
                return;
            }
            if (std::isinf(y5) || std::isinf(y6) || std::isinf(y7)) return;

            const double d0 = y6 - y5, d1 = y7 - y6, d2 = y8 - y7;
            const double escala = 1.0 + std::fabs(y8);

            // 1) Ya estable: los últimos valores casi no cambian
            if (std::fabs(d2) <= 1e-9 * escala && std::fabs(d1) <= 1e-6 * escala) {
                L.tipo = TipoLimite::Finito;
                L.valor = y8;
                return;
            }

            // 2) Convergencia geométrica: extrapolación de Aitken
            if (d0 != 0.0 && d1 != 0.0) {
                const double r1 = d1 / d0, r2 = d2 / d1;
                if (std::fabs(r1) < 0.95 && std::fabs(r2) < 0.95 &&
                    std::fabs(r2 - r1) <= 0.25) {
                    L.tipo = TipoLimite::Finito;
                    L.valor = y8 + d2 * r2 / (1.0 - r2);
                    return;
                }
            }

            // 3) Estable con tolerancia más amplia
            if (std::fabs(d2) <= 1e-6 * escala && std::fabs(d1) <= 1e-5 * escala) {
                L.tipo = TipoLimite::Finito;
                L.valor = y8;
                return;
            }

            // 4) Crece sin cota con signo constante
            const int s = signo(y8);
            if (s != 0 && signo(y7) == s && signo(y6) == s &&
                std::fabs(y6) < std::fabs(y7) && std::fabs(y7) < std::fabs(y8) &&
                std::fabs(y8) >= 3.0) {
                L.tipo = s > 0 ? TipoLimite::MasInfinito : TipoLimite::MenosInfinito;
                return;
            }

            // 5) Oscila o no converge
            L.tipo = TipoLimite::NoExiste;
        }

        // Muy cerca del punto, la resta de números casi iguales introduce ruido
        // (por ejemplo 1 - cos(1e-8) = 0). Si la ventana más cercana no se
        // comporta bien, se retrocede a puntos menos cercanos.
        void clasificar(Lateral& L) {
            bool huboIndefinido = false;
            for (size_t fin = L.ys.size(); fin >= 5; --fin) {
                clasificarVentana(L, fin);
                if (L.tipo == TipoLimite::Finito ||
                    L.tipo == TipoLimite::MasInfinito ||
                    L.tipo == TipoLimite::MenosInfinito) return;
                // Con NaN (p. ej. inf/inf por desbordamiento) tambien se retrocede
                // a ventanas mas cercanas, donde f todavia se puede evaluar.
                if (L.tipo == TipoLimite::Indefinido) huboIndefinido = true;
            }
            L.tipo = huboIndefinido ? TipoLimite::Indefinido : TipoLimite::NoExiste;
        }

        Lateral evaluarLateral(const NodoPtr& f, const std::vector<double>& xs) {
            Lateral L;
            L.xs = xs;
            for (double x : xs) L.ys.push_back(evaluar(f, x));
            clasificar(L);
            return L;
        }

        // Puntos que se acercan a `a` por un lado: a +- 10^-k
        std::vector<double> puntosFinitos(double a, int lado) {
            std::vector<double> xs;
            double h = 1.0;
            for (int k = 1; k <= PUNTOS; ++k) {
                h /= 10.0;
                xs.push_back(a + lado * h);
            }
            return xs;
        }

        // Puntos que se alejan: +-10^(2k)
        std::vector<double> puntosInfinito(int s) {
            std::vector<double> xs;
            double x = 1.0;
            for (int k = 1; k <= PUNTOS; ++k) {
                x *= 100.0;
                xs.push_back(s * x);
            }
            return xs;
        }

        // Puntos que se alejan despacio: +-10*2^k (10, 20, 40 ... 1280).
        // Sirven cuando f desborda con los puntos muy grandes (inf/inf = NaN),
        // por ejemplo e^x/(e^x+1).
        std::vector<double> puntosInfinitoSuave(int s) {
            std::vector<double> xs;
            double x = 10.0;
            for (int k = 1; k <= PUNTOS; ++k) {
                xs.push_back(s * x);
                x *= 2.0;
            }
            return xs;
        }

        std::string bloque(const std::string& titulo, const Lateral& L) {
            std::ostringstream ss;
            ss << titulo << "\n";
            char buf[160];
            std::snprintf(buf, sizeof buf, "  %-20s %s\n", "x", "f(x)");
            ss << buf;
            for (size_t i = 0; i < L.xs.size(); ++i) {
                std::snprintf(buf, sizeof buf, "  %-20s %s\n",
                              num(L.xs[i]).c_str(), num(L.ys[i]).c_str());
                ss << buf;
            }
            return ss.str();
        }

        std::string describir(const Lateral& L) {
            switch (L.tipo) {
                case TipoLimite::Finito:        return "tiende a " + numLimpio(L.valor);
                case TipoLimite::MasInfinito:   return "tiende a +∞";
                case TipoLimite::MenosInfinito: return "tiende a -∞";
                case TipoLimite::Indefinido:    return "no está definida";
                default:                        return "no converge (oscila)";
            }
        }

        void desdeLateral(ResultadoLimite& R, const Lateral& L) {
            R.tipo = L.tipo;
            R.valor = limpiar(L.valor);
            switch (L.tipo) {
                case TipoLimite::Finito:        R.veredicto = "L = " + numLimpio(L.valor); break;
                case TipoLimite::MasInfinito:   R.veredicto = "L = +∞"; break;
                case TipoLimite::MenosInfinito: R.veredicto = "L = -∞"; break;
                default:                        R.veredicto = "NO existe"; break;
            }
        }

    } // namespace

    ResultadoLimite calcularLimite(const NodoPtr& f, double a, Lado lado) {
        ResultadoLimite R;
        std::ostringstream tabla;

        // ---- Límites en el infinito ----
        if (std::isinf(a)) {
            const int s = a > 0 ? 1 : -1;
            Lateral L = evaluarLateral(f, puntosInfinito(s));
            if (L.tipo == TipoLimite::Indefinido) {
                const Lateral suave = evaluarLateral(f, puntosInfinitoSuave(s));
                if (suave.tipo != TipoLimite::Indefinido) L = suave;
            }
            tabla << bloque(s > 0 ? "Cuando x crece (x -> +inf)"
                                  : "Cuando x decrece (x -> -inf)", L);
            desdeLateral(R, L);
            switch (L.tipo) {
                case TipoLimite::Finito:
                    R.motivo = "f(x) se estabiliza cerca de " + numLimpio(L.valor) +
                               ": la recta y = " + numLimpio(L.valor) +
                               " es una asíntota horizontal."; break;
                case TipoLimite::MasInfinito:
                    R.motivo = "f(x) crece sin cota hacia +∞."; break;
                case TipoLimite::MenosInfinito:
                    R.motivo = "f(x) decrece sin cota hacia -∞."; break;
                case TipoLimite::Indefinido:
                    R.motivo = "f no está definida para valores tan " +
                               std::string(s > 0 ? "grandes." : "pequeños."); break;
                default:
                    R.motivo = "f(x) no se acerca a ningún valor (oscila)."; break;
            }
            R.tabla = tabla.str();
            return R;
        }

        // ---- Sustitución directa ----
        const double fa = evaluar(f, a);
        tabla << "Sustitución directa: ";
        if (std::isfinite(fa)) tabla << "f(" << num(a) << ") = " << num(fa) << "\n\n";
        else                   tabla << "f(" << num(a) << ") no está definida\n\n";

        const std::string pa = num(a);

        // ---- Un solo lado ----
        if (lado != Lado::Ambos) {
            const int dir = (lado == Lado::Derecho) ? 1 : -1;
            const Lateral L = evaluarLateral(f, puntosFinitos(a, dir));
            tabla << bloque(dir > 0 ? "Por la derecha (x -> " + pa + "+)"
                                    : "Por la izquierda (x -> " + pa + "-)", L);
            desdeLateral(R, L);
            const std::string ladoTxt = dir > 0 ? "derecha" : "izquierda";
            if (L.tipo == TipoLimite::Indefinido)
                R.motivo = "f no está definida cerca de " + pa + " por la " + ladoTxt + ".";
            else if (L.tipo == TipoLimite::NoExiste)
                R.motivo = "f(x) no se acerca a ningún valor por la " + ladoTxt + " (oscila).";
            else
                R.motivo = "Límite lateral por la " + ladoTxt + ": f(x) " + describir(L) + ".";
            R.tabla = tabla.str();
            return R;
        }

        // ---- Bilateral ----
        const Lateral izq = evaluarLateral(f, puntosFinitos(a, -1));
        const Lateral der = evaluarLateral(f, puntosFinitos(a, +1));
        tabla << bloque("Por la izquierda (x -> " + pa + "-)", izq) << "\n"
              << bloque("Por la derecha (x -> " + pa + "+)", der);

        const bool ambosFinitos = izq.tipo == TipoLimite::Finito && der.tipo == TipoLimite::Finito;
        const double tol = 1e-5 * (1.0 + std::fabs(izq.valor));

        if (ambosFinitos && std::fabs(izq.valor - der.valor) <= tol) {
            const double v = (izq.valor + der.valor) / 2.0;
            R.tipo = TipoLimite::Finito;
            R.valor = limpiar(v);
            R.veredicto = "L = " + numLimpio(v);
            R.motivo = "Los dos límites laterales coinciden en " + numLimpio(v) + ".";
        } else if (izq.tipo == der.tipo &&
                   (izq.tipo == TipoLimite::MasInfinito || izq.tipo == TipoLimite::MenosInfinito)) {
            const bool mas = izq.tipo == TipoLimite::MasInfinito;
            R.tipo = izq.tipo;
            R.veredicto = mas ? "L = +∞" : "L = -∞";
            R.motivo = std::string("Por ambos lados f(x) ") +
                       (mas ? "crece sin cota hacia +∞." : "decrece sin cota hacia -∞.");
        } else {
            R.tipo = TipoLimite::NoExiste;
            R.veredicto = "NO existe";
            if (izq.tipo == TipoLimite::Indefinido || der.tipo == TipoLimite::Indefinido) {
                R.motivo = "Por la izquierda f " + describir(izq) +
                           " y por la derecha f " + describir(der) +
                           ". Para que exista el límite, f debe estar definida a ambos lados.";
            } else if (izq.tipo == TipoLimite::NoExiste && der.tipo == TipoLimite::NoExiste) {
                R.motivo = "f(x) oscila y no se acerca a ningún valor cuando x -> " + pa + ".";
            } else {
                R.motivo = "Los límites laterales no coinciden: por la izquierda f(x) " +
                           describir(izq) + " y por la derecha f(x) " + describir(der) + ".";
            }
        }

        R.tabla = tabla.str();
        return R;
    }

    std::string formatearLimite(const ResultadoLimite& r) {
        std::ostringstream ss;
        ss << r.tabla << "\nResultado: " << r.veredicto << "\n" << r.motivo << "\n";
        return ss.str();
    }
}
