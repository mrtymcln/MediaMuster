#include "licence_manager.h"

#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QUrl>
#include <utility>

namespace
{
	QString serviceError(const QString &error)
	{
		if (error.contains("activation limit", Qt::CaseInsensitive))
			return LicenceManager::tr("This licence is already in use. Deactivate it on the other computer, then try again. If you no longer have access to that activation, contact support.");
		if (error.contains("disabled", Qt::CaseInsensitive))
			return LicenceManager::tr("This licence has been disabled. Contact support for help.");
		if (error.contains("expired", Qt::CaseInsensitive))
			return LicenceManager::tr("This licence has expired.");
		if (error.contains("license_key not found", Qt::CaseInsensitive))
			return LicenceManager::tr("I don't recognise that key. Please try again.");
		return LicenceManager::tr("Lemon Squeezy could not complete the request. Check your licence key and try again.");
	}
}

LicenceManager::LicenceManager(LicenceStore store, QNetworkAccessManager &network)
	: m_store(std::move(store)), m_network(network)
{
}

bool LicenceManager::isActivated() const
{
	return !m_store.read().instanceId.isEmpty();
}

bool LicenceManager::eventFilter(QObject *watched, QEvent *event)
{
	// The system Quit menu can bypass a dialog's close button. Finish the
	// bounded request and its local write before letting the application exit.
	if (m_lock && watched == QCoreApplication::instance() && event->type() == QEvent::Quit)
	{
		event->ignore();
		return true;
	}
	return QObject::eventFilter(watched, event);
}

bool LicenceManager::begin()
{
	if (m_lock)
		return false;
	if (!m_store.prepare())
	{
		emit finished(false, tr("MediaMuster cannot save a shared licence on this computer. Check that the shared licence folder is writable."));
		return false;
	}
	auto lock = std::make_unique<QLockFile>(QDir(m_store.directory()).filePath("licence.lock"));
	// Another account may be waiting for a slow network response.
	lock->setStaleLockTime(0);
	if (!lock->tryLock())
	{
		emit finished(false, tr("The shared licence is busy or unavailable. Wait a moment and try again."));
		return false;
	}
	m_lock = std::move(lock);
	QCoreApplication::instance()->installEventFilter(this);
	return true;
}

void LicenceManager::finish(bool success, const QString &message)
{
	QCoreApplication::instance()->removeEventFilter(this);
	m_lock.reset();
	emit finished(success, message);
}

bool LicenceManager::matchesProduct(const QJsonObject &reply, const QString &key) const
{
	return reply.value("meta").toObject().value("product_id").toInt() == m_store.productId() && reply.value("license_key").toObject().value("key").toString().compare(key, Qt::CaseInsensitive) == 0;
}

void LicenceManager::request(const QString &operation, const QString &key, const QByteArray &extra, ReplyHandler handle)
{
	QNetworkRequest req(QUrl(QStringLiteral("https://api.lemonsqueezy.com/v1/licenses/") + operation));
	req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
	req.setRawHeader("Accept", "application/json");
	req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
	req.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
	req.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
	auto *reply = m_network.post(req, "license_key=" + QUrl::toPercentEncoding(key) + extra);
	QTimer::singleShot(20000, reply, [reply]
					   { if (!reply->isFinished()) reply->abort(); });
	connect(reply, &QNetworkReply::finished, this, [reply, handle = std::move(handle), operation]
			{
		reply->deleteLater();
		const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
		const auto json = QJsonDocument::fromJson(reply->read(65536)).object();
		const QString error = json.value("error").toString();
		if (status == 404 && operation == "deactivate"
			&& (error == "instance_id not found." || error == "license_key not found.")) {
			// A previous release may have succeeded before its reply reached us.
			handle(QJsonObject{{"alreadyReleased", true}}, {});
		} else if (status == 429) {
			handle({}, tr("Lemon Squeezy is receiving too many requests. Wait a minute and try again."));
		} else if (status >= 400 && status < 500 && !error.isEmpty()) {
			handle({}, serviceError(error));
		} else if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
			handle({}, operation == "activate"
				? tr("Could not confirm activation. Check your Internet connection and try again. If the key now shows as in use, contact support to release the activation.")
				: tr("Could not complete the check with Lemon Squeezy. Check your Internet connection and try again."));
		} else if (json.isEmpty() || !json.value("error").isNull()) {
			handle({}, error.isEmpty() ? tr("Lemon Squeezy returned an unexpected response. Please try again.") : serviceError(error));
		} else {
			handle(json, {});
		} });
}

void LicenceManager::activate(const QString &input)
{
	const QString key = input.trimmed();
	if (key.isEmpty() || key.size() > 512)
	{
		emit finished(false, tr("Enter the licence key from your purchase email."));
		return;
	}
	if (!begin())
		return;
	if (isActivated())
	{
		finish(true);
		return;
	}
	// Check the product before claiming a seat on a customer's licence.
	request(QStringLiteral("validate"), key, {}, [this, key](const QJsonObject &json, const QString &error)
			{
		const auto licence = json.value("license_key").toObject();
		const auto status = licence.value("status").toString();
		if (!error.isEmpty())
			finish(false, error);
		else if (!matchesProduct(json, key))
			finish(false, tr("This licence key is for a different product. Enter a MediaMuster v1 licence key."));
		else if (!json.value("valid").toBool() || (status != "inactive" && status != "active"))
			finish(false, tr("This licence key is not available for activation."));
		else if (licence.value("activation_limit").toInt() != 1 || !licence.value("expires_at").isNull())
			finish(false, tr("This key is not set up as a perpetual, one-computer licence. Contact support."));
		else
			claim(licence.value("key").toString()); });
}

void LicenceManager::claim(const QString &key)
{
	request(QStringLiteral("activate"), key, "&instance_name=" + QUrl::toPercentEncoding(m_store.instanceName()),
			[this, key](const QJsonObject &json, const QString &error)
			{
				if (!error.isEmpty())
				{
					finish(false, error);
					return;
				}
				const auto instance = json.value("instance").toObject().value("id").toString();
				const auto licence = json.value("license_key").toObject();
				if (!json.value("activated").toBool() || instance.isEmpty() || !matchesProduct(json, key))
				{
					finish(false, tr("Lemon Squeezy did not confirm activation for this computer."));
					return;
				}
				if (licence.value("status").toString() == "active" && licence.value("activation_limit").toInt() == 1 && licence.value("expires_at").isNull() && m_store.save({key, instance}))
				{
					finish(true);
					return;
				}
				// The server allocated a seat. Give it back if the offline record cannot be saved.
				request(QStringLiteral("deactivate"), key, "&instance_id=" + QUrl::toPercentEncoding(instance),
						[this](const QJsonObject &released, const QString &releaseError)
						{
							if (releaseError.isEmpty() && (released.value("deactivated").toBool() || released.value("alreadyReleased").toBool()))
								finish(false, tr("Activation could not be saved. The licence has been released. Check the shared folder permissions and try again."));
							else
								finish(false, tr("Activation could not be saved or released. Contact support to release this computer before trying again."));
						});
			});
}

void LicenceManager::deactivate()
{
	if (!begin())
		return;
	const LicenceReceipt receipt = m_store.read();
	if (receipt.instanceId.isEmpty())
	{
		if (m_store.hasReceiptFile())
			finish(false, tr("The saved activation could not be read."));
		else
			finish(true);
		return;
	}
	request(QStringLiteral("deactivate"), receipt.key, "&instance_id=" + QUrl::toPercentEncoding(receipt.instanceId),
			[this, receipt](const QJsonObject &json, const QString &error)
			{
				if (!error.isEmpty())
					finish(false, error);
				else if (!json.value("alreadyReleased").toBool() && !(json.value("deactivated").toBool() && matchesProduct(json, receipt.key)))
					finish(false, tr("Lemon Squeezy did not confirm that the licence was released."));
				else if (!m_store.clear())
					finish(false, tr("The licence was released online. Check the shared folder permissions, then choose Deactivate licence again to clear this computer."));
				else
					finish(true);
			});
}
