// NumLock show/hide, tray icon, autostart and middle-click copy for qalculate-qt (Windows).
// Added on top of https://github.com/Qalculate/qalculate-qt (GPL-2.0-or-later).
#pragma once
#include <QAbstractNativeEventFilter>
#include <QApplication>
#include <QDir>
#include <QMainWindow>
#include <QMenu>
#include <QMouseEvent>
#include <QSessionManager>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QToolTip>
#include "keys.h"
#include "layout.h"

namespace numlock {

static QMainWindow *win = nullptr;
static bool quitting = false;

static void showCalculator() {
	win->setWindowState(win->windowState() & ~Qt::WindowMinimized);
	win->show();
	HWND h = reinterpret_cast<HWND>(win->winId());
	// Windows lets a background program take focus only while attached to the foreground thread.
	DWORD other = GetWindowThreadProcessId(GetForegroundWindow(), nullptr);
	DWORD own = GetCurrentThreadId();
	if(other && other != own) AttachThreadInput(own, other, TRUE);
	SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	SetForegroundWindow(h);
	if(other && other != own) AttachThreadInput(own, other, FALSE);
	win->raise();
	win->activateWindow();
}

static void hideCalculator() {
	saveLayout(win);
	win->hide();
}

static void toggle() {
	QWidget *active = QApplication::activeWindow();
	if(win->isVisible() && !win->isMinimized() && active) hideCalculator();
	else showCalculator();
}

class Filter : public QObject {
	public:
		using QObject::QObject;
		bool eventFilter(QObject *o, QEvent *e) override {
			if(o == win && e->type() == QEvent::Close && !quitting) {
				// The close button hides to the tray, so NumLock keeps working.
				e->ignore();
				hideCalculator();
				return true;
			}
			if(!layoutApplied && o == win && e->type() == QEvent::Show) QTimer::singleShot(0, win, [](){applyLayout(win);});
			if(e->type() == QEvent::MouseButtonPress && static_cast<QMouseEvent*>(e)->button() == Qt::MiddleButton) {
				QWidget *w = qobject_cast<QWidget*>(o);
				if(w && w->window() == win) {
					// 7 = "expression + result" as plain text on one line.
					QMetaObject::invokeMethod(win, "shortcutClicked", Q_ARG(int, static_cast<int>(SHORTCUT_TYPE_COPY_RESULT)), Q_ARG(QString, QStringLiteral("7")));
					QToolTip::showText(QCursor::pos(), QStringLiteral("Скопійовано"), w, QRect(), 900);
					return true;
				}
			}
			return false;
		}
};

static void install(QMainWindow *window) {
	win = window;
	QApplication::setQuitOnLastWindowClosed(false);
	win->setWindowFlag(Qt::Tool, true); // no taskbar button
	qApp->installEventFilter(new Filter(qApp));
	QObject::connect(qApp, &QGuiApplication::commitDataRequest, qApp, [](QSessionManager&){
		quitting = true;
		saveLayout(win);
	});

	QSystemTrayIcon *tray = new QSystemTrayIcon(QApplication::windowIcon(), qApp);
	QMenu *menu = new QMenu();
	menu->addAction(QStringLiteral("Калькулятор"), qApp, [](){showCalculator();});
	menu->addAction(QStringLiteral("Вийти"), qApp, [](){
		saveLayout(win);
		quitting = true;
		if(win->close()) qApp->quit();
		else quitting = false;
	});
	tray->setContextMenu(menu);
	tray->setToolTip(QStringLiteral("Qalculate!"));
	QObject::connect(tray, &QSystemTrayIcon::activated, qApp, [](QSystemTrayIcon::ActivationReason r){
		if(r == QSystemTrayIcon::Trigger) showCalculator();
	});
	tray->show();

	// Called on the keyboard thread; the window is touched only on its own thread.
	startKeyboard([](){QMetaObject::invokeMethod(win, [](){toggle();}, Qt::QueuedConnection);});
	if(!(GetKeyState(VK_NUMLOCK) & 1)) {
		keybd_event(VK_NUMLOCK, 0x45, KEYEVENTF_EXTENDEDKEY, 0);
		keybd_event(VK_NUMLOCK, 0x45, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
	}

	// Start with Windows, hidden in the tray.
	QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"), QSettings::NativeFormat);
	run.setValue(QStringLiteral("QalculateNumLock"), QStringLiteral("\"%1\" --tray").arg(QDir::toNativeSeparators(QApplication::applicationFilePath())));
}

}
