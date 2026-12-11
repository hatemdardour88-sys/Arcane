# ARCANE — Product & Development Specification

**Product name:** ARCANE  
**Product type:** Desktop web browser  
**Initial platform:** Windows 10/11, 64-bit  
**Initial search provider:** Google  
**Status:** Active Windows prototype. Core browser, workspace, notes, privacy, importing, and packaging foundations are present; automated/manual release validation remains incomplete.

## Current implementation status

The repository contains a working prototype, not a release-ready browser. Implemented foundations include regular/private Qt WebEngine profiles, tabs and Split View, pinned tabs, workspace management, theme and search-provider settings, notes, bookmarks, history, downloads, domain-based request blocking, origin-scoped site permission prompts, a screen/window share picker, and a basic browser-profile importer.

Known scope limitations: the content blocker parses only a subset of domain rules; browser migration is limited to bookmarks, history, and recognized search-provider preferences; password/cookie/session import is deliberately excluded; call compatibility and device selection have not been validated across real services; and performance, security, accessibility, and installer behavior need manual testing. See [the Windows QA checklist](QA_CHECKLIST.md).

## 1. Product vision

ARCANE is a desktop browser that brings browsing, organization, notes, and privacy controls into a single customizable workspace. It should feel focused and fluid, while remaining transparent and respectful of user choice.

ARCANE may take broad interaction inspiration from Arc-style browsers, but must use its own visual identity, assets, layouts, and implementation. It must not copy proprietary source code or branding.

## 2. Core experience

### 2.1 Browser shell
- Chromium-based website rendering through Qt WebEngine.
- Multiple tabs with create, close, duplicate, and restore behavior.
- Back, forward, reload/stop, address/search input, and secure-connection indicators.
- Keyboard shortcuts for common browser actions.
- Context menus and accessible focus/keyboard navigation.
- Separate regular and private browsing windows.

### 2.2 Arc-inspired navigation
- Vertical tab sidebar with pinned and regular tabs.
- Collapsible sidebar and compact browser chrome.
- Workspaces/spaces that organize tabs and related saved items.
- Clear active-tab state, tab grouping, and predictable drag-and-drop behavior.
- Smooth but restrained transitions; reduced-motion preference respected.
- Split View: show two independently navigable webpages side by side inside one tab, with a clear divider, equal initial sizing, focus-aware navigation controls, and an animated open/close transition.
- Split View can be toggled from the browser chrome and a keyboard shortcut; closing the split restores the remaining primary page without losing its navigation state.

### Performance and memory discipline
- Keep the native shell lightweight; avoid background polling except for low-frequency tab lifecycle maintenance.
- Use Qt WebEngine page lifecycle states to freeze inactive tabs and reactivate visible tabs, including both panes of the active Split View. Never freeze a tab while a WebRTC call or other user-requested real-time session is active.
- Never discard a tab automatically in the initial release; preserve page state and avoid surprising reloads. Add explicit, user-configurable memory-saving discard only after measurement and testing.
- Avoid unnecessary animations, duplicate web views, and persistent background services. Keep transitions short, eased, and interruptible.
- Measure startup time, idle memory, memory with multiple tabs, and recovery when returning to frozen tabs on representative Windows hardware.
- Match the interaction quality and visual rhythm of Arc-style browsing—subtle easing, compact controls, clear hierarchy, quiet surfaces, and consistent hover/focus states—while keeping ARCANE's own assets and identity.

### 2.3 Search
- Google is the default search engine on first launch.
- Address bar accepts both URLs and search queries.
- Search provider can be changed in settings.
- Search suggestions must be configurable and must not expose private-session activity to persistent history.

### 2.4 Built-in content blocking
- Native request-filtering layer; do not require an extension for baseline blocking.
- Apply equivalent blocking rules to regular and private sessions.
- Maintain filter lists with update status and source attribution.
- Provide per-site allowlisting and a clear way to disable blocking for a site.
- Avoid claiming that all ads or trackers can always be blocked.
- Private-session cookies, cache, history, and site storage must be isolated and discarded when the private session closes, subject to clearly documented exceptions required for active downloads or user-exported files.

### 2.5 Notes
- Create, edit, delete, and search notes.
- Folders, pinning, and autosave.
- Optional association between a note and a website.
- Notes persist across normal browser restarts.
- Notes are local by default; no account or cloud sync is assumed.
- Private-session notes must not silently persist into the regular profile. If private notes are offered, clearly explain their lifetime and provide an explicit export action.

### 2.6 Browser essentials
- Bookmarks and bookmark folders.
- Browsing history with search and deletion controls.
- Download manager with progress, open, reveal, and remove actions.
- Site permissions for camera, microphone, location, notifications, clipboard, and pop-ups.
- Password management must use secure platform-backed storage where feasible; never store plaintext passwords.

### 2.7 Web calling and conferencing
- Support standards-based WebRTC audio and video calls in supported web apps, including Zoom, WhatsApp Web, and Instagram where the service enables calling in its web client.
- Preserve browser-engine support for microphone, camera, and real-time audio/video; do not disable these APIs globally as a blanket security measure.
- Show a clear, per-origin permission prompt before first microphone or camera use. Allow once, allow while using the site, or deny; show active-use indicators and provide a quick way to revoke access.
- Let users choose available microphone, camera, and audio-output devices where supported by Qt WebEngine and Windows.
- Support meeting screen sharing only through an explicit, user-initiated screen/window/tab picker. Never allow a site to silently capture the screen.
- Support fullscreen video and conferencing layouts with a clear exit control.
- Handle device removal, permission denial, network changes, and call interruptions gracefully; do not freeze or suspend a tab while it has an active call.
- Test calling on supported web clients. Some services may limit features in browsers they do not officially support; ARCANE must explain such compatibility limits rather than promise every feature will work.

### 2.7 Home/workspace page
- Customizable new-tab page.
- User-managed shortcuts and saved websites.
- Workspace overview and quick access to notes/bookmarks.
- Widgets or integrations only when they have a clear user benefit and can be disabled.

## 3. First-run onboarding

On first launch, show a native ARCANE onboarding flow rather than a website.

Suggested steps:
1. Welcome and short explanation of ARCANE.
2. Explain tabs, pinned tabs, sidebar, and workspaces.
3. Introduce notes and website-associated notes.
4. Explain built-in blocking and site-level controls.
5. Offer browser-data import.
6. Confirm default search engine and appearance.
7. Finish with a brief interactive tour that can be replayed from Help/Settings.

Onboarding must be skippable, keyboard accessible, and resumable where practical.

## 4. Browser-data import

Offer an explicit import flow for supported installed browsers, initially targeting Chrome, Edge, Firefox, Brave, and Opera where their local data formats and platform access permit.

- Detect available browser profiles without reading or copying data before user consent.
- Let users choose the source browser/profile and individual categories.
- Initial categories: bookmarks, browsing history, and supported settings.
- Password import may be offered only where the source browser permits a supported, user-authorized export/import route. Explain the security implications and never bypass OS/browser protections.
- Support standard bookmark HTML and password CSV imports where appropriate, with clear warnings for sensitive files.
- Do not silently import cookies, active sessions, payment data, or credentials.
- Show a summary before import and a result report afterward.
- Do not delete or modify source-browser data.
- Handle malformed or unsupported records safely and report skipped items.

## 5. Appearance and accessibility

- Initial themes: Dark, Light, and System.
- Cohesive custom ARCANE design language; no copied Arc assets or proprietary interface code.
- Adjustable sidebar behavior and sensible density options.
- Respect Windows text scaling, keyboard navigation, high-contrast settings where possible, and reduced-motion preferences.
- Ensure readable contrast and clear focus indicators.

## 6. Technical architecture

### 6.1 Proposed stack
- C++ for application and browser integration.
- Qt 6 for desktop UI and Qt WebEngine for Chromium-based page rendering and application framework.
- Qt WebEngine (Chromium-based) for web rendering and browser processes.
- SQLite for structured local data such as notes, bookmarks metadata, workspaces, and preferences.

### 6.2 Architectural boundaries
- **Application shell:** windows, navigation, tabs, workspaces, settings, and lifecycle.
- **Browser adapter:** Qt WebEngine profiles, navigation, events, downloads, permissions, and isolated off-the-record private profiles.
- **Privacy service:** request filtering, filter-list management, site exceptions, and privacy controls.
- **Data layer:** SQLite schema, migrations, repositories, and backup/export behavior.
- **Import subsystem:** source detection, parsers, validation, preview, and explicit commit.
- **UI layer:** Qt widgets/QML as selected during implementation, with reusable components and theme tokens.

Keep browser-engine callbacks isolated from UI-thread work. Use asynchronous messaging for Qt WebEngine browser events and UI-thread work.

## 7. Security and privacy requirements

- Never collect browsing data for analytics by default.
- No silent upload or cloud synchronization.
- Protect local profile data with appropriate Windows permissions and secure storage for secrets.
- Preserve Chromium/Qt WebEngine sandboxing; never launch with sandbox-disabling flags in production.
- Keep Qt and Qt WebEngine on supported security updates; define a prompt, signed update channel before public release.
- Reject invalid TLS certificates by default; never add a click-through certificate-error bypass.
- Block mixed active content and disable insecure content execution.
- Disable legacy plugins, unrestricted clipboard access, web-triggered window creation, local-file access from local web content, and screen capture by default unless a feature has a justified permission flow.
- Gate camera, microphone, screen sharing, location, notifications, clipboard, pop-ups, downloads, and fullscreen behind explicit user-mediated permission decisions; default to deny where practical and provide revocation controls. Camera/microphone use must remain available for WebRTC after permission is granted.
- Keep regular and private sessions on separate browser profiles and storage. Never share cookies, cache, service workers, or permissions between them.
- Validate external protocol launches and downloads; require user confirmation before opening external applications or executable files.
- Treat every website, download, bookmark, imported file, and extension-like integration as untrusted input.
- Use a strict Content Security Policy for ARCANE-owned internal pages; do not interpolate untrusted data into HTML or JavaScript.
- Restrict privileged native functionality to trusted ARCANE-owned pages; ordinary websites must not receive native bridges or filesystem access.
- Apply Chromium Safe Browsing / reputation checks where supported and disclose any network lookups needed by the protection service.
- Use signed installers and updates, verify signatures before installation, and protect update metadata against tampering.
- Add automated security tests for navigation, permissions, profile isolation, downloads, TLS failures, and internal-page injection.
- Never write passwords or tokens to logs.
- Validate imported files and treat their contents as untrusted input.
- Keep private profile storage separate from regular profile storage.
- Provide clear controls to clear history, cookies, cache, downloads list, and site data.
- Explain limitations of private browsing: it does not make a user anonymous to websites, networks, employers, or internet providers.

## 8. Delivery roadmap

### Phase 0 — Foundation
- Repository structure, build documentation, dependency strategy, coding conventions, and CI.
- Confirm Qt/Qt WebEngine compatibility and pin supported versions.
- Build a minimal Windows desktop shell.

### Phase 1 — Browser MVP
- Qt WebEngine initialization and page rendering.
- Address/search bar, navigation controls, tabs, and basic window lifecycle.
- Basic settings and persistent regular profile.

### Phase 2 — ARCANE interface
- Vertical tabs, pinned tabs, sidebar, workspaces, themes, and keyboard shortcuts.

### Phase 3 — Privacy
- Native request filtering in regular and private sessions.
- Site exceptions, filter updates, and privacy controls.

### Phase 4 — Notes and browser essentials
- Notes, bookmarks, history, downloads, and site permissions.

### Phase 5 — Onboarding and migration
- Native tutorial.
- Browser detection, import preview, supported data parsers, and import reports.

### Phase 6 — Hardening and release
- Automated tests, crash handling, accessibility review, security review, installer, update strategy, and release documentation.

## 9. Definition of done for the first public MVP

The first public MVP is not complete until it can:
- Launch reliably on a clean supported Windows installation.
- Render ordinary modern websites through Qt WebEngine.
- Navigate between multiple tabs.
- Persist regular-profile bookmarks and settings.
- Provide a working native ad/tracker blocking baseline in both regular and private sessions.
- Keep private browsing data isolated and clear it at session end.
- Create, edit, search, and persist notes.
- Provide a usable native first-run tutorial.
- Import at least bookmarks from one supported browser with explicit consent and a clear completion report.
- Pass documented smoke tests and ship with installation/uninstallation instructions.

## 10. Open engineering decisions

These must be resolved before implementation is treated as production-ready:
- Exact Qt 6 and Qt WebEngine versions and Windows deployment strategy, including a security-update cadence.
- Qt Widgets versus Qt Quick for the interface.
- Qt WebEngine runtime deployment and Windows installer approach.
- Filter-list sources, update mechanism, and licensing.
- Secure password import/storage scope.
- Automatic update and crash-reporting policy (opt-in only unless separately justified).
- Project license.
