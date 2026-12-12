import 'package:flutter_test/flutter_test.dart';
import 'package:montra/models/montra_transaction.dart';

void main() {
  test('transaction survives a JSON round trip', () {
    final original = MontraTransaction(
      id: 'tx-1',
      title: 'Lunch',
      amount: 18.750,
      category: 'Food',
      date: DateTime.utc(2026, 12, 12),
      type: TransactionType.expense,
    );
    final restored = MontraTransaction.fromJson(original.toJson());
    expect(restored.id, original.id);
    expect(restored.title, original.title);
    expect(restored.amount, original.amount);
    expect(restored.category, original.category);
    expect(restored.date, original.date);
    expect(restored.type, original.type);
  });
}
