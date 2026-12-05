#pragma once

#include <QDialog>

class QLabel;

class ActivationDialog : public QDialog
{
	Q_OBJECT
public:
	explicit ActivationDialog(QWidget *parent = nullptr);
	void showMessage(const QString &message);
	void setBusy(bool busy);
	void reject() override;

signals:
	void activationRequested(const QString &licenceCode);

private:
	QLabel *m_message;
	bool m_busy = false;
};
