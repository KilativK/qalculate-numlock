import pathlib


def patch(path, edits):
    p = pathlib.Path(path)
    s = p.read_text(encoding="utf-8")
    for old, new, count in edits:
        if count == 0 and old in s:  # any number of times, at least once
            pass
        elif s.count(old) != count:
            raise SystemExit(f"{path}: expected {count or 'some'}, found {s.count(old)}: {old}")
        s = s.replace(old, new)
    p.write_text(s, encoding="utf-8")


patch("src/main.cpp", [
    ('#include "qalculateqtsettings.h"\n', '#include "qalculateqtsettings.h"\n#include "numlock.h"\n', 1),
    ("parser->process(app);", 'parser->addOption(QCommandLineOption("tray"));\n\tparser->process(app);', 1),
    ("std::string homedir = getLocalDir();", "if(settings->allow_multiple_instances < 0) settings->allow_multiple_instances = 0;\n\tstd::string homedir = getLocalDir();", 1),
    ("QalculateWindow *win = new QalculateWindow();", "numlock::prepareLayout();\n\tQalculateWindow *win = new QalculateWindow();", 1),
    ("win->show();\n", 'numlock::install(win);\n\tif(!parser->isSet("tray")) win->show();\n', 1),
])

patch("src/qalculatewindow.cpp", [
    # Hiding the whole window also hides its panels; that must not count as the user closing them.
    ("if(!b && (windowState() & Qt::WindowMinimized)) return;", "if(!b && (!isVisible() || (windowState() & Qt::WindowMinimized))) return;", 0),
    ("settings->show_bases = basesDock->isVisible();", "settings->show_bases = !basesDock->isHidden();", 0),
])
