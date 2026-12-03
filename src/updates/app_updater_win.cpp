#include "app_updater.h"
#include "ui/main_window.h"

#include <QAction>
#include <QMenu>
#include <winsparkle.h>

AppUpdater::AppUpdater(MainWindow &window)
{
	auto &check = window.checkForUpdatesAction();
	auto &automatic = window.automaticUpdateChecksAction();
	// The EXE resources supply the feed URL and VERSIONINFO product details.
	// The portable distribution uses appcast web links. It never runs an installer.
	win_sparkle_set_can_shutdown_callback([]() -> int
										  { return 0; });
	win_sparkle_init();

	QObject::connect(&check, &QAction::triggered, &window, []
					 { win_sparkle_check_update_with_ui(); });
	auto refreshPreference = [&automatic]
	{
		automatic.setChecked(win_sparkle_get_automatic_check_for_updates() != 0);
	};
	refreshPreference();
	// WinSparkle can change its setting in its own permission dialog.
	for (auto *object : automatic.associatedObjects())
		if (auto *menu = qobject_cast<QMenu *>(object))
			QObject::connect(menu, &QMenu::aboutToShow, &automatic, refreshPreference);
	QObject::connect(&automatic, &QAction::triggered, &window, [](bool enabled)
					 { win_sparkle_set_automatic_check_for_updates(enabled); });
}

AppUpdater::~AppUpdater()
{
	win_sparkle_cleanup();
}
