#import <Sparkle/Sparkle.h>

#include "app_updater.h"
#include "ui/main_window.h"

#include <QAction>
#include <QTimer>

@interface MMUpdaterDelegate : NSObject <SPUUpdaterDelegate>
{
@public
	MainWindow *window;
	QAction *checkAction;
	QTimer restartTimer;
	bool lockedForInstall;
}
@end

@implementation MMUpdaterDelegate

- (void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object
						change:(NSDictionary *)change context:(void *)context
{
	SPUUpdater *updater = object;
	if ([keyPath isEqualToString:@"canCheckForUpdates"])
		checkAction->setEnabled(updater.canCheckForUpdates);
	else
		[super observeValueForKeyPath:keyPath ofObject:object change:change context:context];
}

- (BOOL)updater:(SPUUpdater *)updater shouldPostponeRelaunchForUpdate:(SUAppcastItem *)item
	untilInvokingBlock:(void (^)(void))installHandler
{
	if (window->canRestartForUpdate())
		return NO;

	// Modal dialogs and recovery can finish without changing the activity enum.
	// Poll only while Sparkle has an installation waiting for the window.
	QTimer::connect(&restartTimer, &QTimer::timeout, &restartTimer, [self, installHandler] {
		if (self->window->canRestartForUpdate())
		{
			self->restartTimer.stop();
			auto resume = installHandler;
			self->restartTimer.disconnect();
			resume();
		}
	});
	restartTimer.start(250);
	return YES;
}

- (void)updater:(SPUUpdater *)updater willInstallUpdate:(SUAppcastItem *)item
{
	// The helper requests termination asynchronously. Keep new jobs from starting
	// after the restart check has passed.
	if (window->isEnabled())
	{
		window->setEnabled(false);
		lockedForInstall = true;
	}
}

- (void)updater:(SPUUpdater *)updater didFinishUpdateCycleForUpdateCheck:(SPUUpdateCheck)check
		  error:(NSError *)error
{
	restartTimer.stop();
	restartTimer.disconnect();
	if (lockedForInstall)
	{
		window->setEnabled(true);
		lockedForInstall = false;
	}
}
@end

struct AppUpdater::State
{
	MMUpdaterDelegate *delegate;
	SPUStandardUpdaterController *controller;
};

AppUpdater::AppUpdater(MainWindow &window)
	: m_state(std::make_unique<State>())
{
	auto &check = window.checkForUpdatesAction();
	auto *delegate = [[MMUpdaterDelegate alloc] init];
	m_state->delegate = delegate;
	delegate->window = &window;
	delegate->checkAction = &check;

	auto *controller = [[SPUStandardUpdaterController alloc] initWithStartingUpdater:NO
		updaterDelegate:delegate userDriverDelegate:nil];
	m_state->controller = controller;
	[controller.updater addObserver:delegate forKeyPath:@"canCheckForUpdates"
		options:NSKeyValueObservingOptionInitial context:nullptr];
	QObject::connect(&check, &QAction::triggered, &check, [controller] { [controller checkForUpdates:nil]; });
	[controller startUpdater];
}

AppUpdater::~AppUpdater()
{
	auto *delegate = m_state->delegate;
	delegate->restartTimer.stop();
	delegate->restartTimer.disconnect();
	[m_state->controller.updater removeObserver:delegate forKeyPath:@"canCheckForUpdates"];
}
