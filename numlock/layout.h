// Window layout: compact with the keypad on the first start, afterwards whatever the user left.
#pragma once
#include <QDockWidget>
#include <QGuiApplication>
#include <QMainWindow>
#include <QScreen>
#include <QSettings>
#include <QSplitter>
#include <QWindow>
#include "keypadwidget.h"

namespace numlock {

static bool firstLayout = false;
static bool layoutApplied = false;

// Before the window is created: forget the layout saved by earlier versions, once.
static void prepareLayout() {
	QSettings mark(QStringLiteral("HKEY_CURRENT_USER\\Software\\QalculateNumLock"), QSettings::NativeFormat);
	firstLayout = !mark.contains(QStringLiteral("LayoutReady"));
	if(!firstLayout) return;
	settings->window_state.clear();
	settings->window_geometry.clear();
	settings->splitter_state.clear();
	settings->keypad_type = KEYPAD_GENERAL;
	settings->show_keypad = 1;
	settings->hide_numpad = false;
	settings->show_bases = 0;
}

static void saveLayout(QMainWindow *w) {
	// Before the window has been shown there is nothing new to remember.
	if(!layoutApplied) return;
	QSettings mark(QStringLiteral("HKEY_CURRENT_USER\\Software\\QalculateNumLock"), QSettings::NativeFormat);
	mark.setValue(QStringLiteral("Window"), w->geometry());
	settings->window_state = w->saveState();
	settings->window_geometry = w->saveGeometry();
	if(QSplitter *s = w->centralWidget()->findChild<QSplitter*>()) settings->splitter_state = s->saveState();
	if(QDockWidget *bases = w->findChild<QDockWidget*>(QStringLiteral("number-bases-dock"))) settings->show_bases = !bases->isHidden();
	settings->savePreferences(settings->save_mode_on_exit);
}

// After the window is on screen for the first time: small, in the corner above the taskbar.
static void applyFirstLayout(QMainWindow *w) {
	w->resize(414, 349);
	if(QDockWidget *keypad = w->findChild<QDockWidget*>(QStringLiteral("keypad-dock"))) w->resizeDocks({keypad}, {185}, Qt::Vertical);
	if(QSplitter *s = w->centralWidget()->findChild<QSplitter*>()) {
		// The history gets the room, the input field one line.
		QList<int> sizes;
		for(int i = 0; i < s->count(); i++) sizes << (s->widget(i)->inherits("HistoryView") ? 82 : 33);
		s->setSizes(sizes);
	}
	const QRect area = w->screen()->availableGeometry();
	const QRect frame = w->frameGeometry();
	w->move(area.right() - frame.width() - 11, area.bottom() - frame.height() - 11);
	firstLayout = false;
	QSettings mark(QStringLiteral("HKEY_CURRENT_USER\\Software\\QalculateNumLock"), QSettings::NativeFormat);
	mark.setValue(QStringLiteral("LayoutReady"), 1);
}

// Qt's own restoring puts this window one title bar too low, a bit more at every start.
static void restorePlace(QMainWindow *w) {
	QSettings mark(QStringLiteral("HKEY_CURRENT_USER\\Software\\QalculateNumLock"), QSettings::NativeFormat);
	QRect r = mark.value(QStringLiteral("Window")).toRect();
	if(!r.isValid()) return;
	QScreen *screen = QGuiApplication::screenAt(r.center());
	if(!screen) screen = QGuiApplication::primaryScreen();
	// Keep the whole window, title bar included, off the taskbar and on the screen.
	const QRect area = screen->availableGeometry().adjusted(0, w->geometry().top() - w->frameGeometry().top(), 0, 0);
	r.setSize(r.size().boundedTo(area.size()));
	if(r.right() > area.right()) r.moveRight(area.right());
	if(r.bottom() > area.bottom()) r.moveBottom(area.bottom());
	if(r.left() < area.left()) r.moveLeft(area.left());
	if(r.top() < area.top()) r.moveTop(area.top());
	w->setGeometry(r);
}

static void applyLayout(QMainWindow *w) {
	if(layoutApplied || !w->isVisible()) return;
	const bool first = firstLayout;
	if(first) applyFirstLayout(w);
	else restorePlace(w);
	layoutApplied = true;
	if(first) saveLayout(w);
}

}
