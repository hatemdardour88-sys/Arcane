# ARCANE

**ARCANE** is a Windows-first desktop browser prototype written in C++ and built with Qt WebEngine. It uses an original visual identity with broad inspiration from vertical-workspace browsers.

> **Status: active prototype, not production-ready.** The code now contains substantially more than the initial browser shell, but the latest combined changes still require a successful Windows CI build and manual runtime testing before a release candidate.

## Interface direction

ARCANE's desktop shell is being redesigned around a vertical workspace-and-tab sidebar, a Favorites grid, grouped Pinned and Today tabs, compact browser chrome, a calmer dark/light palette, and a distinct ARCANE application icon. The implementation is native Qt 6 on Windows; it adapts familiar Arc-style interaction patterns without shipping macOS-only AppKit code or Arc/Cra branding.

## Implemented in the current source

- Qt WebEngine page rendering, tabs, navigation, Google/Bing/DuckDuckGo/Brave Search address-bar providers, and keyboard shortcuts.
- Separate **disk-backed regular profile** and **off-the-record private profile**. Normal cookies/cache/site storage persist; private data is isolated and discarded when the last private tab closes.
- Split View with independent pages, plus tab context actions for pinning, duplicating, and closing other tabs within the current workspace.
- Persistent workspaces with create, rename, delete, and workspace-scoped tabs.
- Dark, Light, and System appearance modes, plus customizable new-tab shortcuts.
- Native request blocking in regular and private profiles, with user-managed per-domain allowlisting. EasyList and EasyPrivacy are fetched/cached, but the current parser supports only a domain-rule subset; this is **not a full uBlock Origin / AdGuard-class engine**.
- Origin-scoped website permission prompts for camera, microphone, location, notifications, and screen sharing; saved regular-profile choices can be reviewed and revoked. Private-session choices are not persisted.
- First-run tutorial, replayable from the sidebar.
- Notes with autosave, folders, search, pinning, optional website association, slash-command formatting, and click-to-toggle task items.
- Bookmarks with folders and search; browsing history with search and individual/full deletion.
- Download destination selection, active-download cancellation, and a completed-download list.
- Browser-data import for bookmarks/history from supported Chrome, Edge, Brave, Opera, and Firefox profiles, plus HTML bookmarks. A recognized default search provider can also be imported. The default search engine is configurable in Browser Settings. Passwords, payment data, cookies, extensions, and active sessions are not copied.
- Regular-session tab/workspace restoration; private tabs are excluded.
- WebRTC foundations: user-mediated camera/microphone permissions, a screen/window source picker, fullscreen approval, and user-initiated new-window handling.

## Still required before a full release

- Full content-blocking syntax, cosmetic filters, proper allowlisting, and robust filter-list exception management.
- Broader import compatibility, preview, settings migration, and additional profile-format testing.
- Device-selection controls and real-world testing of calling sites such as Zoom, WhatsApp Web, and Instagram where their web clients enable calling. Compatibility depends on each service.
- A true draggable block editor (the current Notes editor is rich text with slash commands, not independent movable blocks).
- Automated regression/security tests, real-device QA, crash handling, accessibility checks, and RAM/startup measurements.
- Secure update/signing infrastructure and a verified release installer. Current Inno Setup output is unsigned; SmartScreen may warn.

## Technology

- **Language:** C++20
- **UI:** Qt 6 Widgets
- **Browser engine:** Qt WebEngine (Chromium-based)
- **Local application data:** QSettings and a disk-backed Qt WebEngine profile
- **Initial target:** Windows 10/11, 64-bit

## Build and packaging

Before configuring a local Windows build, install Pillow with `python -m pip install pillow`, then run `python tools/build_icon.py`. The script renders the supplied ARCANE logo from `assets/arcane.svg` into the Qt PNG resource and a multi-size Windows ICO. The Windows CI workflow does this automatically.

GitHub Actions builds ARCANE on Windows and packages a per-user installer with Inno Setup. Do not treat an artifact from an older commit as a current release: use only the installer artifact associated with the latest successful workflow run.

## Documentation

- [Product and development specification](docs/PRODUCT_SPEC.md)
- [Windows manual QA checklist](docs/QA_CHECKLIST.md)

## License

A license has not been selected yet. Until one is added, all rights are reserved by the project owner.
