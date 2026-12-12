import 'package:flutter/material.dart';
import 'package:intl/intl.dart';
import 'data/montra_store.dart';
import 'models/montra_transaction.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  runApp(MontraApp(store: await MontraStore.load()));
}

String money(MontraStore store, num amount) => NumberFormat.currency(
  name: store.currency, symbol: store.currency,
  decimalDigits: store.currency == 'TND' ? 3 : 2,
).format(amount);

class MontraApp extends StatelessWidget {
  const MontraApp({super.key, required this.store});
  final MontraStore store;

  @override
  Widget build(BuildContext context) => AnimatedBuilder(
    animation: store,
    builder: (context, _) {
      final dark = store.isDark;
      final scheme = ColorScheme.fromSeed(
        seedColor: const Color(0xFF9BE3C0),
        brightness: dark ? Brightness.dark : Brightness.light,
      );
      return MaterialApp(
        title: 'MONTRA',
        debugShowCheckedModeBanner: false,
        theme: ThemeData(
          useMaterial3: true,
          colorScheme: scheme.copyWith(
            primary: const Color(0xFF9BE3C0),
            surface: dark ? const Color(0xFF191F1B) : Colors.white,
          ),
          scaffoldBackgroundColor: dark ? const Color(0xFF101412) : const Color(0xFFF5F6F2),
          dividerColor: dark ? Colors.white12 : Colors.black12,
          inputDecorationTheme: InputDecorationTheme(
            filled: true,
            fillColor: dark ? const Color(0xFF202722) : const Color(0xFFEEF0EB),
            border: OutlineInputBorder(borderRadius: BorderRadius.circular(14), borderSide: BorderSide.none),
          ),
        ),
        home: MontraShell(store: store),
      );
    },
  );
}

class MontraShell extends StatefulWidget {
  const MontraShell({super.key, required this.store});
  final MontraStore store;
  @override
  State<MontraShell> createState() => _MontraShellState();
}

class _MontraShellState extends State<MontraShell> {
  int tab = 0;

  @override
  Widget build(BuildContext context) {
    final pages = [
      OverviewPage(store: widget.store, onSeeAll: () => setState(() => tab = 1)),
      ActivityPage(store: widget.store),
      BudgetsPage(store: widget.store),
      AccountsPage(store: widget.store),
    ];
    return Scaffold(
      body: SafeArea(child: IndexedStack(index: tab, children: pages)),
      floatingActionButton: FloatingActionButton(
        onPressed: () => showAddTransaction(context, widget.store),
        backgroundColor: const Color(0xFF9BE3C0),
        foregroundColor: const Color(0xFF142019),
        child: const Icon(Icons.add_rounded, size: 27),
      ),
      bottomNavigationBar: NavigationBar(
        selectedIndex: tab,
        onDestinationSelected: (value) => setState(() => tab = value),
        height: 68,
        destinations: const [
          NavigationDestination(icon: Icon(Icons.grid_view_rounded), label: 'Overview'),
          NavigationDestination(icon: Icon(Icons.swap_vert_rounded), label: 'Activity'),
          NavigationDestination(icon: Icon(Icons.pie_chart_outline_rounded), label: 'Budgets'),
          NavigationDestination(icon: Icon(Icons.account_balance_wallet_outlined), label: 'Accounts'),
        ],
      ),
    );
  }
}

class OverviewPage extends StatelessWidget {
  const OverviewPage({super.key, required this.store, required this.onSeeAll});
  final MontraStore store;
  final VoidCallback onSeeAll;

  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    final recent = store.latestTransactions.take(4).toList();
    return CustomScrollView(slivers: [
      SliverToBoxAdapter(child: Padding(
        padding: const EdgeInsets.fromLTRB(22, 18, 22, 8),
        child: Row(children: [
          Container(
            width: 34, height: 34,
            decoration: BoxDecoration(color: const Color(0xFF9BE3C0), borderRadius: BorderRadius.circular(11)),
            child: const Icon(Icons.auto_graph_rounded, color: Color(0xFF142019), size: 21),
          ),
          const SizedBox(width: 10),
          Text('MONTRA', style: theme.textTheme.titleLarge?.copyWith(fontWeight: FontWeight.w900, letterSpacing: 2.2)),
          const Spacer(),
          IconButton(tooltip: 'Settings', onPressed: () => showSettings(context, store), icon: const Icon(Icons.tune_rounded)),
          CircleAvatar(radius: 18, backgroundColor: theme.colorScheme.surfaceContainerHighest, child: const Icon(Icons.person_outline_rounded, size: 19)),
        ]),
      )),
      SliverToBoxAdapter(child: Padding(
        padding: const EdgeInsets.fromLTRB(20, 14, 20, 10),
        child: _BalanceCard(store: store),
      )),
      SliverToBoxAdapter(child: Padding(
        padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 10),
        child: Row(children: [
          Expanded(child: _MetricCard(label: 'INCOME', value: money(store, store.totalIncome), icon: Icons.south_west_rounded, positive: true)),
          const SizedBox(width: 12),
          Expanded(child: _MetricCard(label: 'EXPENSES', value: money(store, store.totalExpenses), icon: Icons.north_east_rounded, positive: false)),
        ]),
      )),
      SliverToBoxAdapter(child: Padding(
        padding: const EdgeInsets.fromLTRB(22, 22, 22, 10),
        child: Row(children: [
          Text('Spending overview', style: theme.textTheme.titleMedium?.copyWith(fontWeight: FontWeight.w700)),
          const Spacer(),
          Text('THIS WEEK', style: theme.textTheme.labelSmall?.copyWith(letterSpacing: 1.3, color: theme.colorScheme.onSurfaceVariant)),
        ]),
      )),
      const SliverToBoxAdapter(child: Padding(padding: EdgeInsets.symmetric(horizontal: 20), child: _WeeklyChart())),
      SliverToBoxAdapter(child: Padding(
        padding: const EdgeInsets.fromLTRB(22, 24, 18, 8),
        child: Row(children: [
          Text('Recent activity', style: theme.textTheme.titleMedium?.copyWith(fontWeight: FontWeight.w700)),
          const Spacer(),
          TextButton(onPressed: onSeeAll, child: const Text('See all')),
        ]),
      )),
      if (recent.isEmpty)
        const SliverToBoxAdapter(child: _EmptyState(message: 'Your transactions will appear here.'))
      else
        SliverPadding(
          padding: const EdgeInsets.fromLTRB(18, 0, 18, 24),
          sliver: SliverList(delegate: SliverChildBuilderDelegate(
            (context, index) => TransactionTile(store: store, transaction: recent[index]),
            childCount: recent.length,
          )),
        ),
    ]);
  }
}

class _BalanceCard extends StatelessWidget {
  const _BalanceCard({required this.store});
  final MontraStore store;

  @override
  Widget build(BuildContext context) => Container(
    padding: const EdgeInsets.all(22),
    decoration: BoxDecoration(
      borderRadius: BorderRadius.circular(25),
      color: const Color(0xFF202B25),
      border: Border.all(color: const Color(0xFF35463B)),
    ),
    child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
      Row(children: const [
        Text('TOTAL BALANCE', style: TextStyle(color: Color(0xFFB7C5BB), fontSize: 11, fontWeight: FontWeight.w700, letterSpacing: 1.5)),
        Spacer(),
        Text('PERSONAL', style: TextStyle(color: Color(0xFFD8E4DB), fontSize: 9, letterSpacing: 1.1, fontWeight: FontWeight.w700)),
      ]),
      const SizedBox(height: 13),
      FittedBox(
        fit: BoxFit.scaleDown,
        alignment: Alignment.centerLeft,
        child: Text(money(store, store.balance), style: const TextStyle(color: Colors.white, fontSize: 34, fontWeight: FontWeight.w800, letterSpacing: -.9)),
      ),
      const SizedBox(height: 22),
      const Row(children: [
        Icon(Icons.trending_up_rounded, color: Color(0xFF9BE3C0), size: 18),
        SizedBox(width: 7),
        Text('Your money, in one place', style: TextStyle(color: Color(0xFFB7C5BB), fontSize: 12)),
      ]),
    ]),
  );
}

class _MetricCard extends StatelessWidget {
  const _MetricCard({required this.label, required this.value, required this.icon, required this.positive});
  final String label, value;
  final IconData icon;
  final bool positive;

  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    final tint = positive ? const Color(0xFF8BD6AE) : const Color(0xFFE6A18D);
    return Container(
      padding: const EdgeInsets.all(15),
      decoration: BoxDecoration(color: theme.colorScheme.surface, borderRadius: BorderRadius.circular(19), border: Border.all(color: theme.dividerColor.withValues(alpha: .35))),
      child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
        Row(children: [
          Icon(icon, color: tint, size: 17),
          const SizedBox(width: 7),
          Text(label, style: theme.textTheme.labelSmall?.copyWith(letterSpacing: 1.1, fontWeight: FontWeight.w700, color: theme.colorScheme.onSurfaceVariant)),
        ]),
        const SizedBox(height: 13),
        FittedBox(fit: BoxFit.scaleDown, alignment: Alignment.centerLeft, child: Text(value, style: theme.textTheme.titleMedium?.copyWith(fontWeight: FontWeight.w800))),
      ]),
    );
  }
}

class _WeeklyChart extends StatelessWidget {
  const _WeeklyChart();
  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    const values = [0.36, 0.64, 0.43, 0.82, 0.55, 0.72, 0.28];
    const labels = ['M', 'T', 'W', 'T', 'F', 'S', 'S'];
    return Container(
      padding: const EdgeInsets.fromLTRB(16, 18, 16, 12),
      decoration: BoxDecoration(color: theme.colorScheme.surface, borderRadius: BorderRadius.circular(20), border: Border.all(color: theme.dividerColor.withValues(alpha: .35))),
      child: SizedBox(height: 112, child: Row(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: List.generate(values.length, (index) => Expanded(child: Column(children: [
          Expanded(child: Align(
            alignment: Alignment.bottomCenter,
            child: FractionallySizedBox(
              heightFactor: values[index],
              child: Container(
                width: 13,
                decoration: BoxDecoration(
                  color: index == 5 ? const Color(0xFF9BE3C0) : theme.colorScheme.onSurface.withValues(alpha: .12),
                  borderRadius: BorderRadius.circular(9),
                ),
              ),
            ),
          )),
          const SizedBox(height: 9),
          Text(labels[index], style: theme.textTheme.labelSmall?.copyWith(color: index == 5 ? const Color(0xFF9BE3C0) : theme.colorScheme.onSurfaceVariant)),
        ]))),
      )),
    );
  }
}

class ActivityPage extends StatefulWidget {
  const ActivityPage({super.key, required this.store});
  final MontraStore store;
  @override
  State<ActivityPage> createState() => _ActivityPageState();
}

class _ActivityPageState extends State<ActivityPage> {
  String query = '';
  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    final items = widget.store.latestTransactions.where((item) =>
      item.title.toLowerCase().contains(query.toLowerCase()) ||
      item.category.toLowerCase().contains(query.toLowerCase())
    ).toList();
    return Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
      Padding(padding: const EdgeInsets.fromLTRB(22, 24, 22, 16), child: Text('Activity', style: theme.textTheme.headlineMedium?.copyWith(fontWeight: FontWeight.w800))),
      Padding(padding: const EdgeInsets.symmetric(horizontal: 20), child: TextField(
        onChanged: (value) => setState(() => query = value),
        decoration: const InputDecoration(hintText: 'Search transactions', prefixIcon: Icon(Icons.search_rounded)),
      )),
      const SizedBox(height: 12),
      Expanded(child: items.isEmpty
        ? const _EmptyState(message: 'No transactions match your search.')
        : ListView.separated(
            padding: const EdgeInsets.fromLTRB(18, 4, 18, 90),
            itemCount: items.length,
            separatorBuilder: (_, __) => const SizedBox(height: 3),
            itemBuilder: (context, index) => TransactionTile(store: widget.store, transaction: items[index]),
          )),
    ]);
  }
}

class BudgetsPage extends StatelessWidget {
  const BudgetsPage({super.key, required this.store});
  final MontraStore store;
  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    const limits = {'Food': 400.0, 'Transport': 180.0, 'Bills': 250.0, 'Shopping': 200.0};
    return ListView(padding: const EdgeInsets.fromLTRB(20, 24, 20, 90), children: [
      Text('Budgets', style: theme.textTheme.headlineMedium?.copyWith(fontWeight: FontWeight.w800)),
      const SizedBox(height: 7),
      Text('A clearer view of your monthly limits.', style: theme.textTheme.bodyMedium?.copyWith(color: theme.colorScheme.onSurfaceVariant)),
      const SizedBox(height: 22),
      ...limits.entries.map((entry) {
        final spent = store.transactions.where((item) => item.type == TransactionType.expense && item.category == entry.key).fold<double>(0, (sum, item) => sum + item.amount);
        final progress = (spent / entry.value).clamp(0.0, 1.0).toDouble();
        return Container(
          margin: const EdgeInsets.only(bottom: 12),
          padding: const EdgeInsets.all(17),
          decoration: BoxDecoration(color: theme.colorScheme.surface, borderRadius: BorderRadius.circular(19), border: Border.all(color: theme.dividerColor.withValues(alpha: .35))),
          child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
            Row(children: [
              Text(entry.key, style: theme.textTheme.titleSmall?.copyWith(fontWeight: FontWeight.w700)),
              const Spacer(),
              Text(money(store, spent) + ' / ' + money(store, entry.value), style: theme.textTheme.labelMedium),
            ]),
            const SizedBox(height: 13),
            ClipRRect(borderRadius: BorderRadius.circular(20), child: LinearProgressIndicator(
              value: progress, minHeight: 7,
              backgroundColor: theme.colorScheme.onSurface.withValues(alpha: .08),
              color: progress > .85 ? const Color(0xFFE6A18D) : const Color(0xFF9BE3C0),
            )),
            const SizedBox(height: 8),
            Text(money(store, (entry.value - spent).clamp(0, entry.value).toDouble()) + ' remaining', style: theme.textTheme.bodySmall?.copyWith(color: theme.colorScheme.onSurfaceVariant)),
          ]),
        );
      }),
      Text('These starter limits are examples. Custom budgets are planned for a future build.', style: theme.textTheme.bodySmall?.copyWith(color: theme.colorScheme.onSurfaceVariant)),
    ]);
  }
}

class AccountsPage extends StatelessWidget {
  const AccountsPage({super.key, required this.store});
  final MontraStore store;
  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    return ListView(padding: const EdgeInsets.fromLTRB(20, 24, 20, 90), children: [
      Text('Accounts', style: theme.textTheme.headlineMedium?.copyWith(fontWeight: FontWeight.w800)),
      const SizedBox(height: 7),
      Text('Your money, organized.', style: theme.textTheme.bodyMedium?.copyWith(color: theme.colorScheme.onSurfaceVariant)),
      const SizedBox(height: 22),
      Container(
        padding: const EdgeInsets.all(20),
        decoration: BoxDecoration(color: theme.colorScheme.surface, borderRadius: BorderRadius.circular(20), border: Border.all(color: theme.dividerColor.withValues(alpha: .35))),
        child: Row(children: [
          Container(width: 46, height: 46, decoration: BoxDecoration(color: const Color(0xFF9BE3C0).withValues(alpha: .15), borderRadius: BorderRadius.circular(15)), child: const Icon(Icons.account_balance_wallet_outlined, color: Color(0xFF79C69C))),
          const SizedBox(width: 14),
          Expanded(child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
            Text('Personal balance', style: theme.textTheme.titleSmall?.copyWith(fontWeight: FontWeight.w700)),
            const SizedBox(height: 4),
            Text('Manual transactions', style: theme.textTheme.bodySmall?.copyWith(color: theme.colorScheme.onSurfaceVariant)),
          ])),
          Text(money(store, store.balance), style: theme.textTheme.titleSmall?.copyWith(fontWeight: FontWeight.w800)),
        ]),
      ),
      const SizedBox(height: 14),
      Container(
        padding: const EdgeInsets.all(20),
        decoration: BoxDecoration(color: theme.colorScheme.surface.withValues(alpha: .55), borderRadius: BorderRadius.circular(20), border: Border.all(color: theme.dividerColor.withValues(alpha: .35))),
        child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
          Icon(Icons.add_card_rounded, color: theme.colorScheme.onSurfaceVariant),
          const SizedBox(height: 12),
          Text('More account types are coming', style: theme.textTheme.titleSmall?.copyWith(fontWeight: FontWeight.w700)),
          const SizedBox(height: 5),
          Text('Separate wallets, savings accounts, transfers, and account-level balances are planned for the next stage.', style: theme.textTheme.bodySmall?.copyWith(color: theme.colorScheme.onSurfaceVariant)),
        ]),
      ),
    ]);
  }
}

class TransactionTile extends StatelessWidget {
  const TransactionTile({super.key, required this.store, required this.transaction});
  final MontraStore store;
  final MontraTransaction transaction;
  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    final income = transaction.type == TransactionType.income;
    final tint = income ? const Color(0xFF8BD6AE) : theme.colorScheme.onSurface;
    final icon = switch (transaction.category) {
      'Food' => Icons.restaurant_outlined,
      'Bills' => Icons.receipt_long_outlined,
      'Transport' => Icons.directions_car_outlined,
      'Shopping' => Icons.shopping_bag_outlined,
      'Income' => Icons.south_west_rounded,
      _ => Icons.swap_horiz_rounded,
    };
    return Dismissible(
      key: ValueKey(transaction.id),
      direction: DismissDirection.endToStart,
      background: Container(alignment: Alignment.centerRight, padding: const EdgeInsets.only(right: 22), decoration: BoxDecoration(color: const Color(0xFFB75D52), borderRadius: BorderRadius.circular(16)), child: const Icon(Icons.delete_outline_rounded, color: Colors.white)),
      onDismissed: (_) => store.deleteTransaction(transaction.id),
      child: Padding(
        padding: const EdgeInsets.symmetric(vertical: 9, horizontal: 5),
        child: Row(children: [
          Container(width: 43, height: 43, decoration: BoxDecoration(color: theme.colorScheme.surfaceContainerHighest, borderRadius: BorderRadius.circular(14)), child: Icon(icon, size: 20, color: theme.colorScheme.onSurfaceVariant)),
          const SizedBox(width: 12),
          Expanded(child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
            Text(transaction.title, maxLines: 1, overflow: TextOverflow.ellipsis, style: theme.textTheme.bodyMedium?.copyWith(fontWeight: FontWeight.w700)),
            const SizedBox(height: 4),
            Text(transaction.category + ' · ' + DateFormat('MMM d').format(transaction.date), style: theme.textTheme.bodySmall?.copyWith(color: theme.colorScheme.onSurfaceVariant)),
          ])),
          const SizedBox(width: 8),
          Text((income ? '+' : '−') + money(store, transaction.amount), style: theme.textTheme.bodyMedium?.copyWith(fontWeight: FontWeight.w800, color: tint)),
        ]),
      ),
    );
  }
}

class _EmptyState extends StatelessWidget {
  const _EmptyState({required this.message});
  final String message;
  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);
    return Padding(padding: const EdgeInsets.all(36), child: Column(children: [
      Icon(Icons.inbox_outlined, size: 34, color: theme.colorScheme.onSurfaceVariant),
      const SizedBox(height: 10),
      Text(message, textAlign: TextAlign.center, style: theme.textTheme.bodyMedium?.copyWith(color: theme.colorScheme.onSurfaceVariant)),
    ]));
  }
}

Future<void> showAddTransaction(BuildContext context, MontraStore store) async {
  final titleController = TextEditingController();
  final amountController = TextEditingController();
  var type = TransactionType.expense;
  var category = 'Food';
  const categories = ['Food', 'Bills', 'Transport', 'Shopping', 'Health', 'Income', 'Other'];
  await showModalBottomSheet<void>(
    context: context, isScrollControlled: true, showDragHandle: true,
    builder: (sheetContext) => StatefulBuilder(builder: (context, setSheetState) => Padding(
      padding: EdgeInsets.fromLTRB(22, 8, 22, MediaQuery.of(context).viewInsets.bottom + 24),
      child: SingleChildScrollView(child: Column(crossAxisAlignment: CrossAxisAlignment.start, mainAxisSize: MainAxisSize.min, children: [
        Text('New transaction', style: Theme.of(context).textTheme.headlineSmall?.copyWith(fontWeight: FontWeight.w800)),
        const SizedBox(height: 18),
        SegmentedButton<TransactionType>(
          segments: const [
            ButtonSegment(value: TransactionType.expense, label: Text('Expense'), icon: Icon(Icons.north_east_rounded)),
            ButtonSegment(value: TransactionType.income, label: Text('Income'), icon: Icon(Icons.south_west_rounded)),
          ],
          selected: {type},
          onSelectionChanged: (value) => setSheetState(() {
            type = value.first;
            category = type == TransactionType.income ? 'Income' : 'Food';
          }),
        ),
        const SizedBox(height: 14),
        TextField(controller: titleController, textCapitalization: TextCapitalization.sentences, decoration: const InputDecoration(labelText: 'Description', hintText: 'e.g. Weekly groceries')),
        const SizedBox(height: 12),
        TextField(controller: amountController, keyboardType: const TextInputType.numberWithOptions(decimal: true), decoration: InputDecoration(labelText: 'Amount (' + store.currency + ')')),
        const SizedBox(height: 12),
        DropdownButtonFormField<String>(
          value: category, decoration: const InputDecoration(labelText: 'Category'),
          items: categories.map((item) => DropdownMenuItem(value: item, child: Text(item))).toList(),
          onChanged: (value) { if (value != null) setSheetState(() => category = value); },
        ),
        const SizedBox(height: 20),
        SizedBox(width: double.infinity, child: FilledButton(
          onPressed: () async {
            final amount = double.tryParse(amountController.text.trim().replaceAll(',', '.'));
            final title = titleController.text.trim();
            if (title.isEmpty || amount == null || amount <= 0) {
              ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Enter a description and a valid amount.')));
              return;
            }
            await store.addTransaction(MontraTransaction(
              id: DateTime.now().microsecondsSinceEpoch.toString(),
              title: title, amount: amount,
              category: type == TransactionType.income ? 'Income' : category,
              date: DateTime.now(), type: type,
            ));
            if (context.mounted) Navigator.pop(context);
          },
          child: const Padding(padding: EdgeInsets.all(13), child: Text('Save transaction')),
        )),
      ])),
    )),
  );
}

Future<void> showSettings(BuildContext context, MontraStore store) async {
  await showModalBottomSheet<void>(
    context: context, showDragHandle: true,
    builder: (context) => AnimatedBuilder(animation: store, builder: (context, _) => Padding(
      padding: const EdgeInsets.fromLTRB(22, 8, 22, 28),
      child: Column(mainAxisSize: MainAxisSize.min, crossAxisAlignment: CrossAxisAlignment.start, children: [
        Text('Settings', style: Theme.of(context).textTheme.headlineSmall?.copyWith(fontWeight: FontWeight.w800)),
        const SizedBox(height: 18),
        SwitchListTile(
          contentPadding: EdgeInsets.zero,
          title: const Text('Dark appearance'),
          subtitle: const Text('Use MONTRA in a darker palette'),
          value: store.isDark,
          onChanged: (_) => store.toggleTheme(),
        ),
        const SizedBox(height: 8),
        DropdownButtonFormField<String>(
          value: store.currency,
          decoration: const InputDecoration(labelText: 'Display currency'),
          items: const [
            DropdownMenuItem(value: 'TND', child: Text('TND · Tunisian dinar')),
            DropdownMenuItem(value: 'EUR', child: Text('EUR · Euro')),
            DropdownMenuItem(value: 'USD', child: Text('USD · US dollar')),
            DropdownMenuItem(value: 'GBP', child: Text('GBP · Pound sterling')),
          ],
          onChanged: (value) { if (value != null) store.setCurrency(value); },
        ),
        const SizedBox(height: 18),
        Text('Your entries stay on this device in this prototype. No bank account is connected.', style: Theme.of(context).textTheme.bodySmall?.copyWith(color: Theme.of(context).colorScheme.onSurfaceVariant)),
      ]),
    )),
  );
}
