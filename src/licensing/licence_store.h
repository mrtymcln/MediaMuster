#pragma once

#include <QByteArray>
#include <QString>

struct LicenceReceipt
{
	QString key;
	QString instanceId;
};

// Shared by all local accounts. Only an explicit licensing action writes here.
class LicenceStore
{
public:
	static LicenceStore forThisComputer();
	LicenceStore(QString directory, QByteArray machineId, int major);

	const QString &directory() const { return m_directory; }
	int productId() const;
	bool prepare() const;
	QString instanceName() const;
	LicenceReceipt read() const;
	bool save(const LicenceReceipt &receipt) const;
	bool clear() const;
	bool hasReceiptFile() const;

private:
	QString receiptPath() const;
	QString m_directory;
	QByteArray m_machineId;
	int m_major;
};
