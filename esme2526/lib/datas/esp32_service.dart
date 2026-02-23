import 'dart:async';
import 'dart:convert';
import 'package:http/http.dart' as http;

class Esp32Service {
  static final Esp32Service _instance = Esp32Service._internal();
  factory Esp32Service() => _instance;
  Esp32Service._internal();

  String? _deviceIp;
  bool _isConnected = false;

  final _connectionStateController = StreamController<bool>.broadcast();
  final _ledStateController = StreamController<bool>.broadcast();

  Stream<bool> get connectionState => _connectionStateController.stream;
  Stream<bool> get ledState => _ledStateController.stream;
  bool get isConnected => _isConnected;
  String? get deviceIp => _deviceIp;

  String? get streamUrl =>
      _deviceIp != null ? 'http://$_deviceIp:81/stream' : null;

  Future<bool> connect(String ip) async {
    try {
      _deviceIp = ip;
      final response = await http
          .get(Uri.parse('http://$ip/led/status'))
          .timeout(const Duration(seconds: 5));

      if (response.statusCode == 200) {
        _isConnected = true;
        _connectionStateController.add(true);
        final data = json.decode(response.body);
        final isOn = data['led'] == 'on';
        _ledStateController.add(isOn);
        return true;
      } else {
        throw Exception('Failed to connect');
      }
    } catch (e) {
      _isConnected = false;
      _connectionStateController.add(false);
      rethrow;
    }
  }

  void disconnect() {
    _deviceIp = null;
    _isConnected = false;
    _connectionStateController.add(false);
  }

  Future<bool> turnLedOn() async {
    return await _sendLedCommand('on');
  }

  Future<bool> turnLedOff() async {
    return await _sendLedCommand('off');
  }

  Future<bool> toggleLed() async {
    return await _sendLedCommand('toggle');
  }

  Future<bool> _sendLedCommand(String command) async {
    if (_deviceIp == null) throw Exception('Not connected');

    try {
      final response = await http
          .get(Uri.parse('http://$_deviceIp/led/$command'))
          .timeout(const Duration(seconds: 5));

      if (response.statusCode == 200) {
        final data = json.decode(response.body);
        if (data['success'] == true) {
          final isOn = data['led'] == 'on';
          _ledStateController.add(isOn);
          return true;
        }
      }
      return false;
    } catch (e) {
      rethrow;
    }
  }

  void dispose() {
    disconnect();
    _connectionStateController.close();
    _ledStateController.close();
  }
}
