import 'dart:convert';

import 'package:flutter/foundation.dart';
import 'package:shared_preferences/shared_preferences.dart';

import '../models/montra_transaction.dart';

class MontraStore extends ChangeNotifier {
  MontraStore._(this._preferences, this.transactions, this.isDark, this.currency);

  static const _transactionsKey = 'montra.transactions.v1';
  static const _themeKey = 'montra.theme.dark';
  static const _currencyKey = 'montra.currency';

  final SharedPreferences _preferences;
  final List<MontraTransaction> transactions;
  bool isDark;
  String currency;

  static Future<MontraStore> load() async {
    final preferences = await SharedPreferences.getInstance();
    final encoded = preferences.getString(_transactionsKey);
    List<MontraTransaction> items = [];
    if (encoded != null) {
      try {
        final decoded = jsonDecode(encoded) as List<dynamic>;
        items = decoded
            .map((item) => MontraTransaction.fromJson(
                  Map<String, dynamic>.from(item as Map),
                ))
            .toList();
      } catch (_) {
        items = [];
      }
    }
    if (items.isEmpty && encoded == null) {
      items = _sampleTransactions();
    }
    return MontraStore._(
      preferences,
      items,
      preferences.getBool(_themeKey) ?? true,
      preferences.getString(_currencyKey) ?? 'TND',
    );
  }

  double get totalIncome => transactions
      .where((item) => item.type == TransactionType.income)
      .fold(0, (sum, item) => sum + item.amount);

  double get totalExpenses => transactions
      .where((item) => item.type == TransactionType.expense)
      .fold(0, (sum, item) => sum + item.amount);

  double get balance => totalIncome - totalExpenses;

  List<MontraTransaction> get latestTransactions {
    final result = [...transactions]
      ..sort((a, b) => b.date.compareTo(a.date));
    return result;
  }

  Future<void> addTransaction(MontraTransaction transaction) async {
    transactions.add(transaction);
    await _saveTransactions();
    notifyListeners();
  }

  Future<void> deleteTransaction(String id) async {
    transactions.removeWhere((item) => item.id == id);
    await _saveTransactions();
    notifyListeners();
  }

  Future<void> toggleTheme() async {
    isDark = !isDark;
    await _preferences.setBool(_themeKey, isDark);
    notifyListeners();
  }

  Future<void> setCurrency(String value) async {
    currency = value;
    await _preferences.setString(_currencyKey, value);
    notifyListeners();
  }

  Future<void> _saveTransactions() async {
    final encoded = jsonEncode(transactions.map((item) => item.toJson()).toList());
    await _preferences.setString(_transactionsKey, encoded);
  }

  static List<MontraTransaction> _sampleTransactions() {
    final now = DateTime.now();
    return [
      MontraTransaction(
        id: 'demo-1',
        title: 'Monthly salary',
        amount: 2450,
        category: 'Income',
        date: now,
        type: TransactionType.income,
      ),
      MontraTransaction(
        id: 'demo-2',
        title: 'Groceries',
        amount: 86.450,
        category: 'Food',
        date: now.subtract(const Duration(hours: 5)),
        type: TransactionType.expense,
      ),
      MontraTransaction(
        id: 'demo-3',
        title: 'Coffee',
        amount: 12.500,
        category: 'Food',
        date: now.subtract(const Duration(days: 1)),
        type: TransactionType.expense,
      ),
      MontraTransaction(
        id: 'demo-4',
        title: 'Internet',
        amount: 45,
        category: 'Bills',
        date: now.subtract(const Duration(days: 2)),
        type: TransactionType.expense,
      ),
      MontraTransaction(
        id: 'demo-5',
        title: 'Freelance project',
        amount: 320,
        category: 'Income',
        date: now.subtract(const Duration(days: 4)),
        type: TransactionType.income,
      ),
      MontraTransaction(
        id: 'demo-6',
        title: 'Transport',
        amount: 24,
        category: 'Transport',
        date: now.subtract(const Duration(days: 5)),
        type: TransactionType.expense,
      ),
    ];
  }
}
