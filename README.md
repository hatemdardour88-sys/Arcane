# ARCANE

**ARCANE** is a Windows-first desktop web browser designed around a calm, customizable workspace and user-controlled browsing.

The project combines an Arc-inspired interface with the Chromium web platform, built-in privacy protections, integrated notes, and a guided migration experience.

 > Project status: early prototype. The current build has a working Qt WebEngine shell, tabs, navigation, Split View, themes, and keyboard shortcuts. The broader product features below remain in development.

## Product principles

- **User control:** settings, data, and browsing preferences stay under the user's control.
- **Privacy by default:** built-in content blocking applies to regular and private windows.
- **Useful integration:** notes, workspaces, bookmarks, and browsing belong in one coherent interface.
- **Transparent behavior:** imports and permissions are explicit; no silent collection or transfer of sensitive data.
- **Practical foundations:** use established browser components rather than attempting to write a browser engine from scratch.

## Planned experience

- Arc-inspired vertical tabs, pinned tabs, workspaces, and a compact address/search bar.
- Chromium-based page rendering.
- Google as the initial default search engine, configurable later.
- Native network-level ad and tracker blocking in regular and private sessions.
- Built-in notes with folders, autosave, search, pinning, and optional website association.
- Bookmarks, history, downloads, and site-permission controls.
- Customizable new-tab/home workspace and dark, light, and system themes.
- First-launch interactive tutorial.
- Browser-data import from supported browsers, with category-by-category user consent.

## Planned technology

- **Language:** C++
- **Browser engine:** Qt WebEngine (Chromium-based)
- **Desktop UI:** Qt 6
- **Local persistence:** SQLite
- **Initial target:** Windows 10/11 (64-bit)

Exact dependency versions and build requirements will be pinned during the engineering setup.

## Documentation

- [Product and development specification](docs/PRODUCT_SPEC.md)

## Development status

The repository contains an early browser prototype and a Windows installer workflow. The installer is not considered ready until the Windows build and artifact upload succeed. Private browsing, content blocking, notes, bookmarks, history, downloads, workspaces, onboarding, browser import, and a complete permission center are still planned.

## License

A license has not been selected yet. Until one is added, all rights are reserved by the project owner.
