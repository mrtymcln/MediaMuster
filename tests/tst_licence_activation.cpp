#include "licensing/licence_manager.h"
#include "ui/dialogs/activation_dialog.h"
#include "ui/licence_startup.h"

#include <QtTest>
#include <QApplication>
#include <QBuffer>
#include <QJsonDocument>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>

namespace
{
	const QString testKey = QStringLiteral("sample+key&test");
	const QString instance = QStringLiteral("sample-instance");

	QJsonObject response(const QString &operation)
	{
		QJsonObject licence{{"key", testKey}, {"status", operation == "activated" ? "active" : "inactive"}, {"activation_limit", 1}, {"expires_at", QJsonValue::Null}};
		return {{operation, true}, {"error", QJsonValue::Null}, {"license_key", licence}, {"meta", QJsonObject{{"product_id", 1368124}}}, {"instance", QJsonObject{{"id", instance}}}};
	}

	class RecordedReply : public QNetworkReply
	{
	public:
		RecordedReply(const QNetworkRequest &req, int status, const QJsonObject &json, QObject *parent)
			: QNetworkReply(parent)
		{
			setRequest(req);
			setUrl(req.url());
			setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
			if (status == 0)
				setError(QNetworkReply::HostNotFoundError, "Offline");
			m_body.setData(QJsonDocument(json).toJson());
			m_body.open(QIODevice::ReadOnly);
			open(QIODevice::ReadOnly);
			QTimer::singleShot(0, this, [this]
							   { setFinished(true); emit finished(); });
		}
		void abort() override {}
		qint64 readData(char *data, qint64 count) override { return m_body.read(data, count); }

	private:
		QBuffer m_body;
	};

	class RecordedNetwork : public QNetworkAccessManager
	{
	public:
		QList<std::pair<int, QJsonObject>> responses;
		QStringList operations;
		QList<QByteArray> bodies;
		bool requestsUseLicenceApi = true;

	protected:
		QNetworkReply *createRequest(Operation op, const QNetworkRequest &request, QIODevice *out) override
		{
			const QString action = request.url().fileName();
			requestsUseLicenceApi &= op == PostOperation && out && request.url() == QUrl("https://api.lemonsqueezy.com/v1/licenses/" + action) && request.rawHeader("Accept") == "application/json" && request.attribute(QNetworkRequest::RedirectPolicyAttribute).toInt() == QNetworkRequest::ManualRedirectPolicy;
			operations << action;
			bodies << (out ? out->readAll() : QByteArray());
			const auto answer = responses.isEmpty() ? std::make_pair(500, QJsonObject()) : responses.takeFirst();
			return new RecordedReply(request, answer.first, answer.second, this);
		}
	};
}

class TestLicenceActivation : public QObject
{
	Q_OBJECT
private slots:
	void welcomeActivateOfflineAndTransfer()
	{
		QTemporaryDir dir;
		QVERIFY(dir.isValid());
		LicenceStore store(dir.filePath("shared"), "computer-one", 1);
		RecordedNetwork net;
		LicenceManager licence(store, net);
		QTimer::singleShot(0, this, []
						   {
			auto *dialog = qobject_cast<ActivationDialog *>(QApplication::activeModalWidget());
			QVERIFY(dialog);
			dialog->reject(); });
		QVERIFY(!ensureLicenceActivated(licence));
		QVERIFY(net.operations.isEmpty());
		QVERIFY(!QFileInfo::exists(store.directory()));

		net.responses = {{200, response("valid")}, {200, response("activated")}};
		QTimer::singleShot(0, this, []
						   {
			auto *dialog = qobject_cast<ActivationDialog *>(QApplication::activeModalWidget());
			QVERIFY(dialog);
			dialog->findChild<QLineEdit *>()->setText("  " + testKey + "  ");
			dialog->findChild<QLineEdit *>()->setFocus();
			QTest::keyClick(dialog->findChild<QLineEdit *>(), Qt::Key_Return);
			dialog->reject(); // Closing during the request must not discard a claimed seat.
			QVERIFY(dialog->isVisible()); });
		QVERIFY(ensureLicenceActivated(licence));
		QVERIFY(net.requestsUseLicenceApi);
		QCOMPARE(net.operations, QStringList({"validate", "activate"}));
		QCOMPARE(net.bodies.front(), "license_key=sample%2Bkey%26test");
		QVERIFY(net.bodies.back().contains("&instance_name="));
#ifdef Q_OS_MACOS
		QVERIFY(QFileInfo(store.directory()).permission(QFile::WriteOther | QFile::ExeOther));
		QVERIFY(QFileInfo(QDir(store.directory()).filePath("activation")).permission(QFile::ReadOther));
#endif

		RecordedNetwork offline;
		LicenceManager nextLogin(store, offline);
		QVERIFY(ensureLicenceActivated(nextLogin));
		QVERIFY(offline.operations.isEmpty());
		QVERIFY(LicenceStore(store.directory(), "computer-two", 1).read().key.isEmpty());
		QVERIFY(LicenceStore(store.directory(), "computer-one", 2).read().key.isEmpty());
		offline.responses = {{0, {}}, {200, response("deactivated")}};
		QSignalSpy done(&nextLogin, &LicenceManager::finished);
		nextLogin.deactivate();
		QTRY_COMPARE(done.count(), 1);
		QVERIFY(!done.takeFirst().at(0).toBool());
		QVERIFY(licence.isActivated());
		nextLogin.deactivate();
		QTRY_COMPARE(done.count(), 1);
		QVERIFY(done.takeFirst().at(0).toBool());
		QVERIFY(!licence.isActivated());
		QCOMPARE(offline.bodies.last(), "license_key=sample%2Bkey%26test&instance_id=sample-instance");
	}

	void refusedKeysNeverUnlock_data()
	{
		QTest::addColumn<QJsonObject>("validation");
		QTest::addColumn<bool>("claim");
		auto wrongProduct = response("valid");
		wrongProduct.insert("meta", QJsonObject{{"product_id", 42}});
		QTest::newRow("other product") << wrongProduct << false;
		auto wrongKey = response("valid");
		wrongKey.insert("license_key", QJsonObject{{"key", "other"}});
		QTest::newRow("other key") << wrongKey << false;
		auto disabled = response("valid");
		disabled.insert("valid", false);
		QTest::newRow("invalid key") << disabled << false;
		auto limited = response("valid");
		auto terms = limited.value("license_key").toObject();
		terms.insert("activation_limit", 2);
		limited.insert("license_key", terms);
		QTest::newRow("different activation terms") << limited << false;
		terms.insert("activation_limit", 1);
		terms.insert("expires_at", "2027-12-31T00:00:00Z");
		limited.insert("license_key", terms);
		QTest::newRow("time-limited key") << limited << false;
		QTest::newRow("malformed response") << QJsonObject{} << false;
		QTest::newRow("activation limit reached") << response("valid") << true;
	}

	void refusedKeysNeverUnlock()
	{
		QFETCH(QJsonObject, validation);
		QFETCH(bool, claim);
		QTemporaryDir dir;
		RecordedNetwork net;
		net.responses = {{200, validation}, {400, {{"error", "This license key has reached the activation limit."}}}};
		LicenceManager licence(LicenceStore(dir.filePath("shared"), "one", 1), net);
		QSignalSpy done(&licence, &LicenceManager::finished);
		licence.activate(testKey);
		QTRY_COMPARE(done.count(), 1);
		QVERIFY(!done.first().at(0).toBool());
		QVERIFY(!done.first().at(1).toString().isEmpty());
		QVERIFY(!licence.isActivated());
		QCOMPARE(net.operations.size(), claim ? 2 : 1);
	}

	void concurrentRequestsAndLocalSaveFailure()
	{
		QTemporaryDir dir;
		LicenceStore store(dir.filePath("shared"), "computer", 1);
		RecordedNetwork net;
		net.responses = {{200, response("valid")}, {200, response("activated")}, {200, response("deactivated")}};
		LicenceManager first(store, net), second(store, net);
		QSignalSpy firstDone(&first, &LicenceManager::finished), secondDone(&second, &LicenceManager::finished);
		first.activate(testKey);
		second.activate(testKey);
		QCOMPARE(secondDone.count(), 1);
		QVERIFY(!secondDone.first().at(0).toBool());
		QVERIFY(QDir(store.directory()).mkdir("activation")); // Prevent committing the offline receipt.
		QTRY_COMPARE(firstDone.count(), 1);
		QVERIFY(!firstDone.first().at(0).toBool());
		QVERIFY(!first.isActivated());
		QCOMPARE(net.operations, QStringList({"validate", "activate", "deactivate"}));
	}

	void retryReleaseAfterLostReply()
	{
		QTemporaryDir dir;
		LicenceStore store(dir.filePath("shared"), "computer", 1);
		QVERIFY(store.prepare());
		QVERIFY(store.save({testKey, instance}));
		RecordedNetwork net;
		net.responses = {{404, {{"error", "instance_id not found."}}}};
		LicenceManager licence(store, net);
		QSignalSpy done(&licence, &LicenceManager::finished);
		licence.deactivate();
		QTRY_COMPARE(done.count(), 1);
		QVERIFY(done.first().at(0).toBool());
		QVERIFY(!licence.isActivated());
	}
};

QTEST_MAIN(TestLicenceActivation)
#include "tst_licence_activation.moc"
