#include "licensing/licence_manager.h"
#include "support/diagnostics.h"
#include "ui/licence_startup.h"
#include "ui/main_window.h"
#include "updates/app_updater.h"
#include "version.h"
#include <QApplication>
#include <QAction>
#include <QFileSystemWatcher>
#include <QIcon>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QStyleFactory>
#include <QTimer>

namespace
{
	int runActivated(QApplication &app, LicenceManager &licence)
	{
		MainWindow window;
		QFileSystemWatcher watcher({licence.directory()});
		QTimer checkSharedLicence;
		checkSharedLicence.setSingleShot(true);
		// Another login on this computer can release the seat. Let any ongoing
		// media operation finish before closing. These checks only read local data.
		auto scheduleCheck = [&]
		{ checkSharedLicence.start(100); };
		QObject::connect(&watcher, &QFileSystemWatcher::directoryChanged, &window, scheduleCheck);
		QObject::connect(&app, &QGuiApplication::applicationStateChanged, &window, [&](Qt::ApplicationState state)
						 {
		if (state == Qt::ApplicationActive)
			scheduleCheck(); });
		QObject::connect(&checkSharedLicence, &QTimer::timeout, &window, [&]
						 {
		if (!window.isEnabled() || licence.isActivated())
			return;
		if (!window.canRestartForUpdate()) {
			checkSharedLicence.start(500);
			return;
		}
		window.setEnabled(false);
		QMessageBox::information(&window, QObject::tr("Licence required"),
			QObject::tr("This computer no longer has an active licence. Open MediaMuster again to activate it."));
		app.quit(); });
		QObject::connect(&window.deactivateLicenceAction(), &QAction::triggered, &window, [&]
						 {
		if (!window.canRestartForUpdate()) {
			QMessageBox::information(&window, QObject::tr("Deactivate licence"),
				QObject::tr("Finish the current operation and close any open dialogs before deactivating."));
			return;
		}
		QMessageBox prompt(QMessageBox::Question, QObject::tr("Deactivate licence"),
			QObject::tr("Deactivate MediaMuster for everyone on this computer? MediaMuster will close and you can then activate the licence on another computer."),
			QMessageBox::Cancel, &window);
		auto *release = prompt.addButton(QObject::tr("Deactivate licence"), QMessageBox::DestructiveRole);
		prompt.setDefaultButton(QMessageBox::Cancel);
		prompt.exec();
		if (prompt.clickedButton() == release) {
			window.setEnabled(false);
			QApplication::setOverrideCursor(Qt::WaitCursor);
			licence.deactivate();
		} });
		QObject::connect(&licence, &LicenceManager::finished, &window, [&](bool success, const QString &message)
						 {
		QApplication::restoreOverrideCursor();
		if (success) {
			app.quit();
		} else {
			window.setEnabled(true);
			QMessageBox::warning(&window, QObject::tr("Deactivate licence"), message);
			scheduleCheck();
		} });
		window.show();
		AppUpdater updater(window);
		scheduleCheck();
		return app.exec();
	}
}

int main(int argc, char *argv[])
{
	QApplication app(argc, argv);

	qRegisterMetaType<QtMsgType>();

	app.setApplicationName(APP_NAME);
	app.setApplicationVersion(APP_VERSION);
	app.setOrganizationName("Martin McLean");
	app.setOrganizationDomain("com.McLean.MediaMuster");
	app.setWindowIcon(QIcon(":/res/mediamuster.png"));

	Diagnostics::install();

#ifdef Q_OS_MAC
	app.setStyle(QStyleFactory::create("macos"));
#elif defined(Q_OS_WIN)
	app.setStyle(QStyleFactory::create("windows"));
#endif

	QNetworkAccessManager network;
	LicenceManager licence(LicenceStore::forThisComputer(), network);
	return ensureLicenceActivated(licence) ? runActivated(app, licence) : 0;
}
