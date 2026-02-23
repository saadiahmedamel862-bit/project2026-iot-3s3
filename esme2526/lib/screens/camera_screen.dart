import 'dart:async';
import 'package:flutter/material.dart';
import '../datas/esp32_service.dart';

class CameraScreen extends StatefulWidget {
  const CameraScreen({super.key});

  @override
  State<CameraScreen> createState() => _CameraScreenState();
}

class _CameraScreenState extends State<CameraScreen> {
  final Esp32Service _esp32Service = Esp32Service();
  final TextEditingController _ipController = TextEditingController();

  bool _isConnected = false;
  bool _isConnecting = false;
  bool _ledState = false;
  String? _errorMessage;
  int _imageKey = 0;

  StreamSubscription? _connectionSubscription;
  StreamSubscription? _ledSubscription;
  Timer? _refreshTimer;

  @override
  void initState() {
    super.initState();
    _ipController.text = '192.168.1.27';
    _setupSubscriptions();
  }

  void _setupSubscriptions() {
    _connectionSubscription = _esp32Service.connectionState.listen((connected) {
      setState(() {
        _isConnected = connected;
        _isConnecting = false;
      });
      if (connected) {
        _startImageRefresh();
      } else {
        _stopImageRefresh();
      }
    });

    _ledSubscription = _esp32Service.ledState.listen((state) {
      setState(() {
        _ledState = state;
      });
    });
  }

  void _startImageRefresh() {
    _refreshTimer = Timer.periodic(const Duration(milliseconds: 100), (timer) {
      if (mounted && _isConnected) {
        setState(() {
          _imageKey++;
        });
      }
    });
  }

  void _stopImageRefresh() {
    _refreshTimer?.cancel();
    _refreshTimer = null;
  }

  @override
  void dispose() {
    _connectionSubscription?.cancel();
    _ledSubscription?.cancel();
    _stopImageRefresh();
    _ipController.dispose();
    super.dispose();
  }

  Future<void> _connect() async {
    final ip = _ipController.text.trim();
    if (ip.isEmpty) {
      setState(() => _errorMessage = 'Please enter IP address');
      return;
    }

    setState(() {
      _isConnecting = true;
      _errorMessage = null;
    });

    try {
      await _esp32Service.connect(ip);
    } catch (e) {
      setState(() {
        _errorMessage = 'Connection failed: $e';
        _isConnecting = false;
      });
    }
  }

  void _disconnect() {
    _esp32Service.disconnect();
    _stopImageRefresh();
    setState(() {
      _isConnected = false;
      _ledState = false;
    });
  }

  void _openStreamInBrowser() {
    final url = 'http://${_esp32Service.deviceIp}';
    ScaffoldMessenger.of(context).showSnackBar(
      SnackBar(
        content: Text('Open in browser: $url'),
        action: SnackBarAction(label: 'Copy', onPressed: () {}),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: const Color(0xFF1a1a2e),
      appBar: AppBar(
        title: const Text('ESP32 Camera + LED'),
        backgroundColor: const Color(0xFF16213e),
        foregroundColor: Colors.white,
        actions: [
          if (_isConnected)
            IconButton(
              icon: const Icon(Icons.open_in_browser),
              onPressed: _openStreamInBrowser,
              tooltip: 'Open in browser',
            ),
          if (_isConnected)
            IconButton(
              icon: const Icon(Icons.logout),
              onPressed: _disconnect,
              tooltip: 'Disconnect',
            ),
        ],
      ),
      body: _isConnected ? _buildStreamView() : _buildConnectView(),
    );
  }

  Widget _buildConnectView() {
    return SingleChildScrollView(
      padding: const EdgeInsets.all(20),
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          const SizedBox(height: 40),
          const Icon(Icons.videocam, size: 80, color: Color(0xFF00d4ff)),
          const SizedBox(height: 20),
          const Text(
            'Connect to ESP32 Camera',
            style: TextStyle(
              fontSize: 24,
              color: Colors.white,
              fontWeight: FontWeight.bold,
            ),
          ),
          const SizedBox(height: 30),
          TextField(
            controller: _ipController,
            style: const TextStyle(color: Colors.white, fontSize: 18),
            decoration: InputDecoration(
              labelText: 'ESP32 IP Address',
              labelStyle: const TextStyle(color: Colors.grey),
              prefixIcon: const Icon(Icons.wifi, color: Color(0xFF00d4ff)),
              filled: true,
              fillColor: const Color(0xFF16213e),
              border: OutlineInputBorder(
                borderRadius: BorderRadius.circular(12),
              ),
            ),
          ),
          const SizedBox(height: 20),
          if (_errorMessage != null)
            Container(
              padding: const EdgeInsets.all(12),
              decoration: BoxDecoration(
                color: Colors.red.shade900,
                borderRadius: BorderRadius.circular(8),
              ),
              child: Text(
                _errorMessage!,
                style: const TextStyle(color: Colors.white),
              ),
            ),
          const SizedBox(height: 20),
          SizedBox(
            width: double.infinity,
            height: 56,
            child: ElevatedButton.icon(
              onPressed: _isConnecting ? null : _connect,
              icon: _isConnecting
                  ? const SizedBox(
                      width: 20,
                      height: 20,
                      child: CircularProgressIndicator(strokeWidth: 2),
                    )
                  : const Icon(Icons.link),
              label: Text(
                _isConnecting ? 'Connecting...' : 'Connect',
                style: const TextStyle(fontSize: 18),
              ),
              style: ElevatedButton.styleFrom(
                backgroundColor: const Color(0xFF00d4ff),
                foregroundColor: Colors.black,
                shape: RoundedRectangleBorder(
                  borderRadius: BorderRadius.circular(12),
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildStreamView() {
    final captureUrl = 'http://${_esp32Service.deviceIp}/capture?t=$_imageKey';

    return Column(
      children: [
        // Connection status bar
        Container(
          padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 10),
          color: Colors.green.shade900,
          child: Row(
            children: [
              const Icon(Icons.check_circle, color: Colors.green, size: 20),
              const SizedBox(width: 8),
              Expanded(
                child: Text(
                  'Connected to ${_esp32Service.deviceIp}',
                  style: const TextStyle(color: Colors.white),
                ),
              ),
              Container(
                padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
                decoration: BoxDecoration(
                  color: Colors.green,
                  borderRadius: BorderRadius.circular(12),
                ),
                child: const Text(
                  'LIVE',
                  style: TextStyle(
                    color: Colors.white,
                    fontSize: 12,
                    fontWeight: FontWeight.bold,
                  ),
                ),
              ),
            ],
          ),
        ),

        // Camera view
        Expanded(
          flex: 3,
          child: Container(
            width: double.infinity,
            color: Colors.black,
            child: Image.network(
              captureUrl,
              fit: BoxFit.contain,
              gaplessPlayback: true,
              errorBuilder: (context, error, stack) {
                return Center(
                  child: Column(
                    mainAxisAlignment: MainAxisAlignment.center,
                    children: [
                      const Icon(
                        Icons.videocam_off,
                        size: 64,
                        color: Colors.grey,
                      ),
                      const SizedBox(height: 16),
                      const Text(
                        'Camera stream unavailable',
                        style: TextStyle(color: Colors.white, fontSize: 16),
                      ),
                      const SizedBox(height: 8),
                      Text(
                        'Open http://${_esp32Service.deviceIp}/ in browser',
                        style: TextStyle(
                          color: Colors.grey.shade400,
                          fontSize: 14,
                        ),
                      ),
                    ],
                  ),
                );
              },
            ),
          ),
        ),

        // LED Control section
        Container(
          padding: const EdgeInsets.all(16),
          color: const Color(0xFF16213e),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              // LED status
              Row(
                mainAxisAlignment: MainAxisAlignment.center,
                children: [
                  AnimatedContainer(
                    duration: const Duration(milliseconds: 300),
                    width: 50,
                    height: 50,
                    decoration: BoxDecoration(
                      shape: BoxShape.circle,
                      color: _ledState ? Colors.amber : Colors.grey.shade700,
                      boxShadow: _ledState
                          ? [
                              BoxShadow(
                                color: Colors.amber.withAlpha(150),
                                blurRadius: 20,
                                spreadRadius: 5,
                              ),
                            ]
                          : [],
                    ),
                    child: Icon(
                      Icons.lightbulb,
                      size: 28,
                      color: _ledState ? Colors.white : Colors.grey,
                    ),
                  ),
                  const SizedBox(width: 16),
                  Text(
                    _ledState ? 'LED is ON' : 'LED is OFF',
                    style: TextStyle(
                      fontSize: 20,
                      fontWeight: FontWeight.bold,
                      color: _ledState ? Colors.amber : Colors.grey,
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 16),

              // Control buttons
              Row(
                mainAxisAlignment: MainAxisAlignment.center,
                children: [
                  ElevatedButton(
                    onPressed: () => _esp32Service.turnLedOff(),
                    style: ElevatedButton.styleFrom(
                      backgroundColor: Colors.grey.shade700,
                      minimumSize: const Size(90, 48),
                    ),
                    child: const Text(
                      'OFF',
                      style: TextStyle(color: Colors.white, fontSize: 16),
                    ),
                  ),
                  const SizedBox(width: 16),
                  ElevatedButton(
                    onPressed: () => _esp32Service.toggleLed(),
                    style: ElevatedButton.styleFrom(
                      backgroundColor: const Color(0xFF00d4ff),
                      shape: const CircleBorder(),
                      minimumSize: const Size(64, 64),
                    ),
                    child: const Icon(
                      Icons.power_settings_new,
                      size: 28,
                      color: Colors.black,
                    ),
                  ),
                  const SizedBox(width: 16),
                  ElevatedButton(
                    onPressed: () => _esp32Service.turnLedOn(),
                    style: ElevatedButton.styleFrom(
                      backgroundColor: Colors.amber,
                      minimumSize: const Size(90, 48),
                    ),
                    child: const Text(
                      'ON',
                      style: TextStyle(color: Colors.black, fontSize: 16),
                    ),
                  ),
                ],
              ),
            ],
          ),
        ),
      ],
    );
  }
}
