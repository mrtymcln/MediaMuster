#pragma once

#include "licence_store.h"
#include <QJsonObject>
#include <QLockFile>
#include <QObject>
#include <functional>
#include <memory>

class QNetworkAccessManager;

class LicenceManager : public QObject
{
	Q_OBJECT
public:
	LicenceManager(LicenceStore store, QNetworkAccessManager &network);
	bool isActivated() const;
	const QString &directory() const { return m_store.directory(); }
	void activate(const QString &key);
	void deactivate();

signals:
	void finished(bool success, const QString &message);

private:
	bool eventFilter(QObject *watched, QEvent *event) override;
	bool begin();
	void finish(bool success, const QString &message = {});
	using ReplyHandler = std::function<void(const QJsonObject &, const QString &)>;
	void request(const QString &operation, const QString &key, const QByteArray &extra, ReplyHandler handle);
	void claim(const QString &key);
	bool matchesProduct(const QJsonObject &reply, const QString &key) const;

	LicenceStore m_store;
	QNetworkAccessManager &m_network;
	std::unique_ptr<QLockFile> m_lock;
};
