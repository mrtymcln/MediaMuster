#pragma once

#include <QtGlobal>
#include <memory>

class MainWindow;

// Construct after showing the main window, which owns the update actions.
class AppUpdater
{
public:
	explicit AppUpdater(MainWindow &window);
	~AppUpdater();

private:
	Q_DISABLE_COPY_MOVE(AppUpdater)
#ifdef Q_OS_MACOS
	struct State;
	std::unique_ptr<State> m_state;
#endif
};
