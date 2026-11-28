// Qt-side helpers Latch's Rust code calls: QGuiApplication setup (native text),
// theme-icon image provider, secure clipboard with password-manager secret hint,
// and offscreen screenshot capture.
#pragma once

#include <QtCore/QString>
#include "rust/cxx.h"

void latch_create_app();
int latch_run(const QString& url, const QString& importPath);
void latch_set_icon_theme(bool dark);
void latch_grab_windows(const QString& path);
void latch_copy_text(const QString& text, bool is_secret);
void latch_clear_clipboard_if_matches(const QString& expected);
void latch_quit();
