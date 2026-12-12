# MONTRA

**Your money. Your perspective.**

MONTRA is a personal finance companion designed around clarity, calm design, and local-first privacy. This repository is the new Flutter application, replacing the former Windows browser prototype.

## Product direction

- iOS-first experience, with Android and Windows targets from the same Flutter codebase.
- Overview of available balance, income, expenses, and recent activity.
- Transaction history with manual income and expense entry.
- Budget and spending-category overview.
- Wallet/account overview.
- Dark and light appearance.
- Configurable display currency (TND by default).
- Local storage on the device. No account, bank connection, analytics, or cloud sync is assumed.

## Current status

The first foundation build is an interactive prototype. It uses clearly identified sample transactions on first launch so the interface is populated; users can add and remove entries. Data is stored locally on the device. It is not connected to banks and does not provide financial advice.

## Development

Install the current stable Flutter SDK, then run:

\`\`\`sh
flutter create --platforms=ios,android,windows --project-name montra --org com.hatemdardour .
flutter pub get
flutter analyze
flutter test
flutter run
\`\`\`

The iOS build requires macOS and Xcode. Windows builds require the Windows desktop toolchain and Visual Studio C++ workload.

## Privacy

Transaction data is stored locally using the platform's application preferences. There is no network service in this prototype. Do not use sample data as real financial records.

## License

No open-source license has been selected. All rights are reserved by the project owner unless a license is added.
