# ARCANE

**ARCANE** is a Windows-first desktop browser prototype built with C++ and Qt WebEngine. Its interface takes broad interaction inspiration from vertical-workspace browsers while retaining an original ARCANE identity.

> **Status: active prototype — not production-ready.** Feature code is being added in stages and must pass the Windows CI build and manual testing before release.

## Implemented in the current source

- Chromium-based page rendering, tabs, navigation, Google address-bar search, and keyboard shortcuts.
- Side-by-side Split View with independent panes.
- Dark, light, and system appearance modes.
- Private tabs using a separate off-the-record WebEngine profile. Private browsing history, recently closed tabs, bookmark URLs, and download-list entries are not persisted; the temporary profile is cleared when its last private tab closes.
- Native domain-based request blocking in regular and private profiles, with EasyList/EasyPrivacy update and local cache. Advanced cosmetic and full ABP syntax are not supported; this is **not a complete EasyList/AdGuard-class blocker**.
- Website permission prompts, origin-scoped saved decisions, and a permission review/revocation center. Private-mode decisions remain session-only.
- Notes with autosave, folders, search, pinning, and website association.
- Bookmarks with folders, search, add/remove, and HTML import.
- Searchable browsing history with individual and full deletion.
- Download destination prompts, active-download cancellation, and a local download list.
- Workspaces with create, rename, delete, and workspace-scoped tabs.
- First-run feature tour with replay.
- Browser-data import for bookmarks/history from supported Chrome, Edge, Brave, Opera, and Firefox profiles. Passwords, cookies, and active sessions are not imported.
- Customizable new-tab shortcuts and regular-session restoration, including Split View panes.

## Still required before a full release

- A maintained, fully compatible content-blocking engine with complete ABP syntax, cosmetic filtering, and per-site exceptions.
- Import preview, broader settings migration, and additional browser-profile compatibility testing.
- More extensive WebRTC compatibility testing across calling websites and devices; support depends on each website's own web client.
- Security review, automated regression tests, crash handling, accessibility review, and performance measurements.
- A verified Windows installer build. The installer workflow exists, but no installer should be considered ready until CI succeeds and the artifact is checked.

## Technology

- **Language:** C++20
- **UI:** Qt 6 Widgets
- **Browser engine:** Qt WebEngine (Chromium-based)
- **Persistence:** QSettings-backed local application data in this prototype
- **Initial target:** Windows 10/11, 64-bit

## Build and packaging

The GitHub Actions workflow builds ARCANE on Windows and packages a per-user installer with Inno Setup. The installer is not code-signed yet. A successful build and artifact upload are required before installation is recommended.

## Documentation

- [Product and development specification](docs/PRODUCT_SPEC.md)

## License

A license has not been selected yet. Until one is added, all rights are reserved by the project owner.
