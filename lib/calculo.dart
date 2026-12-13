import 'dart:ffi';
import 'dart:io';
import 'package:ffi/ffi.dart';

/// Lado desde el que se calcula un límite.
enum LadoLimite { izquierdo, derecho, ambos }

class CalculoException implements Exception {
  final String mensaje;
  CalculoException(this.mensaje);
  @override
  String toString() => mensaje;
}

// Carga la libreria que compila native/CMakeLists.txt (add_library(calculo ...))
final DynamicLibrary _lib = Platform.isAndroid
    ? DynamicLibrary.open('libcalculo.so')
    : DynamicLibrary.process(); // iOS

typedef _TxtC = Pointer<Utf8> Function(Pointer<Utf8>);
typedef _TxtDart = Pointer<Utf8> Function(Pointer<Utf8>);
typedef _DefC = Pointer<Utf8> Function(Pointer<Utf8>, Double);
typedef _DefDart = Pointer<Utf8> Function(Pointer<Utf8>, double);
typedef _LimC = Pointer<Utf8> Function(Pointer<Utf8>, Double, Int32);
typedef _LimDart = Pointer<Utf8> Function(Pointer<Utf8>, double, int);
typedef _EvalC = Double Function(Pointer<Utf8>, Double);
typedef _EvalDart = double Function(Pointer<Utf8>, double);

final _derivar = _lib.lookupFunction<_TxtC, _TxtDart>('calc_derivar');
final _pasos = _lib.lookupFunction<_TxtC, _TxtDart>('calc_pasos');
final _latex = _lib.lookupFunction<_TxtC, _TxtDart>('calc_latex');
final _derivadaLatex =
    _lib.lookupFunction<_TxtC, _TxtDart>('calc_derivada_latex');
final _definicion = _lib.lookupFunction<_DefC, _DefDart>('calc_definicion');
final _limite = _lib.lookupFunction<_LimC, _LimDart>('calc_limite');
final _limitePasos = _lib.lookupFunction<_DefC, _DefDart>('calc_limite_pasos');
final _evaluar = _lib.lookupFunction<_EvalC, _EvalDart>('calc_evaluar');
final _error = _lib.lookupFunction<Pointer<Utf8> Function(),
    Pointer<Utf8> Function()>('calc_error');
final _liberar = _lib.lookupFunction<Void Function(Pointer<Utf8>),
    void Function(Pointer<Utf8>)>('calc_liberar');

class Calculo {
  // Lee el texto devuelto por C++, lo libera y lanza excepcion si fue nullptr.
  static String _leer(Pointer<Utf8> r) {
    if (r == nullptr) throw CalculoException(_error().toDartString());
    try {
      return r.toDartString();
    } finally {
      _liberar(r);
    }
  }

  static String limitePasos(String expr, double a) {
    final p = expr.toNativeUtf8();
    try {
      return _leer(_limitePasos(p, a));
    } finally {
      calloc.free(p);
    }
  }
  
  static String _texto(Pointer<Utf8> Function(Pointer<Utf8>) fn, String expr) {
    final p = expr.toNativeUtf8();
    try {
      return _leer(fn(p));
    } finally {
      calloc.free(p);
    }
  }

  static String derivar(String expr) => _texto(_derivar, expr);
  static String pasos(String expr) => _texto(_pasos, expr);

  /// La funcion escrita por el usuario, en LaTeX.
  static String latex(String expr) => _texto(_latex, expr);

  /// La derivada simplificada, en LaTeX.
  static String derivadaLatex(String expr) => _texto(_derivadaLatex, expr);

  static String definicion(String expr, double x0) {
    final p = expr.toNativeUtf8();
    try {
      return _leer(_definicion(p, x0));
    } finally {
      calloc.free(p);
    }
  }

  /// Límite de f(x) cuando x -> a. `a` puede ser double.infinity o
  /// double.negativeInfinity (en ese caso `lado` se ignora).
  static String limite(String expr, double a, LadoLimite lado) {
    final p = expr.toNativeUtf8();
    try {
      final l = switch (lado) {
        LadoLimite.izquierdo => -1,
        LadoLimite.derecho => 1,
        LadoLimite.ambos => 0,
      };
      return _leer(_limite(p, a, l));
    } finally {
      calloc.free(p);
    }
  }

  static double evaluar(String expr, double x) {
    final p = expr.toNativeUtf8();
    try {
      final r = _evaluar(p, x);
      if (r.isNaN) {
        final msg = _error().toDartString();
        if (msg.isNotEmpty) throw CalculoException(msg);
      }
      return r;
    } finally {
      calloc.free(p);
    }
  }
}
