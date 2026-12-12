# MONTRA — Product specification

## Product promise

MONTRA makes personal money easier to understand without turning finance into a noisy dashboard. It should feel precise, calm, and dependable.

## Visual system

- Near-black graphite surfaces in dark mode; warm off-white surfaces in light mode.
- Restrained mint/green accent for positive cash flow.
- Muted neutral text, strong numeric hierarchy, generous spacing, and compact but readable cards.
- Avoid gradients, neon colors, excessive glass effects, and decorative chart clutter.
- Use motion only to communicate state changes; respect reduced-motion settings.

## Core areas

1. **Overview:** available balance, income/expense summary, spending trend, recent activity.
2. **Activity:** searchable, filterable transaction history with add, edit, and delete.
3. **Budgets:** monthly category limits, progress, and remaining amounts.
4. **Accounts:** user-managed wallets and accounts, with balances and account-level activity.
5. **Settings:** theme, currency, privacy, export/backup, and app preferences.

## Data and privacy

- Local-first by default; no mandatory account or cloud service.
- Explicit consent before any future bank connection or cloud synchronization.
- Never collect or transmit transaction data for analytics by default.
- Clear distinction between user-entered data, imported data, and sample/demo data.
- Provide export and deletion controls before a production release.
- Store secrets only in platform-backed secure storage; do not store credentials in preferences.

## Roadmap

### Foundation
- Flutter project structure and platform scaffolding.
- Design tokens, responsive navigation, and theme support.
- Local transaction model and persistence.

### Personal finance MVP
- Full transaction CRUD, categories, recurring items, and search.
- Accounts and transfers.
- Monthly budgets and category-level progress.
- Spending analytics and date-range filters.
- CSV export and encrypted backup.

### Release readiness
- Automated unit/widget tests and accessibility checks.
- Data migration strategy and robust backup/restore.
- Privacy review, error handling, and performance checks.
- Signed iOS, Android, and Windows release pipelines.
