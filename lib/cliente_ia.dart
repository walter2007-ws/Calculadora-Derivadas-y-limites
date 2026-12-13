import 'dart:convert';
import 'dart:typed_data';
import 'package:http/http.dart' as http;

/// Ejercicio leido de una imagen.
class EjercicioIA {
  EjercicioIA({required this.tipo, required this.expresion, this.x0});

  /// derivada | limite | dominio | rango
  final String tipo;

  /// Funcion en texto plano, lista para tu parser (ej. "(3*x^2-5*x+2)/(7*x^2+1)").
  final String expresion;

  /// Solo para limites. Puede ser double.infinity o double.negativeInfinity.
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

  // Si usas tu propio backend, pasa aqui su URL y deja apiKey vacia.
  final String? url;
  final String? apiKey;
  final String modelo;

  static const _tiposValidos = {'derivada', 'limite', 'dominio', 'rango'};

  static const _prompt = '''
Eres un OCR matematico. Analiza el ejercicio de la imagen y responde SOLO con un JSON, sin texto extra:
{"tipo": "derivada" | "limite" | "dominio" | "rango" | "no_valido",
 "expresion": "...",
 "x0": "..."}
- "expresion": la funcion en una linea, usando solo: x, numeros, + - * / ^ ( ),
  sin cos tan cot asin acos atan acot ln log exp sqrt abs, pi, e.
  Escribe la multiplicacion explicita con * y las raices como sqrt(...).
  Sin LaTeX, sin "f(x)=", sin simbolos como ² o √.
- "x0": solo para limites: un numero, "inf" o "-inf". Si no aplica, "".
- Si la imagen no contiene un ejercicio legible o usa algo fuera de esta lista, responde {"tipo":"no_valido","expresion":"","x0":""}.
Ejemplo: {"tipo":"limite","expresion":"(3*x^2-5*x+2)/(7*x^2+1)","x0":"-inf"}
''';

  /// Lee el ejercicio completo (tipo, expresion y, si es limite, hacia donde tiende x).
  Future<EjercicioIA> leerEjercicio(
    Uint8List bytes, {
    String mediaType = 'image/jpeg',
  }) async {
    final texto = await _pedirTexto(bytes, mediaType);

    // Por si la IA envuelve el JSON en ```json ... ```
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

    final tipo = (json['tipo'] ?? '').toString().trim().toLowerCase();
    final expresion = (json['expresion'] ?? '').toString().trim();
    if (tipo == 'no_valido' || expresion.isEmpty) {
      throw Exception('No se pudo leer un ejercicio en la imagen');
    }
    if (!_tiposValidos.contains(tipo)) {
      throw Exception('Tipo de ejercicio no reconocido: $tipo');
    }

    final x0 = _parsearX0(json['x0']);
    if (tipo == 'limite' && x0 == null) {
      throw Exception('No se pudo leer hacia donde tiende x en el limite');
    }

    return EjercicioIA(tipo: tipo, expresion: expresion, x0: x0);
  }

  /// Compatibilidad con tu codigo actual: devuelve solo la expresion.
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

  /// Envia la imagen y devuelve el texto crudo de la respuesta.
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
                    {'text': 'Lee el ejercicio.'},
                  ],
                }
              ],
              'generationConfig': {
                'temperature': 0,
                'responseMimeType': 'application/json',
                // margen amplio: los modelos con "razonamiento" gastan tokens
                // internos y con un limite bajo pueden devolver texto vacio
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

    // Extraer el texto de candidates[0].content.parts[*].text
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