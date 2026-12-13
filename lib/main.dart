import 'dart:typed_data';

import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:flutter_image_compress/flutter_image_compress.dart';
import 'package:flutter_math_fork/flutter_math.dart';
import 'package:image_picker/image_picker.dart';

import 'calculo.dart';
import 'cliente_ia.dart';

// La clave se pasa al compilar: --dart-define=GEMINI_API_KEY=tu_clave
const String _claveGemini = String.fromEnvironment('GEMINI_API_KEY');
const String _modelo = 'gemini-3.5-flash-lite';

// Fuente serif del sistema para las expresiones en texto plano.
const String _fuenteMath = 'serif';

enum Modo { derivada, pasos, definicion, limite }

void main() => runApp(const DerivadasApp());

// ---------------------------------------------------------------------------
// Paleta: verde institucional, blanco/grises neutros, rojo puntual y
// esmeralda para estados activos.
// ---------------------------------------------------------------------------
class _Paleta {
  // Verde institucional
  static const verde = Color(0xFF006633);
  static const verdeOscuro = Color(0xFF00522A);
  // Esmeralda: estados activos, íconos
  static const esmeralda = Color(0xFF08865A);
  static const tinte = Color(0xFFE6F4EC);
  static const tinteBorde = Color(0xFFB9DCC9);
  // Rojo institucional: alertas, etiquetas, acciones destacadas
  static const rojo = Color(0xFFCE1126);
  static const rojoClaro = Color(0xFFFDE8EA);
  static const rojoOscuro = Color(0xFF8C0B1B);
  // Neutros
  static const fondo = Color(0xFFF4F6F9);
  static const blanco = Color(0xFFFFFFFF);
  static const carbon = Color(0xFF222222);
  static const gris = Color(0xFF5F6670);
  static const borde = Color(0xFFDDE2E8);
}

class DerivadasApp extends StatelessWidget {
  const DerivadasApp({super.key});

  ThemeData _tema() {
    final esquema = ColorScheme.fromSeed(seedColor: _Paleta.verde).copyWith(
      primary: _Paleta.verde,
      onPrimary: _Paleta.blanco,
      secondary: _Paleta.esmeralda,
      tertiary: _Paleta.esmeralda,
      error: _Paleta.rojo,
      onError: _Paleta.blanco,
      surface: _Paleta.blanco,
      onSurface: _Paleta.carbon,
      onSurfaceVariant: _Paleta.gris,
      outlineVariant: _Paleta.borde,
      primaryContainer: _Paleta.tinte,
      onPrimaryContainer: _Paleta.verdeOscuro,
      errorContainer: _Paleta.rojoClaro,
      onErrorContainer: _Paleta.rojoOscuro,
      surfaceContainerLowest: _Paleta.blanco,
    );
    return ThemeData(
      useMaterial3: true,
      colorScheme: esquema,
      scaffoldBackgroundColor: _Paleta.fondo,
      filledButtonTheme: FilledButtonThemeData(
        style: FilledButton.styleFrom(
          backgroundColor: _Paleta.verde,
          foregroundColor: _Paleta.blanco,
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.circular(14),
          ),
        ),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Derivadas',
      debugShowCheckedModeBanner: false,
      theme: _tema(),
      themeMode: ThemeMode.light,
      home: const Pantalla(),
    );
  }
}

// ---------------------------------------------------------------------------
// Utilidades de formato
// ---------------------------------------------------------------------------
bool _envuelto(String t) {
  if (t.length < 2 || t[0] != '(' || t[t.length - 1] != ')') return false;
  var prof = 0;
  for (var i = 0; i < t.length; i++) {
    if (t[i] == '(') {
      prof++;
    } else if (t[i] == ')') {
      prof--;
      if (prof == 0 && i < t.length - 1) return false;
    }
  }
  return true;
}

/// Quita los paréntesis exteriores sobrantes y usa · para multiplicar.
String _bonito(String s) {
  var t = s.trim();
  while (_envuelto(t)) {
    t = t.substring(1, t.length - 1);
  }
  return t.replaceAll('*', '·');
}

String? _fraccionTex(double v) {
  if (v.isNaN || v.isInfinite) return null;
  if (v == v.roundToDouble()) return v.toInt().toString();
  final neg = v < 0;
  final x = v.abs();
  var h0 = 0, h1 = 1, k0 = 1, k1 = 0;
  var y = x;
  for (var i = 0; i < 12; i++) {
    final a = y.floor();
    final h2 = a * h1 + h0, k2 = a * k1 + k0;
    h0 = h1; h1 = h2; k0 = k1; k1 = k2;
    if ((x - h1 / k1).abs() < 1e-5 * (1 + x)) break;
    final f = y - a;
    if (f < 1e-12) break;
    y = 1 / f;
  }
  if (k1 > 1000 || (x - h1 / k1).abs() > 1e-5 * (1 + x)) return null;
  if (k1 == 1) return '${neg ? '-' : ''}$h1';
  return '${neg ? '-' : ''}\\frac{$h1}{$k1}';
}

String _texLimite(String veredicto) {
  final s = veredicto.replaceFirst('L = ', '').trim();
  if (s == '+∞') return r'+\infty';
  if (s == '-∞') return r'-\infty';
  final v = double.tryParse(s);
  return (v == null ? null : _fraccionTex(v)) ?? s;
}

/// Resultado encerrado en un recuadro rojo, como en el cuaderno.
Widget _cajaLimite(String tex,
    {required Color borde, required Color fondo, required Color texto}) {
  return Align(
    alignment: Alignment.centerLeft,
    child: Container(
      padding: const EdgeInsets.symmetric(horizontal: 18, vertical: 10),
      decoration: BoxDecoration(
        color: fondo,
        border: Border.all(color: borde, width: 2.5),
        borderRadius: BorderRadius.circular(4),
      ),
      child: _Formula(tex, tam: 32, color: texto, alterno: tex),
    ),
  );
}
/// Decoración común de los campos de texto.
InputDecoration _decoracion({
  required String etiqueta,
  String? prefijo,
  String? ayuda,
  Widget? sufijo,
}) {
  OutlineInputBorder borde(Color c, [double ancho = 1]) => OutlineInputBorder(
        borderRadius: BorderRadius.circular(14),
        borderSide: BorderSide(color: c, width: ancho),
      );
  return InputDecoration(
    labelText: etiqueta,
    prefixText: prefijo,
    prefixStyle: const TextStyle(
      fontFamily: _fuenteMath,
      fontSize: 22,
      color: _Paleta.gris,
    ),
    helperText: ayuda,
    suffixIcon: sufijo,
    filled: true,
    fillColor: _Paleta.blanco,
    border: borde(_Paleta.borde),
    enabledBorder: borde(_Paleta.borde),
    focusedBorder: borde(_Paleta.verde, 2),
    floatingLabelStyle: const TextStyle(color: _Paleta.verde),
  );
}

/// Dibuja una fórmula LaTeX. Si no se puede interpretar, muestra el texto de
/// respaldo. Siempre recibe un color explícito.
class _Formula extends StatelessWidget {
  const _Formula(
    this.tex, {
    required this.tam,
    required this.color,
    required this.alterno,
  });

  final String tex;
  final double tam;
  final Color color;
  final String alterno;

  @override
  Widget build(BuildContext context) {
    return SingleChildScrollView(
      scrollDirection: Axis.horizontal,
      child: Math.tex(
        tex,
        textStyle: TextStyle(fontSize: tam, color: color),
        onErrorFallback: (_) => Text(
          alterno,
          style: TextStyle(
            fontFamily: _fuenteMath,
            fontSize: tam * 0.8,
            color: color,
          ),
        ),
      ),
    );
  }
}

/// Tecla del teclado matemático.
class _Tecla extends StatelessWidget {
  const _Tecla(this.etiqueta, this.esFuncion, this.alPulsar);

  final String etiqueta;
  final bool esFuncion;
  final VoidCallback alPulsar;

  @override
  Widget build(BuildContext context) {
    return Material(
      color: esFuncion ? _Paleta.tinte : _Paleta.blanco,
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(10),
        side: BorderSide(
          color: esFuncion ? _Paleta.tinteBorde : _Paleta.borde,
        ),
      ),
      child: InkWell(
        customBorder: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(10),
        ),
        onTap: alPulsar,
        child: Center(
          child: Padding(
            padding: const EdgeInsets.symmetric(horizontal: 4),
            child: FittedBox(
              fit: BoxFit.scaleDown,
              child: Text(
                etiqueta,
                style: TextStyle(
                  fontFamily: _fuenteMath,
                  fontSize: 16,
                  fontWeight: esFuncion ? FontWeight.w600 : FontWeight.w500,
                  color: esFuncion ? _Paleta.verdeOscuro : _Paleta.carbon,
                ),
              ),
            ),
          ),
        ),
      ),
    );
  }
}

// ---------------------------------------------------------------------------
// Pantalla principal
// ---------------------------------------------------------------------------
class Pantalla extends StatefulWidget {
  const Pantalla({super.key});

  @override
  State<Pantalla> createState() => _PantallaState();
}

class _PantallaState extends State<Pantalla> {
  final _fx = TextEditingController(text: 'x^3 + 2x');
  final _x0 = TextEditingController(text: '0.5');
  final _a = TextEditingController(text: '0');
  LadoLimite _lado = LadoLimite.ambos;
  final _fxFoco = FocusNode();

  Modo _modo = Modo.derivada;
  bool _leyendo = false;
  Uint8List? _foto;

  // Vista previa en vivo de lo que se escribe
  String? _latexFuncion;
  bool _latexInvalido = false;

  // Último resultado
  String? _resultado;
  String? _error;
  Modo _modoResultado = Modo.derivada;
  String _exprResultado = '';
  String? _latexEntradaRes;
  String? _latexDerivRes;

  // Teclado: primero operadores y constantes, luego funciones.
  static const List<(String, int)> _teclasBase = [
    ('x', 0), ('^', 0), ('(', 0), (')', 0), ('/', 0),
    ('+', 0), ('-', 0), ('*', 0), ('pi', 0), ('e', 0),
  ];
  static const List<(String, int)> _teclasFuncion = [
    ('sin()', 1), ('cos()', 1), ('tan()', 1), ('ln()', 1), ('log()', 1),
    ('sqrt()', 1), ('abs()', 1), ('exp()', 1),
  ];

  static const List<String> _ejemplos = [
    'x^3 + 2x',
    'sin(x^2)',
    'x*sin(x)',
    'ln(x)/x',
    'e^x * cos(x)',
  ];

  @override
  void initState() {
    super.initState();
    _calcularVista();
    _fx.addListener(() {
      if (_calcularVista()) setState(() {});
    });
  }

  @override
  void dispose() {
    _fx.dispose();
    _x0.dispose();
    _a.dispose();
    _fxFoco.dispose();
    super.dispose();
  }

  /// Actualiza la vista previa. Devuelve true si algo cambió.
  /// Mientras la expresión está incompleta ("x+"), conserva la última vista
  /// válida y marca el estado como inválido.
  bool _calcularVista() {
    final texto = _fx.text.trim();
    String? nuevo = _latexFuncion;
    var invalido = false;

    if (texto.isEmpty) {
      nuevo = null;
    } else {
      try {
        nuevo = Calculo.latex(texto);
      } on CalculoException {
        invalido = true;
      }
    }

    final cambio = nuevo != _latexFuncion || invalido != _latexInvalido;
    _latexFuncion = nuevo;
    _latexInvalido = invalido;
    return cambio;
  }

  // Inserta texto en la posición del cursor.
  void _insertar(String t, {int retroceso = 0}) {
    final sel = _fx.selection;
    final texto = _fx.text;
    final ini = sel.isValid ? sel.start : texto.length;
    final fin = sel.isValid ? sel.end : texto.length;
    _fx.value = TextEditingValue(
      text: texto.replaceRange(ini, fin, t),
      selection: TextSelection.collapsed(offset: ini + t.length - retroceso),
    );
    _fxFoco.requestFocus();
  }

  /// Convierte el texto del punto "a": número, inf, +inf, -inf, ∞, -∞.
  double? _parsearPunto(String t) {
    final s = t.trim().toLowerCase().replaceAll(',', '.').replaceAll('−', '-');
    const mas = ['inf', '+inf', '∞', '+∞', 'infinito', '+infinito'];
    const menos = ['-inf', '-∞', '-infinito'];
    if (mas.contains(s)) return double.infinity;
    if (menos.contains(s)) return double.negativeInfinity;
    return double.tryParse(s);
  }

  void _calcular() {
    FocusScope.of(context).unfocus();
    final expr = _fx.text.trim();
    if (expr.isEmpty) {
      setState(() {
        _error = 'Escribe una función o toma una foto.';
        _resultado = null;
      });
      return;
    }
    try {
      late final String r;
      switch (_modo) {
        case Modo.derivada:
          r = Calculo.derivar(expr);
        case Modo.pasos:
          r = Calculo.pasos(expr);
        case Modo.definicion:
          final x0 = double.tryParse(_x0.text.trim().replaceAll(',', '.'));
          if (x0 == null) {
            throw CalculoException('El valor de x0 no es un número válido.');
          }
          r = Calculo.definicion(expr, x0);
        case Modo.limite:
          final a = _parsearPunto(_a.text);
          if (a == null) {
            throw CalculoException(
                'El valor de "x tiende a" no es válido. Usa un número, inf o -inf.');
          }
          final pasosLim = a.isInfinite ? Calculo.limitePasos(expr, a) : '';
          r = pasosLim.isNotEmpty ? pasosLim : Calculo.limite(expr, a, _lado);
      }

      // LaTeX de la entrada y de la derivada (si falla, se usa texto plano)
      String? latIn;
      String? latDer;
      try {
        latIn = Calculo.latex(expr);
        if (_modo == Modo.derivada || _modo == Modo.pasos) {
          latDer = Calculo.derivadaLatex(expr);
        }
      } on CalculoException {
        // se queda en null
      }

      setState(() {
        _resultado = r;
        _error = null;
        _modoResultado = _modo;
        _exprResultado = expr;
        _latexEntradaRes = latIn;
        _latexDerivRes = latDer;
      });
    } on CalculoException catch (e) {
      setState(() {
        _error = e.mensaje;
        _resultado = null;
      });
    }
  }

  Future<void> _leerImagen(ImageSource fuente) async {
    final foto = await ImagePicker().pickImage(source: fuente);
    if (foto == null) return;

    setState(() {
      _leyendo = true;
      _error = null;
    });
    try {
      final Uint8List? bytes = await FlutterImageCompress.compressWithFile(
        foto.path,
        minWidth: 1500,
        minHeight: 1500,
        quality: 80,
      );
      if (bytes == null) throw Exception('No se pudo procesar la imagen.');

    final ej = await ClienteIA(apiKey: _claveGemini, modelo: _modelo)
          .leerEjercicio(bytes);

      if (!mounted) return;
      _fx.text = ej.expresion;
      setState(() {
        _foto = bytes;
        _resultado = null;
        switch (ej.tipo) {
          case 'limite':
            _modo = Modo.limite;
            final a = ej.x0!;
            _a.text = a.isInfinite
                ? (a > 0 ? 'inf' : '-inf')
                : (a % 1 == 0 ? a.toInt().toString() : a.toString());
          case 'derivada':
            if (_modo == Modo.limite) _modo = Modo.derivada;
        }
      });
    } catch (e) {
      if (!mounted) return;
      setState(() {
        _error = e.toString().replaceFirst('Exception: ', '');
        _resultado = null;
      });
    } finally {
      if (mounted) setState(() => _leyendo = false);
    }
  }

  void _usarEjemplo(String e) {
    _fx.text = e;
    setState(() => _foto = null);
    _calcular();
  }

  // -------------------------------------------------------------------------
  // Interfaz
  //   Arriba (cabecera verde):  título + selector de modo
  //   Centro:                   función, vista previa, teclado, resultado
  //   Abajo (barra fija):       cámara, galería y Calcular
  // -------------------------------------------------------------------------
  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        backgroundColor: _Paleta.verde,
        foregroundColor: _Paleta.blanco,
        elevation: 0,
        scrolledUnderElevation: 0,
        centerTitle: false,
        title: const Text(
          'Calculadora límites y derivadas',
          style: TextStyle(
            fontFamily: _fuenteMath,
            fontWeight: FontWeight.w700,
            fontSize: 22,
          ),
        ),
        bottom: PreferredSize(
          preferredSize: const Size.fromHeight(64),
          child: Padding(
            padding: const EdgeInsets.fromLTRB(16, 0, 16, 14),
            child: _selectorModo(),
          ),
        ),
      ),
      body: SafeArea(
        child: ListView(
          keyboardDismissBehavior: ScrollViewKeyboardDismissBehavior.onDrag,
          padding: const EdgeInsets.fromLTRB(16, 16, 16, 24),
          children: [
            _seccionFuncion(),
            const SizedBox(height: 20),
            _zonaResultado(),
          ],
        ),
      ),
      bottomNavigationBar: _barraAcciones(),
    );
  }

  Widget _selectorModo() {
    return SegmentedButton<Modo>(
      showSelectedIcon: false,
      style: SegmentedButton.styleFrom(
        foregroundColor: _Paleta.blanco,
        backgroundColor: _Paleta.verde,
        selectedForegroundColor: _Paleta.verdeOscuro,
        selectedBackgroundColor: _Paleta.blanco,
        side: const BorderSide(color: Color(0x99FFFFFF)),
        padding: const EdgeInsets.symmetric(horizontal: 2),
      ),
      segments: [
        for (final (m, etiqueta) in const [
          (Modo.derivada, 'Derivada'),
          (Modo.pasos, 'Pasos'),
          (Modo.definicion, 'Definición'),
          (Modo.limite, 'Límite'),
        ])
          ButtonSegment(
            value: m,
            label: FittedBox(
              fit: BoxFit.scaleDown,
              child: Text(etiqueta, maxLines: 1, softWrap: false),
            ),
          ),
      ],
      selected: {_modo},
      onSelectionChanged: (s) {
        setState(() => _modo = s.first);
        if (_resultado != null || _error != null) _calcular();
      },
    );
  }

  // Barra inferior fija: al alcance del pulgar.
  Widget _barraAcciones() {
    Widget botonImagen(IconData icono, String ayuda, ImageSource fuente) {
      return IconButton.outlined(
        tooltip: ayuda,
        onPressed: _leyendo ? null : () => _leerImagen(fuente),
        icon: Icon(icono),
        style: IconButton.styleFrom(
          foregroundColor: _Paleta.verde,
          side: const BorderSide(color: _Paleta.verde, width: 1.5),
          fixedSize: const Size(52, 52),
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.circular(14),
          ),
        ),
      );
    }

    return Container(
      decoration: const BoxDecoration(
        color: _Paleta.blanco,
        border: Border(top: BorderSide(color: _Paleta.borde)),
      ),
      padding: const EdgeInsets.fromLTRB(16, 10, 16, 10),
      child: SafeArea(
        top: false,
        child: Row(
          children: [
            botonImagen(Icons.photo_camera_outlined, 'Tomar foto', ImageSource.camera),
            const SizedBox(width: 8),
            botonImagen(Icons.photo_outlined, 'Galería', ImageSource.gallery),
            const SizedBox(width: 12),
            Expanded(
              child: SizedBox(
                height: 52,
                child: FilledButton.icon(
                  onPressed: _leyendo ? null : _calcular,
                  icon: const Icon(Icons.calculate_outlined),
                  label: const Text('Calcular', style: TextStyle(fontSize: 17)),
                ),
              ),
            ),
          ],
        ),
      ),
    );
  }

  Widget _vistaPrevia() {
    final Widget contenido;
    if (_latexFuncion == null) {
      contenido = Text(
        _latexInvalido
            ? 'Expresión incompleta o no válida'
            : 'Aquí verás tu función con notación matemática',
        style: const TextStyle(color: _Paleta.gris),
      );
    } else {
      contenido = Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          Opacity(
            opacity: _latexInvalido ? 0.4 : 1,
            child: _Formula(
              'f(x) = $_latexFuncion',
              tam: 26,
              color: _Paleta.carbon,
              alterno: 'f(x) = ${_fx.text.trim()}',
            ),
          ),
          if (_latexInvalido)
            const Padding(
              padding: EdgeInsets.only(top: 6),
              child: Text(
                'Expresión incompleta o no válida',
                style: TextStyle(color: _Paleta.rojo, fontSize: 12),
              ),
            ),
        ],
      );
    }

    return Container(
      width: double.infinity,
      constraints: const BoxConstraints(minHeight: 84),
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 14),
      alignment: Alignment.center,
      decoration: BoxDecoration(
        color: _Paleta.blanco,
        borderRadius: BorderRadius.circular(14),
        border: Border.all(color: _Paleta.borde),
      ),
      child: contenido,
    );
  }

  Widget _tecladoMatematico() {
    Widget rejilla(List<(String, int)> teclas, bool esFuncion) {
      return GridView.count(
        crossAxisCount: 5,
        shrinkWrap: true,
        physics: const NeverScrollableScrollPhysics(),
        mainAxisSpacing: 6,
        crossAxisSpacing: 6,
        childAspectRatio: 1.5,
        children: [
          for (final t in teclas)
            _Tecla(t.$1, esFuncion, () => _insertar(t.$1, retroceso: t.$2)),
        ],
      );
    }

    return Container(
      padding: const EdgeInsets.all(10),
      decoration: BoxDecoration(
        color: _Paleta.blanco,
        borderRadius: BorderRadius.circular(14),
        border: Border.all(color: _Paleta.borde),
      ),
      child: Column(
        children: [
          rejilla(_teclasBase, false),
          const SizedBox(height: 8),
          rejilla(_teclasFuncion, true),
        ],
      ),
    );
  }

  Widget _campoX0() {
    return TextField(
      controller: _x0,
      keyboardType: const TextInputType.numberWithOptions(
        decimal: true,
        signed: true,
      ),
      onSubmitted: (_) => _calcular(),
      decoration: _decoracion(
        etiqueta: 'Punto x0',
        ayuda: 'Se calcula el límite del cociente incremental en x0.',
      ),
    );
  }

  Widget _camposLimite() {
    final infinito = _parsearPunto(_a.text)?.isInfinite ?? false;
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        TextField(
          controller: _a,
          onChanged: (_) => setState(() {}),
          onSubmitted: (_) => _calcular(),
          keyboardType: TextInputType.text,
          decoration: _decoracion(
            etiqueta: 'x tiende a',
            ayuda: 'Un número, inf o -inf',
          ),
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            for (final (txt, valor) in const [('+∞', 'inf'), ('−∞', '-inf')])
              Padding(
                padding: const EdgeInsets.only(right: 8),
                child: ActionChip(
                  backgroundColor: _Paleta.blanco,
                  side: const BorderSide(color: _Paleta.tinteBorde),
                  label: Text(
                    txt,
                    style: const TextStyle(
                      fontSize: 16,
                      color: _Paleta.verdeOscuro,
                      fontWeight: FontWeight.w600,
                    ),
                  ),
                  onPressed: () => setState(() => _a.text = valor),
                ),
              ),
          ],
        ),
        const SizedBox(height: 4),
        Opacity(
          opacity: infinito ? 0.4 : 1,
          child: IgnorePointer(
            ignoring: infinito,
            child: SizedBox(
              width: double.infinity,
              child: SegmentedButton<LadoLimite>(
                showSelectedIcon: false,
                style: SegmentedButton.styleFrom(
                  foregroundColor: _Paleta.carbon,
                  backgroundColor: _Paleta.blanco,
                  selectedForegroundColor: _Paleta.verdeOscuro,
                  selectedBackgroundColor: _Paleta.tinte,
                  side: const BorderSide(color: _Paleta.borde),
                ),
                segments: const [
                  ButtonSegment(
                    value: LadoLimite.izquierdo,
                    label: Text('Izquierda'),
                  ),
                  ButtonSegment(value: LadoLimite.ambos, label: Text('Ambos')),
                  ButtonSegment(
                    value: LadoLimite.derecho,
                    label: Text('Derecha'),
                  ),
                ],
                selected: {_lado},
                onSelectionChanged: (s) => setState(() => _lado = s.first),
              ),
            ),
          ),
        ),
      ],
    );
  }

  Widget _seccionFuncion() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        TextField(
          controller: _fx,
          focusNode: _fxFoco,
          autocorrect: false,
          enableSuggestions: false,
          textInputAction: TextInputAction.done,
          onSubmitted: (_) => _calcular(),
          style: const TextStyle(fontFamily: _fuenteMath, fontSize: 22),
          decoration: _decoracion(
            etiqueta: 'Función',
            prefijo: 'f(x) = ',
            sufijo: IconButton(
              tooltip: 'Borrar',
              icon: const Icon(Icons.close, color: _Paleta.rojo),
              onPressed: () {
                _fx.clear();
                setState(() {
                  _foto = null;
                  _resultado = null;
                  _error = null;
                });
              },
            ),
          ),
        ),
        const SizedBox(height: 10),
        _vistaPrevia(),
        if (_modo == Modo.definicion) ...[
          const SizedBox(height: 12),
          _campoX0(),
        ],
        if (_modo == Modo.limite) ...[
          const SizedBox(height: 12),
          _camposLimite(),
        ],
        const SizedBox(height: 12),
        _tecladoMatematico(),
        if (_leyendo) ...[
          const SizedBox(height: 12),
          const LinearProgressIndicator(
            color: _Paleta.esmeralda,
            backgroundColor: _Paleta.tinte,
          ),
          const SizedBox(height: 6),
          const Text(
            'Leyendo la función de la imagen…',
            style: TextStyle(color: _Paleta.gris),
          ),
        ] else if (_foto != null) ...[
          const SizedBox(height: 12),
          Row(
            children: [
              ClipRRect(
                borderRadius: BorderRadius.circular(10),
                child: Image.memory(_foto!, width: 56, height: 56, fit: BoxFit.cover),
              ),
              const SizedBox(width: 12),
              const Expanded(
                child: Text(
                  'Función leída de la foto. Revísala antes de calcular.',
                  style: TextStyle(color: _Paleta.gris),
                ),
              ),
            ],
          ),
        ],
      ],
    );
  }

  Widget _zonaResultado() {
    if (_error != null) {
      return Container(
        padding: const EdgeInsets.all(16),
        decoration: BoxDecoration(
          color: _Paleta.rojoClaro,
          borderRadius: BorderRadius.circular(14),
          border: Border.all(color: _Paleta.rojo),
        ),
        child: Row(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Icon(Icons.error_outline, color: _Paleta.rojo),
            const SizedBox(width: 12),
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    _error!,
                    style: const TextStyle(
                      color: _Paleta.rojoOscuro,
                      fontWeight: FontWeight.w600,
                    ),
                  ),
                  const SizedBox(height: 4),
                  const Text(
                    'Corrige la función en el campo de arriba y vuelve a calcular.',
                    style: TextStyle(color: _Paleta.rojoOscuro),
                  ),
                ],
              ),
            ),
          ],
        ),
      );
    }

    if (_resultado != null) {
      return _TarjetaResultado(
        modo: _modoResultado,
        expr: _exprResultado,
        texto: _resultado!,
        latexEntrada: _latexEntradaRes,
        latexDerivada: _latexDerivRes,
      );
    }

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Text(
          'Prueba con',
          style: Theme.of(context).textTheme.labelLarge?.copyWith(
                color: _Paleta.gris,
              ),
        ),
        const SizedBox(height: 8),
        Wrap(
          spacing: 8,
          runSpacing: 4,
          children: [
            for (final e in _ejemplos)
              ActionChip(
                backgroundColor: _Paleta.blanco,
                side: const BorderSide(color: _Paleta.tinteBorde),
                label: Text(
                  _bonito(e),
                  style: const TextStyle(
                    fontFamily: _fuenteMath,
                    fontSize: 15,
                    color: _Paleta.verdeOscuro,
                  ),
                ),
                onPressed: () => _usarEjemplo(e),
              ),
          ],
        ),
      ],
    );
  }
}

// ---------------------------------------------------------------------------
// Tarjeta de resultado
// ---------------------------------------------------------------------------
class _TarjetaResultado extends StatelessWidget {
  const _TarjetaResultado({
    required this.modo,
    required this.expr,
    required this.texto,
    required this.latexEntrada,
    required this.latexDerivada,
  });

  final Modo modo;
  final String expr;
  final String texto;
  final String? latexEntrada;
  final String? latexDerivada;

  /// Texto que se copia con el botón. En "paso a paso" se arma una versión
  /// legible (etiqueta: fórmula) en vez del texto crudo con tabuladores.
  String get _paraCopiar {
    if (modo == Modo.derivada) return _bonito(texto);
    final esPasos = modo == Modo.pasos || (modo == Modo.limite && texto.contains('\t'));
    if (!esPasos) return texto;
    if (modo != Modo.pasos) return texto;
    final b = StringBuffer();
    for (final l in texto.split('\n')) {
      final c = l.split('\t');
      if (c.length < 4) continue;
      final sangria = '  ' * (int.tryParse(c[0]) ?? 0);
      b.writeln('$sangria${c[2]}: ${c[3]}');
    }
    return b.toString().trim();
  }

  @override
  Widget build(BuildContext context) {
    final titulo = switch (modo) {
      Modo.derivada => 'Derivada',
      Modo.pasos => 'Resolución paso a paso',
      Modo.limite when texto.contains('\t') => _cuerpoPasos(context, limite: true),
      Modo.definicion || Modo.limite => _cuerpoDefinicion(context),
      Modo.definicion => 'Derivada por definición',
      Modo.limite => 'Límite',
    };

    return Container(
      padding: const EdgeInsets.fromLTRB(16, 8, 8, 16),
      decoration: BoxDecoration(
        color: _Paleta.blanco,
        borderRadius: BorderRadius.circular(16),
        border: Border.all(color: _Paleta.borde),
      ),
      child: SelectionArea(
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              children: [
                Expanded(
                  child: Text(
                    titulo,
                    style: Theme.of(context).textTheme.titleMedium?.copyWith(
                          color: _Paleta.verde,
                          fontWeight: FontWeight.w700,
                        ),
                  ),
                ),
                if (latexDerivada != null)
                  IconButton(
                    tooltip: 'Copiar LaTeX',
                    color: _Paleta.esmeralda,
                    icon: const Icon(Icons.data_object),
                    onPressed: () {
                      Clipboard.setData(ClipboardData(text: latexDerivada!));
                      ScaffoldMessenger.of(context).showSnackBar(
                        const SnackBar(content: Text('LaTeX copiado')),
                      );
                    },
                  ),
                IconButton(
                  tooltip: 'Copiar',
                  color: _Paleta.esmeralda,
                  icon: const Icon(Icons.copy_rounded),
                  onPressed: () {
                    Clipboard.setData(ClipboardData(text: _paraCopiar));
                    ScaffoldMessenger.of(context).showSnackBar(
                      const SnackBar(content: Text('Resultado copiado')),
                    );
                  },
                ),
              ],
            ),
            Padding(
              padding: const EdgeInsets.only(right: 8),
              child: latexEntrada != null
                  ? _Formula(
                      'f(x) = $latexEntrada',
                      tam: 20,
                      color: _Paleta.gris,
                      alterno: 'f(x) = ${_bonito(expr)}',
                    )
                  : Text(
                      'f(x) = ${_bonito(expr)}',
                      style: const TextStyle(
                        fontFamily: _fuenteMath,
                        fontSize: 16,
                        color: _Paleta.gris,
                      ),
                    ),
            ),
            const SizedBox(height: 14),
            Padding(
              padding: const EdgeInsets.only(right: 8),
              child: switch (modo) {
                Modo.derivada => _respuesta(context, "f'(x) = ${_bonito(texto)}"),
                Modo.pasos => _cuerpoPasos(context),
                Modo.definicion || Modo.limite => _cuerpoDefinicion(context),
              },
            ),
          ],
        ),
      ),
    );
  }

  // La respuesta final: bloque verde institucional con texto blanco.
  Widget _cajaRespuesta(Widget hijo) {
    return Container(
      width: double.infinity,
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 14),
      decoration: BoxDecoration(
        color: _Paleta.verde,
        borderRadius: BorderRadius.circular(14),
      ),
      child: hijo,
    );
  }

  Widget _respuesta(BuildContext context, String plano) {
    return _cajaRespuesta(
      latexDerivada != null
          ? _Formula(
              "f'(x) = $latexDerivada",
              tam: 26,
              color: _Paleta.blanco,
              alterno: plano,
            )
          : Text(
              plano,
              style: const TextStyle(
                fontFamily: _fuenteMath,
                fontSize: 22,
                fontWeight: FontWeight.w600,
                color: _Paleta.blanco,
              ),
            ),
    );
  }

  // Igual que _respuesta, pero recibe el LaTeX ya completo ("f'(x) = ...").
  Widget _respuestaTex(String tex) {
    return _cajaRespuesta(
      _Formula(tex, tam: 26, color: _Paleta.blanco, alterno: tex),
    );
  }

  // Cada línea: nivel \t tipo \t texto \t latex
    Widget _cuerpoPasos(BuildContext context, {bool limite = false}) {
    final pasos = <Widget>[];
    String? finalTex;

    for (final linea in texto.split('\n')) {
      if (linea.trim().isEmpty) continue;
      final c = linea.split('\t');
      if (c.length < 4) continue;

      final nivel = int.tryParse(c[0]) ?? 0;
      final tipo = c[1];
      final etiqueta = c[2];
      final tex = c[3];

      // El resultado final va aparte, en el bloque verde.
      if (tipo == 'final') {
        finalTex = tex;
        continue;
      }

      final esRegla = tipo == 'regla';
      final esResultado = etiqueta == 'Resultado';
      final colorEtiqueta = esRegla
          ? _Paleta.rojo
          : esResultado
              ? _Paleta.esmeralda
              : _Paleta.carbon;

      pasos.add(
        Container(
          margin: EdgeInsets.only(left: nivel * 12.0, top: 8),
          padding: EdgeInsets.only(left: nivel > 0 ? 10 : 0),
          decoration: nivel > 0
              ? const BoxDecoration(
                  border: Border(
                    left: BorderSide(color: _Paleta.tinteBorde, width: 3),
                  ),
                )
              : null,
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(
                etiqueta,
                style: TextStyle(
                  fontSize: 13,
                  height: 1.3,
                  fontWeight: esRegla ||
                          esResultado ||
                          etiqueta.startsWith('Derivamos')
                      ? FontWeight.w700
                      : FontWeight.w500,
                  color: colorEtiqueta,
                ),
              ),
              const SizedBox(height: 2),
              _Formula(
                tex,
                tam: esRegla ? 17 : 19,
                color: _Paleta.carbon,
                alterno: tex,
              ),
            ],
          ),
        ),
      );
    }

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        ...pasos,
        if (finalTex != null) ...[
          const SizedBox(height: 16),
          if (limite) ...[
            Text('Resultado',
                style: TextStyle(fontWeight: FontWeight.w700, color: /*COLOR_TITULO*/)),
            const SizedBox(height: 8),
            _cajaLimite(finalTex, borde: /*BORDE*/, fondo: /*FONDO*/, texto: /*TEXTO*/),
          ] else
            _respuestaTex(/* tus argumentos actuales */ finalTex),
        ],
      ],
    );
  }

  Widget _cuerpoDefinicion(BuildContext context) {
    final lineas = texto.split('\n');
    final idx = lineas.indexWhere((l) => l.startsWith('Resultado:'));
    if (idx == -1) return _tablaMono(texto);

    final veredicto = lineas[idx].replaceFirst('Resultado: ', '');
    var motivo = '';
    for (var i = idx + 1; i < lineas.length; i++) {
      if (lineas[i].trim().isNotEmpty) {
        motivo = lineas[i].trim();
        break;
      }
    }
    final existe = !veredicto.contains('NO existe');
    final tabla = lineas.sublist(0, idx).join('\n').trim();
        if (modo == Modo.limite && existe) {
      return Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          _cajaLimite(_texLimite(veredicto),
              borde: /*BORDE*/, fondo: /*FONDO*/, texto: /*TEXTO*/),
          if (motivo.isNotEmpty) ...[
            const SizedBox(height: 8),
            Text(motivo),
          ],
          const SizedBox(height: 16),
          Text('Aproximación numérica',
              style: Theme.of(context).textTheme.labelLarge),
          const SizedBox(height: 8),
          _tablaMono(tabla),
        ],
      );
    }
    // Verde si el límite existe, rojo institucional si no.
    final fondo = existe ? _Paleta.verde : _Paleta.rojo;

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Container(
          width: double.infinity,
          padding: const EdgeInsets.all(14),
          decoration: BoxDecoration(
            color: fondo,
            borderRadius: BorderRadius.circular(14),
          ),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Row(
                children: [
                  Icon(
                    existe ? Icons.check_circle_outline : Icons.cancel_outlined,
                    color: _Paleta.blanco,
                  ),
                  const SizedBox(width: 10),
                  Expanded(
                    child: Text(
                      veredicto,
                      style: const TextStyle(
                        fontFamily: _fuenteMath,
                        fontSize: 20,
                        fontWeight: FontWeight.w600,
                        color: _Paleta.blanco,
                      ),
                    ),
                  ),
                ],
              ),
              if (motivo.isNotEmpty) ...[
                const SizedBox(height: 8),
                Text(motivo, style: const TextStyle(color: _Paleta.blanco)),
              ],
            ],
          ),
        ),
        const SizedBox(height: 16),
        Text(
          modo == Modo.limite ? 'Aproximación numérica' : 'Aproximación con h → 0',
          style: Theme.of(context).textTheme.labelLarge?.copyWith(
                color: _Paleta.verde,
                fontWeight: FontWeight.w700,
              ),
        ),
        const SizedBox(height: 8),
        _tablaMono(tabla),
      ],
    );
  }

  Widget _tablaMono(String t) {
    return SingleChildScrollView(
      scrollDirection: Axis.horizontal,
      child: Text(
        t,
        style: const TextStyle(
          fontFamily: 'monospace',
          fontSize: 12.5,
          height: 1.4,
          color: _Paleta.carbon,
        ),
      ),
    );
  }
}
