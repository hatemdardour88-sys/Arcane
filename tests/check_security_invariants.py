#!/usr/bin/env python3
"""Lightweight source-level regression checks for ARCANE's security boundaries.

These checks do not replace runtime/browser-engine security testing. They make
important defaults visible to CI and catch accidental removal of key guards.
"""
from pathlib import Path

source = Path("src/MainWindow.cpp").read_text(encoding="utf-8")

required = {
    "plugins disabled": "QWebEngineSettings::PluginsEnabled, false",
    "script popups disabled": "QWebEngineSettings::JavascriptCanOpenWindows, false",
    "clipboard access disabled": "QWebEngineSettings::JavascriptCanAccessClipboard, false",
    "local file access disabled": "QWebEngineSettings::LocalContentCanAccessFileUrls, false",
    "mixed active content disabled": "QWebEngineSettings::AllowRunningInsecureContent, false",
    "drop navigation disabled": "QWebEngineSettings::NavigateOnDropEnabled, false",
    "private off-the-record profile": "new QWebEngineProfile(this)",
    "separate private request interceptor": "m_privateProfile->setUrlRequestInterceptor(m_privateRequestBlocker)",
    "user allowlist applied": "m_userAllowedHosts",
    "user-reviewed import preview": "Review browser import",
    "import cancellation before commit": "QMessageBox::Ok | QMessageBox::Cancel",
    "HTTP(S)-only imported URLs": 'url.scheme() != "http" && url.scheme() != "https"',
}
missing = [label for label, token in required.items() if token not in source]
if missing:
    raise SystemExit("Security/import regression checks failed: " + ", ".join(missing))
print(f"Passed {len(required)} ARCANE security/import source checks.")
