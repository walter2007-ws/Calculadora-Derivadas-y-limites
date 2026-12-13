import 'dart:convert';
import 'dart:typed_data';
import 'package:http/http.dart' as http;

class EjercicioIA {
  EjercicioIA({required this.tipo, required this.expresion, this.x0});

  final String tipo;
  final String expresion;
  final double? x0;

  @override
  String toString() => 'EjercicioIA($tipo, $expresion, x0: $x0)';
}

class ClienteIA {
  ClienteIA({
    this.url,
    this.apiKey,
    this.modelo = 'gemini-3.5-flash-lite',
  });

  final String? url;
  final String? apiKey;
  final String modelo;

  static const _tiposValidos = {'derivada', 'limite', 'dominio', 'rango'};

  static const _prompt = '''
Eres un OCR matematico. Analiza la imagen y responde SOLO con un JSON, sin texto extra:
{"tipo": "derivada" | "limite" | "dominio" | "rango" | "no_valido",
 "expresion": "...",
 "x0": "..."}
- "expresion": la funcion en una linea, usando solo: x, numeros, + - * / ^ ( ),
  sin cos tan cot asin acos atan acot ln log exp sqrt abs, pi, e.
  Escribe la multiplicacion explicita con * y las raices como sqrt(...).
  Las fracciones se escriben con / y con parentesis en numerador y denominador, por ejemplo (1+sin(x))/(1-sin(x)).
  Sin LaTeX, sin "f(x)=", sin simbolos como ² o √.
- "tipo": si la imagen muestra solo una funcion o expresion, sin ningun enunciado, usa "derivada".
  Usa "limite" solo si se ve un lim con la flecha hacia un valor.
  Usa "no_valido" solo si no hay ninguna funcion legible.
- "x0": solo para limites: un numero, "inf" o "-inf". Si no aplica, "".
Ejemplo 1: {"tipo":"limite","expresion":"(3*x^2-5*x+2)/(7*x^2+1)","x0":"-inf"}
Ejemplo 2 (solo se ve la funcion): {"tipo":"derivada","expresion":"ln((1+sin(x))/(1-sin(x)))","x0":""}
''';

  Future<EjercicioIA> leerEjercicio(
    Uint8List bytes, {
    String mediaType = 'image/jpeg',
  }) async {
    final texto = await _pedirTexto(bytes, mediaType);

    final inicio = texto.indexOf('{');
    final fin = texto.lastIndexOf('}');
    if (inicio == -1 || fin <= inicio) {
      throw Exception('La IA no devolvio un resultado valido');
    }

    dynamic json;
    try {
      json = jsonDecode(texto.substring(inicio, fin + 1));
    } catch (_) {
      throw Exception('La IA no devolvio un JSON valido');
    }
    if (json is! Map) {
      throw Exception('La IA no devolvio un JSON valido');
    }

    var tipo = (json['tipo'] ?? '').toString().trim().toLowerCase();
    final expresion = (json['expresion'] ?? '').toString().trim();
    if (expresion.isEmpty) {
      throw Exception('No se pudo leer una funcion en la imagen');
    }
    if (!_tiposValidos.contains(tipo)) {
      tipo = 'derivada';
    }

    final x0 = _parsearX0(json['x0']);
    if (tipo == 'limite' && x0 == null) {
      throw Exception('No se pudo leer hacia donde tiende x en el limite');
    }

    return EjercicioIA(tipo: tipo, expresion: expresion, x0: x0);
  }

  Future<String> imagenAExpresion(
    Uint8List bytes, {
    String mediaType = 'image/jpeg',
  }) async {
    final ejercicio = await leerEjercicio(bytes, mediaType: mediaType);
    return ejercicio.expresion;
  }

  static double? _parsearX0(dynamic v) {
    if (v == null) return null;
    final s = v.toString().trim().toLowerCase().replaceAll(' ', '');
    if (s.isEmpty) return null;
    if (s == 'inf' || s == '+inf' || s == 'infinity' || s == '∞' || s == '+∞') {
      return double.infinity;
    }
    if (s == '-inf' || s == '-infinity' || s == '-∞') {
      return double.negativeInfinity;
    }
    return double.tryParse(s);
  }

  Future<String> _pedirTexto(Uint8List bytes, String mediaType) async {
    final clave = apiKey ?? '';
    final usaGoogle = url == null;
    if (usaGoogle && clave.isEmpty) {
      throw Exception(
          'Falta la API key. Ejecuta con --dart-define=GEMINI_API_KEY=tu_clave');
    }

    final destino = url ??
        'https://generativelanguage.googleapis.com/v1beta/models/$modelo:generateContent';

    final http.Response resp;
    try {
      resp = await http
          .post(
            Uri.parse(destino),
            headers: {
              'content-type': 'application/json',
              if (clave.isNotEmpty) 'x-goog-api-key': clave,
            },
            body: jsonEncode({
              'system_instruction': {
                'parts': [
                  {'text': _prompt}
                ]
              },
              'contents': [
                {
                  'role': 'user',
                  'parts': [
                    {
                      'inline_data': {
                        'mime_type': mediaType,
                        'data': base64Encode(bytes),
                      }
                    },
                    {'text': 'Lee la funcion o el ejercicio.'},
                  ],
                }
              ],
              'generationConfig': {
                'temperature': 0,
                'responseMimeType': 'application/json',
                'maxOutputTokens': 2000,
              },
            }),
          )
          .timeout(const Duration(seconds: 40));
    } catch (e) {
      throw Exception('No se pudo conectar con el servidor: $e');
    }

    dynamic data;
    try {
      data = jsonDecode(utf8.decode(resp.bodyBytes));
    } catch (_) {
      throw Exception(
          'Respuesta no valida del servidor (HTTP ${resp.statusCode})');
    }

    if (resp.statusCode != 200) {
      String? msg;
      if (data is Map && data['error'] is Map) {
        msg = data['error']['message']?.toString();
      }
      if (resp.statusCode == 429) {
        throw Exception(
            'Limite de peticiones alcanzado, espera un momento. ${msg ?? ''}');
      }
      throw Exception(
          'Error del servidor (${resp.statusCode})${msg != null ? ': $msg' : ''}');
    }

    var texto = '';
    final candidatos = data is Map ? data['candidates'] : null;
    if (candidatos is List && candidatos.isNotEmpty) {
      final partes = candidatos[0]?['content']?['parts'];
      if (partes is List) {
        texto = partes
            .map((p) => p is Map && p['text'] is String ? p['text'] as String : '')
            .join();
      }
    }
    return texto.trim();
  }
}