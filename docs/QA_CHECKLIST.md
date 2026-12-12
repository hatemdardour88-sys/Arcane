# ARCANE Manual QA Checklist

This checklist records what must be exercised on a real Windows machine before a public release. A successful compile or installer package does not prove that the browser works correctly at runtime.

## Fresh installation and startup
- [ ] Install from the generated per-user installer on a clean Windows 10/11 x64 account.
- [ ] Launch ARCANE from the Start Menu and optional desktop shortcut.
- [ ] Confirm the app starts without an administrator prompt.
- [ ] Confirm the supplied ARCANE logo appears in the window, taskbar, Start Menu shortcut, and installer wizard; check that no generic/blank icon remains.
- [ ] Confirm WebEngine helper processes, resources, locales, and Qt plugins are deployed.
- [ ] Open Notes and Settings, then use Home/New Tab to return to the browser; confirm the active tab and address bar are restored.
- [ ] Uninstall ARCANE and verify the uninstaller removes application files without silently deleting user browsing data.

## Normal profile persistence
- [ ] Sign in to a test website in a normal tab, close ARCANE, relaunch, and confirm the session persists where the site allows persistent cookies.
- [ ] Confirm local storage, site settings, and normal cookies are isolated under the ARCANE regular profile.
- [ ] Verify that clearing regular-profile cookies/cache signs out websites and clears cached resources.
- [ ] Verify normal tabs restore after closing/relaunching, including workspace and pinned-tab state.

## Private browsing
- [ ] Open a private tab and confirm it is marked separately from normal tabs.
- [ ] Sign in to a test website in a private tab; confirm that its cookies and site storage do not appear in a normal tab.
- [ ] Close the last private tab, reopen a private tab, and confirm the previous private session is gone.
- [ ] Confirm private URLs are not added to history, recently closed tabs, session restore, bookmarks, or the persistent downloads list.
- [ ] Confirm private permissions are asked for again and are not saved as regular-profile decisions.
- [ ] Test a private Split View and confirm both panes use the private profile.

## Tabs, workspaces, and Split View
- [ ] Create, close, reopen, duplicate, and pin/unpin tabs.
- [ ] Close other tabs and verify it only affects the selected workspace.
- [ ] Create, rename, switch, and delete workspaces; confirm tabs move as expected.
- [ ] Open Split View, navigate both panes independently, close Split View, and verify the primary pane remains intact.
- [ ] Confirm both panes remain active in the selected tab and background tabs freeze/resume correctly.
- [ ] Test media playback and an active call before/after switching tabs to confirm real-time pages are not suspended unexpectedly.

## Notes, bookmarks, and history
- [ ] Create/edit/delete notes and verify autosave after switching notes and closing/reopening the browser.
- [ ] Insert a to-do item from the slash menu and toolbar; toggle it by clicking its checkbox and using the keyboard; verify its state persists after autosave and restart.
- [ ] Create workspace-specific notes folders, filter the page list by folder, move notes between folders, pin notes, and search by title/body.
- [ ] Attach a note to a website and use the current-site filter.
- [ ] Confirm private tabs do not silently associate their URLs with saved notes.
- [ ] Create bookmarks, organize them into folders, search, open, and remove them.
- [ ] Search, open, remove individual history entries, and clear all history.

## Downloads
- [ ] Download a small file from a trusted test site and verify the save dialog/path.
- [ ] Verify progress is shown in Downloads and active downloads can be cancelled.
- [ ] Open a completed download and remove it from the list.
- [ ] Confirm private downloads are not written to the persistent download list.
- [ ] Test interrupted downloads and duplicate filenames.

## Import
- [ ] Import Chromium bookmarks from Chrome, Edge, Brave, and Opera profiles.
- [ ] Import Chromium history from profiles after closing the source browser if its database is locked.
- [ ] Import Firefox bookmarks/history from a Firefox profile.
- [ ] Import bookmark HTML.
- [ ] Import a supported default search preference where source-profile data contains a known provider.
- [ ] Confirm duplicate bookmarks/history are skipped and a result report is shown.
- [ ] Import a recognized search provider and verify the address-bar setting changes; test manual selection of all available providers.
- [ ] Confirm source profile files are not modified.
- [ ] Confirm passwords, payment methods, cookies, extensions, and live sessions are not copied.

## Privacy, permissions, and calling
- [ ] Verify the ad/tracker blocking toggle affects regular and private tabs.
- [ ] Verify cached filter rules remain usable when a filter update fails.
- [ ] Add a test domain to the blocker allowlist, confirm its subdomains are exempted in regular and private tabs, then remove the exception and confirm blocking resumes.
- [ ] Verify the UI accurately describes the current domain-rule subset; test-list syntax and cosmetic filtering are not assumed to work.
- [ ] Test camera, microphone, combined camera/microphone, location, and notification prompts.
- [ ] Verify regular permission decisions persist per exact origin and can be revoked.
- [ ] Verify private permission decisions do not persist.
- [ ] Test screen-sharing picker cancellation and screen/window selection.
- [ ] Test fullscreen request approval and exit.
- [ ] Test user-initiated popups/new windows and confirm unsolicited script popups are ignored.
- [ ] Test conferencing on Zoom, WhatsApp Web, Instagram web where calling is enabled, and other target sites. Record site-specific limitations rather than assuming full compatibility.
- [ ] Test microphone/camera selection, Windows device removal, audio output, network interruption, and reconnect behavior. Device selection support is not yet considered complete.

## Performance, accessibility, and release security
- [ ] Measure cold startup, idle RAM, RAM at 5/10/20 tabs, and Split View memory.
- [ ] Verify frozen-tab reactivation and check that audible or active real-time pages remain responsive.
- [ ] End a microphone/camera session in a background tab and confirm the tab can become eligible for freezing again after the page engine reports it inactive.
- [ ] Test Windows display scaling, keyboard-only navigation, focus indicators, and reduced-motion expectations.
- [ ] Verify the address-bar security indicator distinguishes HTTPS from plain HTTP and explains the difference.
- [ ] Verify TLS certificate errors are not bypassed.
- [ ] Verify external protocols and executable downloads require safe user-mediated handling.
- [ ] Verify Chromium sandboxing remains enabled in packaged builds.
- [ ] Scan and review installer/update artifacts; the current installer is not code-signed.
- [ ] Run the checklist on each release candidate and attach the results to the release.

## Current known limitations
- The ad/tracker engine parses a domain-based subset of EasyList/EasyPrivacy; it is not a full uBlock Origin-class engine and does not implement cosmetic filters or all rule syntax.
- Browser import currently targets bookmarks, history, and a limited set of known search-engine preferences. It does not import passwords, payment data, extensions, cookies, or settings comprehensively.
- WebRTC compatibility and device selection must be tested against actual web clients and Windows audio/video devices.
- Performance, security, accessibility, and installer behavior require real-machine manual verification.
