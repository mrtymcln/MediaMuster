#include "licence_store.h"
#include "version.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageAuthenticationCode>
#include <QSysInfo>
#include <QTemporaryFile>
#include <QUuid>
#include <QScopeGuard>
#include <utility>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dpapi.h>
#include <sddl.h>
#include <shlobj.h>
#else
#include <CommonCrypto/CommonCryptor.h>
#include <Security/SecRandom.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#endif

namespace
{
	constexpr int maxReceiptSize = 16384;

#ifdef Q_OS_WIN
	QByteArray protect(QByteArray data, QByteArray scope, bool encrypt)
	{
		DATA_BLOB input{DWORD(data.size()), reinterpret_cast<BYTE *>(data.data())};
		DATA_BLOB entropy{DWORD(scope.size()), reinterpret_cast<BYTE *>(scope.data())};
		DATA_BLOB output{};
		const BOOL ok = encrypt
							? CryptProtectData(&input, nullptr, &entropy, nullptr, nullptr,
											   CRYPTPROTECT_LOCAL_MACHINE | CRYPTPROTECT_UI_FORBIDDEN, &output)
							: CryptUnprotectData(&input, nullptr, &entropy, nullptr, nullptr,
												 CRYPTPROTECT_UI_FORBIDDEN, &output);
		if (!ok)
			return {};
		QByteArray result(reinterpret_cast<const char *>(output.pbData), output.cbData);
		LocalFree(output.pbData);
		return result;
	}

	bool prepareDirectory(const QString &directory)
	{
		const std::wstring path = QDir::toNativeSeparators(directory).toStdWString();
		DWORD attributes = GetFileAttributesW(path.c_str());
		if (attributes == INVALID_FILE_ATTRIBUTES)
		{
			// ZIP installs have no installer to provision ProgramData. Grant local
			// authenticated users Modify on this directory and its children at creation.
			PSECURITY_DESCRIPTOR descriptor = nullptr;
			if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
					L"D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;0x1301bf;;;AU)",
					SDDL_REVISION_1, &descriptor, nullptr))
				return false;
			SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), descriptor, FALSE};
			CreateDirectoryW(path.c_str(), &security);
			LocalFree(descriptor);
			attributes = GetFileAttributesW(path.c_str());
		}
		return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) && !(attributes & FILE_ATTRIBUTE_REPARSE_POINT);
	}
#else
	// A Mac login keychain is per user. Bind the shared offline record to the Mac.
	// All users on this Mac are trusted to use and release the licence.
	QByteArray protect(QByteArray data, const QByteArray &scope, bool encrypt)
	{
		const auto mac = [](const QByteArray &bytes, const QByteArray &key)
		{
			return QMessageAuthenticationCode::hash(bytes, key, QCryptographicHash::Sha256);
		};
		const QByteArray encryptionKey = mac("encryption", scope);
		const QByteArray authKey = mac("authentication", scope);
		QByteArray iv(kCCBlockSizeAES128, '\0');
		if (encrypt)
		{
			if (SecRandomCopyBytes(kSecRandomDefault, size_t(iv.size()), iv.data()) != errSecSuccess)
				return {};
		}
		else
		{
			constexpr int tagSize = 32;
			if (data.size() <= iv.size() + tagSize || mac(data.mid(tagSize), authKey) != data.left(tagSize))
				return {};
			data.remove(0, tagSize);
			iv = data.left(iv.size());
			data.remove(0, iv.size());
		}
		QByteArray out(data.size() + kCCBlockSizeAES128, Qt::Uninitialized);
		size_t length = 0;
		if (CCCrypt(encrypt ? kCCEncrypt : kCCDecrypt, kCCAlgorithmAES, kCCOptionPKCS7Padding,
					encryptionKey.constData(), size_t(encryptionKey.size()), iv.constData(),
					data.constData(), size_t(data.size()), out.data(), size_t(out.size()), &length) != kCCSuccess)
			return {};
		out.resize(qsizetype(length));
		if (!encrypt)
			return out;
		out.prepend(iv);
		return mac(out, authKey) + out;
	}

	bool prepareDirectory(const QString &directory)
	{
		const QByteArray path = QFile::encodeName(directory);
		if (::mkdir(path.constData(), 0777) == 0)
			return ::chmod(path.constData(), 0777) == 0;
		struct stat st{};
		return ::lstat(path.constData(), &st) == 0 && S_ISDIR(st.st_mode);
	}
#endif
}

LicenceStore LicenceStore::forThisComputer()
{
	QString base;
#ifdef Q_OS_WIN
	PWSTR path = nullptr;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_ProgramData, 0, nullptr, &path)))
	{
		base = QString::fromWCharArray(path);
		CoTaskMemFree(path);
	}
#else
	base = QStringLiteral("/Users/Shared");
#endif
	const QString directory = base.isEmpty() ? QString() : QDir(base).filePath(QStringLiteral("MediaMuster-Licence-v%1").arg(APP_VERSION_MAJOR));
	return LicenceStore(directory, QSysInfo::machineUniqueId(), APP_VERSION_MAJOR);
}

LicenceStore::LicenceStore(QString directory, QByteArray machineId, int major)
	: m_directory(std::move(directory)), m_machineId(std::move(machineId)), m_major(major)
{
	if (!m_machineId.isEmpty())
		m_machineId = QCryptographicHash::hash("com.McLean.MediaMuster/licence/" +
												   QByteArray::number(major) + '/' + m_machineId,
											   QCryptographicHash::Sha256);
}

int LicenceStore::productId() const
{
	// A new paid major version must have its own Lemon Squeezy product.
	return m_major == 1 ? 1368124 : 0;
}

QString LicenceStore::instanceName() const
{
	return QStringLiteral("MediaMuster v%1 (%2)").arg(m_major).arg(QString::fromLatin1(QCryptographicHash::hash(m_machineId, QCryptographicHash::Sha256).toHex().left(12)));
}

bool LicenceStore::prepare() const
{
	if (!productId() || m_machineId.isEmpty() || m_directory.isEmpty() || !prepareDirectory(m_directory))
		return false;
	QTemporaryFile probe(QDir(m_directory).filePath(QStringLiteral(".check-XXXXXX")));
	return probe.open();
}

QString LicenceStore::receiptPath() const
{
	return QDir(m_directory).filePath(QStringLiteral("activation"));
}

bool LicenceStore::hasReceiptFile() const
{
	return !m_directory.isEmpty() && QFileInfo::exists(receiptPath());
}

LicenceReceipt LicenceStore::read() const
{
	if (!productId() || m_machineId.isEmpty() || m_directory.isEmpty() || QFileInfo(m_directory).isSymLink())
		return {};
	QFile file(receiptPath());
	QFileInfo info(file);
	if (!info.isFile() || info.isSymLink() || !file.open(QIODevice::ReadOnly))
		return {};
	const QByteArray bytes = file.read(maxReceiptSize + 1);
	if (bytes.isEmpty() || bytes.size() > maxReceiptSize)
		return {};
	const auto receipt = QJsonDocument::fromJson(protect(bytes, m_machineId, false)).object();
	if (receipt.value("product").toInt() != productId() || receipt.value("key").toString().isEmpty() || receipt.value("instance").toString().isEmpty())
		return {};
	return {receipt.value("key").toString(), receipt.value("instance").toString()};
}

bool LicenceStore::save(const LicenceReceipt &receipt) const
{
	if (receipt.key.isEmpty() || receipt.instanceId.isEmpty() || m_machineId.isEmpty() || !productId())
		return false;
	const QJsonObject json{{"product", productId()}, {"key", receipt.key}, {"instance", receipt.instanceId}};
	const QByteArray bytes = protect(QJsonDocument(json).toJson(QJsonDocument::Compact), m_machineId, true);
	QFile temp(QDir(m_directory).filePath(QStringLiteral(".activation-") + QUuid::createUuid().toString(QUuid::WithoutBraces)));
	if (bytes.isEmpty() || bytes.size() > maxReceiptSize || !temp.open(QIODevice::WriteOnly | QIODevice::NewOnly))
		return false;
	const auto cleanup = qScopeGuard([&temp]
									 { temp.remove(); });
	if (temp.write(bytes) != bytes.size() || !temp.flush())
		return false;
#ifndef Q_OS_WIN
	if (!temp.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther) || ::fsync(temp.handle()) != 0)
		return false;
#endif
	temp.close();
	// Replace the directory entry atomically without following a destination symlink.
#ifdef Q_OS_WIN
	return MoveFileExW(QDir::toNativeSeparators(temp.fileName()).toStdWString().c_str(),
					   QDir::toNativeSeparators(receiptPath()).toStdWString().c_str(),
					   MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
	return ::rename(QFile::encodeName(temp.fileName()).constData(), QFile::encodeName(receiptPath()).constData()) == 0;
#endif
}

bool LicenceStore::clear() const
{
	return QFile::remove(receiptPath()) || !hasReceiptFile();
}
