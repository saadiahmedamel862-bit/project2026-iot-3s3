import 'package:flutter/material.dart';
import 'screens/user_page.dart';
import 'screens/camera_screen.dart';

void main() {
  runApp(const MyApp());
}

class MyApp extends StatelessWidget {
  const MyApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'ESME2526',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        primarySwatch: Colors.deepPurple,
      ),

      // ✅ RACINE DE L’APPLICATION
      home: const UserPage(),

      // ✅ ROUTES GLOBALES
      routes: {
        '/camera': (context) => const CameraScreen(),
      },
    );
  }
}
