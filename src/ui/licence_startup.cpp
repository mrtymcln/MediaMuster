#include "licence_startup.h"
#include "dialogs/activation_dialog.h"
#include "licensing/licence_manager.h"

bool ensureLicenceActivated(LicenceManager &licence)
{
	if (licence.isActivated())
		return true;
	ActivationDialog dialog;
	QObject::connect(&dialog, &ActivationDialog::activationRequested, &dialog, [&](const QString &key)
					 {
		dialog.showMessage(QObject::tr("Checking your licence…"));
		dialog.setBusy(true);
		licence.activate(key); });
	QObject::connect(&licence, &LicenceManager::finished, &dialog, [&](bool success, const QString &message)
					 {
		dialog.setBusy(false);
		if (success)
			dialog.accept();
		else
			dialog.showMessage(message); });
	return dialog.exec() == QDialog::Accepted && licence.isActivated();
}
