// Qt-side helpers Autotakeout's Rust code calls: the application (native text),
// the QML engine with its theme-icon provider, clipboard, and screenshot hook.
#pragma once

#include <QtCore/QString>
#include "rust/cxx.h"

void autotakeout_create_app();
int autotakeout_run(const QString& url, const QString& importPath);
void autotakeout_set_icon_theme(bool dark);
void autotakeout_grab_windows(const QString& path);
void autotakeout_copy_text(const QString& text);
QString autotakeout_clipboard_text();
void autotakeout_quit();
