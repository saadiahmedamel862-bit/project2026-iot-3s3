import 'dart:math';

import 'package:flutter/material.dart';

import 'package:esme2526/datas/bet_repository_hive.dart';
import 'package:esme2526/domain/bet_use_case.dart';
import 'package:esme2526/domain/user_use_case.dart';
import 'package:esme2526/models/bet.dart';
import 'package:esme2526/models/user.dart';

import 'package:esme2526/screens/home_page/home_page.dart';
import 'package:esme2526/screens/profile_widget.dart';
import 'package:esme2526/screens/user_bets_page.dart';

class UserPage extends StatefulWidget {
  const UserPage({super.key});

  @override
  State<UserPage> createState() => _UserPageState();
}

class _UserPageState extends State<UserPage> {
  int _selectedIndex = 0;
  late Future<User> _userFuture;

  @override
  void initState() {
    super.initState();
    _userFuture = UserUseCase().getUser();
  }

  @override
  Widget build(BuildContext context) {
    return FutureBuilder<User>(
      future: _userFuture,
      builder: (context, snapshot) {
        // ⏳ Chargement
        if (snapshot.connectionState == ConnectionState.waiting) {
          return Scaffold(
            appBar: AppBar(
              title: const Text('Loading...'),
              backgroundColor: Colors.white,
            ),
            body: const Center(
              child: CircularProgressIndicator(),
            ),
          );
        }

        // ❌ Erreur
        if (snapshot.hasError) {
          return Scaffold(
            appBar: AppBar(
              title: const Text('Error'),
              backgroundColor: Colors.white,
            ),
            body: Center(
              child: Text('Error: ${snapshot.error}'),
            ),
          );
        }

        // ✅ User chargé
        final User user = snapshot.data!;

        return Scaffold(
          // 🔝 APP BAR PRINCIPALE + CAMÉRA
          appBar: AppBar(
            title: Text(user.name),
            backgroundColor: Colors.white,
            actions: [
              IconButton(
                icon: const Icon(Icons.camera_alt),
                tooltip: 'ESP32 Camera',
                onPressed: () {
                  Navigator.pushNamed(context, '/camera');
                },
              ),
            ],
          ),

          // 📄 CONTENU (Home / Bets / Profile)
          body: _getBody(_selectedIndex, user),

          // ➕ FAB (inchangé)
          floatingActionButton: FloatingActionButton(
            onPressed: () async {
              List<Bet> bets = await BetUseCase().getBets();
              if (bets.isEmpty) return;

              Bet randomBet = bets[Random().nextInt(bets.length)];
              BetRepositoryHive().saveBets([randomBet]);
            },
            child: const Icon(Icons.add),
          ),

          // 🔻 BOTTOM NAVIGATION
          bottomNavigationBar: BottomNavigationBar(
            type: BottomNavigationBarType.fixed,
            backgroundColor: Colors.deepPurple,
            selectedItemColor: Colors.white,
            unselectedItemColor: Colors.white.withOpacity(0.6),
            currentIndex: _selectedIndex,
            onTap: (index) {
              setState(() {
                _selectedIndex = index;
              });
            },
            items: const [
              BottomNavigationBarItem(
                icon: Icon(Icons.home),
                label: 'Home',
              ),
              BottomNavigationBarItem(
                icon: Icon(Icons.sports_esports),
                label: 'Bets',
              ),
              BottomNavigationBarItem(
                icon: Icon(Icons.person),
                label: 'Profile',
              ),
            ],
          ),
        );
      },
    );
  }

  // 🔁 Changement d’onglet
  Widget _getBody(int index, User user) {
    switch (index) {
      case 0:
        return const HomePage();
      case 1:
        return const UserBetsPage();
      case 2:
        return ProfileWidget(user: user);
      default:
        return const Center(child: Text('Home'));
    }
  }
}
