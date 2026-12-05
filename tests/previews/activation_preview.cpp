#include "ui/dialogs/activation_dialog.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
	QApplication app(argc, argv);
	app.setApplicationName(QStringLiteral("MediaMuster Activation Preview"));
	app.setWindowIcon(QIcon(QStringLiteral(":/res/mediamuster.png")));
#ifdef Q_OS_MAC
	app.setStyle(QStringLiteral("macos"));
#elif defined(Q_OS_WIN)
	app.setStyle(QStringLiteral("windows"));
#endif

	ActivationDialog dialog;
	dialog.setWindowTitle(app.applicationName());
	QObject::connect(&dialog, &ActivationDialog::activationRequested, &dialog, [&dialog]
					 { dialog.showMessage(ActivationDialog::tr("Preview only. Your sample code stayed on this computer.")); });
	dialog.exec();
	return 0;
}
