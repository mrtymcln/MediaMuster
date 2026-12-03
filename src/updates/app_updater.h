#pragma once

#include <QtGlobal>
#include <memory>

class MainWindow;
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
