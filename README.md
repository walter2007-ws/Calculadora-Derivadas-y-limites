# Calculadora de Derivadas y Límites

Aplicación móvil desarrollada en Flutter que calcula derivadas y límites de funciones de una variable real `x`. El motor matemático está escrito en C++17 y se consume desde Dart mediante FFI. La función puede escribirse con un teclado matemático propio o leerse desde una fotografía del ejercicio.

## 1. Descripción general

### Qué es

Una calculadora simbólica y numérica orientada a estudiantes de cálculo diferencial. Recibe una expresión en texto plano, la convierte en un árbol de sintaxis abstracta y, según el modo elegido, devuelve la derivada, la resolución paso a paso, la derivada por definición o un límite.

### Qué problema resuelve

- Calcular la derivada simplificada de una función y mostrarla en notación matemática (LaTeX renderizado).
- Simplificar expresiones trigonométricas aplicando identidades (pitagóricas, ángulo doble, cocientes, paridad e inversas), de modo que el resultado se presente en su forma más corta.
- Mostrar la resolución de una derivada indicando la regla aplicada en cada paso (suma, producto, cociente, potencia, cadena, etc.).
- Comprobar si una derivada existe en un punto mediante el cociente incremental con h tendiendo a 0.
- Calcular límites en un punto (bilaterales o laterales) y en el infinito, indicando si el límite existe y por qué.
- Para límites en el infinito de cocientes de polinomios, reproducir el procedimiento algebraico habitual de cuaderno: dividir entre la mayor potencia del denominador, tender a cero los términos `c/x^k` y evaluar, mostrando el resultado final en un recuadro rojo.
- Leer el ejercicio desde una foto (cámara o galería) mediante un modelo de IA y cargarlo en la aplicación.

### Propósito

Servir como herramienta de apoyo y verificación para ejercicios de derivadas y límites, con un motor de cálculo propio, sin depender de servicios externos para las operaciones matemáticas. El único componente que requiere conexión a internet es la lectura de ejercicios desde imagen.

## 2. Arquitectura y tecnologías

### Visión general

La aplicación se divide en dos capas:

1. Capa de interfaz en Dart/Flutter (`lib/`): captura de la entrada, vista previa, selección de modo y presentación de resultados.
2. Capa de cálculo en C++17 (`native/`): análisis léxico y sintáctico, evaluación, derivación, simplificación (algebraica y trigonométrica), generación de LaTeX y cálculo de límites. Se compila como la biblioteca compartida `libcalculo.so` y expone una API en C.

La comunicación entre ambas se hace con `dart:ffi` y el paquete `ffi`. Las funciones nativas devuelven cadenas reservadas con `malloc`; Dart las lee y las libera con `calc_liberar`. Los errores se reportan devolviendo `nullptr` y guardando el mensaje, que se recupera con `calc_error`.

### Framework y SDK

- Flutter con Dart. El archivo `pubspec.yaml` exige `sdk: ^3.14.2`.
- Material 3 (`useMaterial3: true`).
- El código usa características de Dart 3 (records, `switch` como expresión y cláusulas `when`).

### Dependencias definidas en pubspec.yaml

| Paquete | Versión | Uso |
|---|---|---|
| `ffi` | ^2.1.0 | Interoperabilidad con la biblioteca nativa (cadenas UTF-8, `calloc`). |
| `http` | ^1.2.0 | Petición HTTP al servicio de IA para leer ejercicios desde imagen. |
| `image_picker` | ^1.1.0 | Captura de foto con la cámara o selección desde la galería. |
| `flutter_image_compress` | ^2.3.0 | Reducción y compresión de la imagen antes de enviarla. |
| `flutter_math_fork` | ^0.7.4 | Renderizado de fórmulas LaTeX en pantalla. |
| `cupertino_icons` | ^1.0.8 | Íconos estilo iOS. |

Dependencias de desarrollo: `flutter_test`, `flutter_lints` (^6.0.0) y `flutter_launcher_icons` (^0.14.4, configurado para Android e iOS con una imagen dentro de `assets/icon/`).

### Módulos nativos (carpeta native/)

Espacio de nombres `calculo`. Los archivos compilados por `CMakeLists.txt` son:

| Archivo | Responsabilidad |
|---|---|
| `Nodo.cpp` / `Nodo.h` | Nodo del árbol de expresión (`Numero`, `Variable`, `Suma`, `Resta`, `Multiplicacion`, `Division`, `Potencia`, `Negativo`, `Funcion`) y funciones constructoras. |
| `Lexer.cpp` / `Lexer.h` | Normaliza la entrada y la convierte en tokens. Inserta la multiplicación implícita. |
| `Parser.cpp` / `Parser_App.h` | Analizador sintáctico descendente recursivo que construye el árbol. |
| `Evaluador.cpp` | Evalúa el árbol para un valor de `x`. |
| `Derivada.cpp` | Derivación simbólica (`derivarCrudo`) y derivada simplificada (`derivar`). |
| `Simplificador.cpp` | Plegado de constantes e identidades algebraicas (sumar 0, multiplicar por 1, etc.). Al final de cada nodo delega en `simplificarTrig` para aplicar identidades trigonométricas. |
| `Trigonometria.cpp` / `Trigonometria.h` | Identidades trigonométricas que reducen la expresión: pitagóricas, ángulo doble, cocientes `sin/cos`, paridad e inversas (ver la sección "Identidades trigonométricas"). |
| `DerivadaPasos.cpp` | Genera la resolución paso a paso, indicando la regla aplicada. |
| `DerivadaDefinicion.cpp` | Derivada por definición con h = 10^-k, k = 1..7, por ambos lados. |
| `Limites.cpp` | Cálculo numérico de límites en un punto y en el infinito. |
| `LimitePasos.cpp` | Procedimiento algebraico para límites en el infinito de cocientes de polinomios. |
| `Latex.cpp` | Convierte el árbol a LaTeX con paréntesis y fracciones correctos. |
| `Utilidades.cpp` | `parsearTexto` (texto a árbol) y `aTexto` (árbol a texto plano). |
| `api_c.cpp` | API en C exportada para FFI. |

Otros archivos de `native/`:

- `main.cpp`: programa de consola de pruebas. Solo se compila fuera de Android (ejecutable `prueba`).
- `ClienteIA.cpp` / `ClienteIA.h`: cliente HTTP genérico para lectura de imágenes. No está incluido en la lista `FUENTES` del `CMakeLists.txt`, por lo que no forma parte de la biblioteca compilada. La lectura de imágenes que usa la aplicación está implementada en Dart (`lib/cliente_ia.dart`).
- `lib/json.hpp`: biblioteca JSON de terceros referenciada por `ClienteIA.cpp`.

### Funciones exportadas por la API C

`calc_derivar`, `calc_pasos`, `calc_latex`, `calc_derivada_latex`, `calc_definicion`, `calc_limite`, `calc_limite_pasos`, `calc_evaluar`, `calc_error` y `calc_liberar`. En Dart se enlazan en `lib/calculo.dart`.

### Configuración de plataforma

- Android: la compilación nativa se integra con `externalNativeBuild` apuntando a `../../native/CMakeLists.txt`. Usa Java 17, Gradle 9.5.0 (wrapper), plugin de Android 9.3.1 y plugin de Kotlin 2.4.20. El manifiesto declara el permiso `INTERNET`.
- iOS: `lib/calculo.dart` carga los símbolos con `DynamicLibrary.process()`, lo que supone que el código nativo esté enlazado en el binario de la aplicación. En los archivos de configuración analizados no hay una integración de compilación nativa para iOS; debe verificarse en la carpeta `ios/` antes de compilar para esa plataforma.
- Otras plataformas: el repositorio contiene las carpetas generadas por Flutter para `linux`, `macos`, `windows` y `web`, pero `calculo.dart` solo contempla Android e iOS al cargar la biblioteca nativa.

## 3. Funcionamiento interno

### Flujo de una expresión

1. **Captura.** El usuario escribe en el campo `f(x) =` o usa el teclado matemático integrado (teclas `x`, `^`, `(`, `)`, `/`, `+`, `-`, `*`, `pi`, `e` y funciones `sin()`, `cos()`, `tan()`, `ln()`, `log()`, `sqrt()`, `abs()`, `exp()`). Las teclas de función insertan los paréntesis y dejan el cursor dentro.
2. **Vista previa en vivo.** Cada cambio del texto llama a `calc_latex`. Si la expresión es válida, se muestra renderizada con `flutter_math_fork`. Si está incompleta (por ejemplo `x+`), se conserva la última vista válida atenuada y se muestra el aviso "Expresión incompleta o no válida".
3. **Análisis léxico (`Lexer`).** Normaliza símbolos Unicode (`²`, `³`, `⁴`, `×`, `·`, `÷`, signos menos tipográficos, `π`, `√`), pasa a minúsculas, convierte la coma decimal entre dígitos en punto, traduce alias de funciones (por ejemplo `sen` a `sin`, `tg` a `tan`) y genera tokens. Inserta el operador `*` cuando hay multiplicación implícita (`2x`, `3(x+1)`, `x sin(x)`).
4. **Análisis sintáctico (`Parser`).** Construye el árbol con esta gramática, de menor a mayor precedencia: expresión (suma y resta), término (multiplicación y división), unario (signo), potencia (`^`) y primario (número, variable, función con paréntesis o expresión entre paréntesis). Ante errores lanza mensajes descriptivos, por ejemplo "Falta cerrar un parentesis ')'".
5. **Cálculo.** Según el modo seleccionado:
   - **Derivada:** `derivarCrudo` aplica las reglas de derivación sobre el árbol y `simplificar` reduce el resultado, incluyendo las identidades trigonométricas. Cubre suma, resta, signo, producto, cociente, potencia con exponente constante, con base constante y general (derivación logarítmica), y regla de la cadena para `sin`, `cos`, `tan`, `cot`, `asin`, `acos`, `atan`, `acot`, `ln`, `log` (base 10), `exp`, `sqrt` y `abs`.
   - **Pasos:** `derivarConPasos` recorre el árbol y genera líneas con nivel, tipo (`paso`, `regla`, `final`), etiqueta y fórmula LaTeX: regla aplicada, partes identificadas, derivadas parciales, sustitución y simplificación. Las subexpresiones no triviales se derivan en niveles anidados. El paso "Simplificamos" refleja las identidades trigonométricas cuando se aplican.
   - **Definición:** evalúa el cociente incremental con h = 10^-k (k de 1 a 7) por la derecha y por la izquierda en el punto `x0`, y decide si ambos laterales convergen y coinciden.
   - **Límite:** si el punto es infinito, primero intenta `calc_limite_pasos` (procedimiento algebraico). Si la función no es un cociente de polinomios, esa función devuelve cadena vacía y se usa el cálculo numérico de `Limites.cpp`: sustitución directa más una tabla de aproximaciones. Para puntos finitos analiza los lados izquierdo y derecho con 8 puntos a distancia 10^-k; para infinito usa puntos 10^(2k) y, si la función desborda, una secuencia más lenta. Clasifica el resultado como finito, +∞, -∞, indefinido o inexistente, con una frase de motivo.
6. **Presentación.** Dart recibe el texto devuelto y lo muestra en una tarjeta de resultado.

### Identidades trigonométricas

El módulo `Trigonometria.cpp` se ejecuta dentro de `simplificar`, una vez que los hijos de cada nodo ya están simplificados. Solo aplica identidades que acortan la expresión, por lo que el proceso siempre termina y no se generan ciclos. Si ninguna identidad aplica, el árbol queda exactamente igual que antes; el comportamiento para expresiones sin trigonometría no cambia.

| Familia | Identidades |
|---|---|
| Pitagóricas | `sin²u + cos²u = 1` (con cualquier coeficiente común), `1 - sin²u = cos²u`, `1 - cos²u = sin²u`, `1 + tan²u = 1/cos²u`, `1 + cot²u = 1/sin²u` |
| Ángulo doble | `cos²u - sin²u = cos(2u)`, `1 - 2sin²u = cos(2u)`, `2cos²u - 1 = cos(2u)`, `2·sin u·cos u = sin(2u)` |
| Cocientes | `sin u / cos u = tan u`, `cos u / sin u = cot u`, y sus potencias (`sin²u / cos²u = tan²u`) y múltiplos (`2sin u / cos u = 2tan u`) |
| Paridad | `sin(-u) = -sin u`, `cos(-u) = cos u`, `tan(-u) = -tan u`, `cot(-u) = -cot u`, `asin(-u) = -asin u`, `atan(-u) = -atan u` |
| Inversas | `sin(asin u) = u`, `cos(acos u) = u`, `tan(atan u) = u`, `cot(acot u) = u` |

Los valores notables (por ejemplo `sin(0)`, `cos(pi)`) no necesitan una regla propia: `simplificar` ya los resuelve al evaluar las funciones con argumento numérico.

Ejemplos de simplificación:

| Expresión | Resultado |
|---|---|
| `sin(x)^2 + cos(x)^2` | `1` |
| `3*sin(x)^2 + 3*cos(x)^2` | `3` |
| `1 - sin(x)^2` | `cos(x)^2` |
| `cos(x)^2 - sin(x)^2` | `cos(2*x)` |
| `1 - 2*sin(x)^2` | `cos(2*x)` |
| `2*sin(x)*cos(x)` | `sin(2*x)` |
| `sin(x)/cos(x)` | `tan(x)` |
| `-sin(x)/cos(x)` | `-tan(x)` |
| `1 + tan(x)^2` | `1/cos(x)^2` |
| `tan(-2*x)` | `-tan(2*x)` |
| `sin(asin(x/4))` | `x/4` |

Detalles de funcionamiento:

- Las sumas y restas se aplanan en una lista de términos (coeficiente por producto de factores), de modo que las identidades se reconocen aunque los términos estén en cualquier orden o anidados en varios niveles.
- Los términos semejantes formados solo por funciones trigonométricas se combinan (por ejemplo, `cos²u - cos²u` pasa a `0`).
- La construcción del doble ángulo absorbe el coeficiente numérico: el doble de `3x` se escribe `6x`, no `2*3x`.
- Para evitar bucles, la recursión de simplificación tiene un límite de profundidad.

### Presentación de resultados

- **Derivada:** bloque verde con `f'(x) = ...` renderizado en LaTeX.
- **Pasos:** lista de pasos con la regla en color de acento, sangría con borde lateral para los niveles anidados y el resultado final en un bloque destacado.
- **Límite con procedimiento algebraico:** pasos y resultado final dentro de un recuadro rojo.
- **Límite numérico:** si el límite existe, el valor se muestra en el recuadro rojo (convertido a fracción cuando es posible) seguido de la tabla de aproximación; si no existe, se muestra un bloque rojo con el motivo.
- **Definición:** veredicto (existe o no existe), motivo y tabla de cocientes por ambos lados.
- La tarjeta incluye un botón para copiar el resultado y otro para copiar el LaTeX de la derivada.

### Lectura de ejercicios desde imagen

1. El usuario pulsa el botón de cámara o de galería (`image_picker`).
2. La imagen se comprime a un máximo de 1500 px de lado con calidad 80 (`flutter_image_compress`).
3. `ClienteIA` (`lib/cliente_ia.dart`) la envía en base64 a la API de Gemini con un prompt que exige una respuesta JSON con los campos `tipo`, `expresion` y `x0`. El modelo configurado en `main.dart` es `gemini-3.5-flash-lite`.
4. La respuesta se valida. Los tipos aceptados por el cliente son `derivada`, `limite`, `dominio` y `rango`. La pantalla solo actúa sobre `limite` (cambia al modo Límite y rellena `x tiende a`) y `derivada`; para los otros tipos únicamente se carga la expresión.
5. La función leída aparece en el campo de texto, junto con una miniatura y el aviso de revisarla antes de calcular.

Si la clave no se proporciona, la lectura de imágenes muestra el error "Falta la API key". El resto de funciones no depende de ella.

### Pantallas y navegación

La aplicación tiene una única pantalla (`Pantalla`), sin navegación entre rutas. Su distribución es:

- **Cabecera:** título y selector de modo con cuatro segmentos: Derivada, Pasos, Definición y Límite.
- **Zona central (desplazable):** campo de función, vista previa en LaTeX, campos adicionales según el modo, teclado matemático y zona de resultado.
  - Modo Definición: campo `Punto x0`.
  - Modo Límite: campo `x tiende a`, atajos `+∞` y `-∞`, y selector de lado (Izquierda, Ambos, Derecha). El selector de lado se desactiva cuando el punto es infinito.
  - Si no hay resultado, se ofrecen ejemplos tocables: `x^3 + 2x`, `sin(x^2)`, `x*sin(x)`, `ln(x)/x`, `e^x * cos(x)`.
- **Barra inferior fija:** botón de cámara, botón de galería y botón Calcular.

Al cambiar de modo con un resultado o error visible, la aplicación recalcula automáticamente.

## 4. Estructura del proyecto

```
.
|-- lib/
|   |-- main.dart            Interfaz, tema, pantalla única y tarjeta de resultado
|   |-- calculo.dart         Enlace FFI con libcalculo.so y clase Calculo
|   `-- cliente_ia.dart      Cliente HTTP para leer ejercicios desde imagen
|-- native/
|   |-- CMakeLists.txt       Define la biblioteca compartida "calculo" (C++17)
|   |-- main.cpp             Programa de consola de pruebas (fuera de Android)
|   |-- include/             Cabeceras (.h) del motor
|   |-- src/                 Implementación: lexer, parser, derivadas, simplificación,
|   |                        trigonometría, límites, LaTeX, API C
|   `-- lib/
|       `-- json.hpp         Biblioteca JSON de terceros (usada por ClienteIA.cpp)
|-- android/                 Proyecto Android (Gradle Kotlin DSL, integración CMake)
|-- ios/                     Proyecto iOS generado por Flutter
|-- assets/
|   `-- icon/                Imagen usada por flutter_launcher_icons
|-- test/                    Carpeta de pruebas de Flutter
|-- linux/ macos/ windows/ web/   Plataformas generadas por Flutter
|-- pubspec.yaml             Dependencias y configuración de Flutter
|-- analysis_options.yaml    Reglas de análisis estático
`-- README.md
```

## 5. Requisitos previos e instalación

### Requisitos

- Flutter con una versión de Dart igual o superior a 3.14.2 (requisito de `pubspec.yaml`). Verificar con `flutter --version`.
- JDK 17 (las opciones de compilación de Android y Kotlin apuntan a Java 17).
- Android SDK con:
  - Android NDK (la versión la determina Flutter mediante `flutter.ndkVersion`).
  - CMake 3.18 o superior (instalable desde el SDK Manager de Android Studio).
- Gradle 9.5.0: lo descarga el wrapper del proyecto automáticamente.
- Un emulador Android o un dispositivo físico con depuración USB.
- Opcional: una clave de API de Gemini para la lectura de ejercicios desde imagen.
- Opcional, para probar el motor sin Flutter: un compilador con soporte de C++17 y CMake 3.18 o superior.

Comprobar el entorno:

```bash
flutter doctor
```

### Clonar e instalar dependencias

```bash
git clone https://github.com/walter2007-ws/Calculadora-Derivadas-y-limites.git
cd Calculadora-Derivadas-y-limites
flutter pub get
```

### Ejecutar

Con un emulador o dispositivo conectado (se puede listar con `flutter devices`):

```bash
flutter run --dart-define=GEMINI_API_KEY=tu_clave
```

Sin clave, la aplicación funciona, pero la lectura desde imagen mostrará un error:

```bash
flutter run
```

Generar un APK de lanzamiento:

```bash
flutter build apk --release --dart-define=GEMINI_API_KEY=tu_clave
```

El archivo resultante queda en `build/app/outputs/flutter-apk/app-release.apk`. Si se modifica el código nativo en `native/` (por ejemplo, al agregar un archivo `.cpp`), conviene ejecutar `flutter clean` antes de recompilar, y registrar el nuevo archivo en la lista de fuentes de `native/CMakeLists.txt`.

### Generar los íconos de la aplicación (opcional)

```bash
dart run flutter_launcher_icons
```

### Probar solo el motor nativo (opcional, fuera de Android)

```bash
cd native
cmake -S . -B build
cmake --build build
./build/prueba
```

El ejecutable `prueba` compara derivadas simbólicas con derivadas numéricas para una lista de funciones y muestra un caso de derivada por definición donde la derivada no existe (`abs(x)` en 0).

## 6. Uso de la aplicación

### Sintaxis soportada

| Elemento | Forma admitida |
|---|---|
| Variable | `x` (única variable) |
| Números | Enteros y decimales, con punto o con coma (`2.5`, `2,5`) |
| Operadores | `+`, `-`, `*`, `/`, `^` |
| Agrupación | Paréntesis `( )` |
| Constantes | `pi`, `e` |
| Funciones | `sin`, `cos`, `tan`, `cot`, `asin`, `acos`, `atan`, `acot`, `ln`, `log` (base 10), `exp`, `sqrt`, `abs` |
| Alias de funciones | `sen`, `tg`, `ctg`, `cotg`, `arcsin`, `arcsen`, `arccos`, `arctan`, `arctg`, `arccot`, `arcctg`, `arccotg` |
| Multiplicación implícita | `3x^2`, `2pi`, `3(x+1)`, `x sin(x)` |
| Símbolos Unicode | `²`, `³`, `⁴`, `×`, `·`, `÷`, `π`, `√x`, `√(x+1)` |
| Mayúsculas | Se convierten a minúsculas |

Las funciones siempre requieren paréntesis: `sin(x)`, no `sin x`.

### Ejemplos en modo Derivada

| Entrada | Regla principal involucrada |
|---|---|
| `x^3 + 2x` | Potencia y suma |
| `x*sin(x)` | Producto |
| `ln(x)/x` | Cociente |
| `sin(x^2)` | Cadena |
| `e^x * cos(x)` | Exponencial y producto |
| `x^x` | Derivación logarítmica |
| `sqrt(x)` | Raíz cuadrada |
| `arctg(x)` | Inversa trigonométrica con alias |

El modo Pasos acepta las mismas expresiones y muestra la regla aplicada en cada nivel. Las expresiones trigonométricas se presentan ya simplificadas con las identidades descritas en la sección 3.

### Ejemplos en modo Definición

Se escribe la función y el valor de `Punto x0`:

| Función | x0 | Resultado esperado |
|---|---|---|
| `x^3 + 2x` | `0.5` | La derivada existe, con valor cercano a 2.75 |
| `abs(x)` | `0` | La derivada no existe (los límites laterales difieren) |

### Ejemplos en modo Límite

En `x tiende a` se escribe un número, `inf` o `-inf` (también se aceptan `∞`, `-∞`, `infinito`). Para puntos finitos se elige el lado: Izquierda, Ambos o Derecha.

| Función | x tiende a | Resultado |
|---|---|---|
| `(3*x^2-5*x+2)/(7*x^2+1)` | `inf` | `3/7`, con el procedimiento de dividir entre `x^2` |
| `(5*x+4)/(2*x^2-3)` | `inf` | `0`, con el procedimiento algebraico |
| `(x^2+1)/(x+3)` | `inf` | `+∞` (el grado del numerador es mayor) |
| `sin(x)/x` | `0` | `1`, por aproximación numérica |
| `1/x` | `0` (Ambos) | No existe: los límites laterales no coinciden |

Para límites en el infinito de cocientes de polinomios, el resultado se calcula con el procedimiento algebraico. Cuando el grado del numerador es mayor que el del denominador, se compara el grado y se determina el signo de `+∞` o `-∞` (que depende de la paridad de la diferencia de grados si x tiende a `-inf`). Con funciones no polinómicas (`sin`, `exp`, raíces, etc.) o con puntos finitos se usa la aproximación numérica.

### Lectura desde imagen

1. Pulsar el botón de cámara o galería de la barra inferior.
2. Esperar a que la función aparezca en el campo de texto. Si el ejercicio es un límite, la aplicación cambia al modo Límite y rellena `x tiende a`.
3. Revisar la expresión leída y corregirla si es necesario.
4. Pulsar Calcular.

## Limitaciones conocidas

- Solo se admite una variable (`x`).
- El procedimiento paso a paso de límites existe únicamente para cocientes de polinomios cuando x tiende a infinito. No hay desarrollo algebraico (factorización, racionalización) para límites en puntos finitos.
- Los límites numéricos y la derivada por definición son aproximaciones: no constituyen una demostración.
- La derivada no admite una función cuya derivada no esté en la tabla de reglas implementada; en ese caso devuelve el error "No se como derivar la funcion".
- El cliente de imágenes acepta los tipos `dominio` y `rango`, pero la aplicación no tiene modos de cálculo para ellos.
- Las identidades trigonométricas se aplican solo a patrones exactos: los términos deben ser potencias o productos de funciones trigonométricas con el mismo argumento. Una expresión con factores adicionales, como `x*sin(x)*cos(x)`, no se transforma. El producto `sin(x)*cos(x)` con coeficiente 1 tampoco se convierte en `sin(2x)/2`, porque no resulta más corto; con coeficientes pares (2, 4, ...) sí.
- Las identidades con funciones inversas, como `sin(asin(u)) = u`, solo son válidas donde `asin(u)` está definida (|u| <= 1). La simplificación no modifica el dominio que se calcule sobre la expresión original.
- Al aplicarse una identidad, el orden de los términos de la suma puede cambiar (por ejemplo, las constantes pasan al final).
