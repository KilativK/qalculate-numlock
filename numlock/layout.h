// Window layout: compact with the keypad on the first start, afterwards whatever the user left.
#pragma once
#include <QDockWidget>
#include <QMainWindow>
#include <QScreen>
#include <QSettings>
#include <QSplitter>
#include <QWindow>
#include "keypadwidget.h"

namespace numlock {

static bool firstLayout = false;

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
	// Until the first layout is applied there is nothing worth remembering.
	if(firstLayout) return;
	settings->window_state = w->saveState();
	settings->window_geometry = w->saveGeometry();
	if(QSplitter *s = w->centralWidget()->findChild<QSplitter*>()) settings->splitter_state = s->saveState();
	if(QDockWidget *bases = w->findChild<QDockWidget*>(QStringLiteral("number-bases-dock"))) settings->show_bases = !bases->isHidden();
	settings->savePreferences(settings->save_mode_on_exit);
}

// After the window is on screen for the first time: small, in the corner above the taskbar.
static void applyFirstLayout(QMainWindow *w) {
	if(!firstLayout || !w->isVisible()) return;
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
	saveLayout(w);
}

}
