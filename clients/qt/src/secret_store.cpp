#include "secret_store.h"

#include <QByteArray>
#include <QString>

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#elif defined(Q_OS_LINUX)
#include <QProcess>
#include <QStandardPaths>
#include <QUuid>
#endif

namespace {
constexpr auto kPrefix = "dpapi:";
constexpr auto kEntropy = "HoshinoumiQt/35.11.0.5";
}

bool SecretStore::available()
{
#ifdef Q_OS_WIN
    return true;
#else
#ifdef Q_OS_LINUX
    return !QStandardPaths::findExecutable(QStringLiteral("secret-tool")).isEmpty();
#else
    return false;
#endif
#endif
}

QString SecretStore::backend()
{
#ifdef Q_OS_WIN
    return QStringLiteral("Windows DPAPI");
#else
#ifdef Q_OS_LINUX
    return SecretStore::available() ? QStringLiteral("Linux Secret Service") : QStringLiteral("文件 Base64（未安装 secret-tool）");
#else
    return QStringLiteral("文件 Base64");
#endif
#endif
}

QString SecretStore::protect(const QString &plain)
{
    if (plain.isEmpty())
        return QString();
#ifdef Q_OS_WIN
    QByteArray input = plain.toUtf8();
    QByteArray entropy = QByteArray(kEntropy);
    DATA_BLOB inBlob{static_cast<DWORD>(input.size()), reinterpret_cast<BYTE *>(input.data())};
    DATA_BLOB entropyBlob{static_cast<DWORD>(entropy.size()), reinterpret_cast<BYTE *>(entropy.data())};
    DATA_BLOB outBlob{};
    if (!CryptProtectData(&inBlob, L"Hoshinoumi Qt token", &entropyBlob, nullptr, nullptr,
                          CRYPTPROTECT_UI_FORBIDDEN, &outBlob))
        return QString();
    const QByteArray encrypted(reinterpret_cast<const char *>(outBlob.pbData), static_cast<int>(outBlob.cbData));
    LocalFree(outBlob.pbData);
    return QString::fromLatin1(kPrefix) + QString::fromLatin1(encrypted.toBase64());
#elif defined(Q_OS_LINUX)
    if (!SecretStore::available())
        return QStringLiteral("b64:") + QString::fromLatin1(plain.toUtf8().toBase64());
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QProcess proc;
    proc.start(QStringLiteral("secret-tool"),
               {QStringLiteral("store"), QStringLiteral("--label=Hoshinoumi"),
                QStringLiteral("service"), QStringLiteral("hoshinoumi"),
                QStringLiteral("id"), id});
    if (!proc.waitForStarted(1500))
        return QStringLiteral("b64:") + QString::fromLatin1(plain.toUtf8().toBase64());
    proc.write(plain.toUtf8());
    proc.closeWriteChannel();
    proc.waitForFinished(3000);
    if (proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0)
        return QStringLiteral("keyring:") + id;
    return QStringLiteral("b64:") + QString::fromLatin1(plain.toUtf8().toBase64());
#else
    return QStringLiteral("b64:") + QString::fromLatin1(plain.toUtf8().toBase64());
#endif
}

QString SecretStore::unprotect(const QString &stored)
{
    if (stored.isEmpty())
        return QString();
#ifdef Q_OS_WIN
    if (!stored.startsWith(QLatin1String(kPrefix)))
        return QString();
    const QByteArray encrypted = QByteArray::fromBase64(stored.mid(int(qstrlen(kPrefix))).toLatin1());
    QByteArray entropy = QByteArray(kEntropy);
    DATA_BLOB inBlob{static_cast<DWORD>(encrypted.size()), reinterpret_cast<BYTE *>(const_cast<char *>(encrypted.data()))};
    DATA_BLOB entropyBlob{static_cast<DWORD>(entropy.size()), reinterpret_cast<BYTE *>(entropy.data())};
    DATA_BLOB outBlob{};
    if (!CryptUnprotectData(&inBlob, nullptr, &entropyBlob, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &outBlob))
        return QString();
    const QByteArray plain(reinterpret_cast<const char *>(outBlob.pbData), static_cast<int>(outBlob.cbData));
    LocalFree(outBlob.pbData);
    return QString::fromUtf8(plain);
#elif defined(Q_OS_LINUX)
    if (stored.startsWith(QStringLiteral("keyring:")))
    {
        const QString id = stored.mid(8);
        QProcess proc;
        proc.start(QStringLiteral("secret-tool"),
                   {QStringLiteral("lookup"), QStringLiteral("service"), QStringLiteral("hoshinoumi"),
                    QStringLiteral("id"), id});
        if (proc.waitForFinished(3000) && proc.exitCode() == 0)
            return QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
        return QString();
    }
    if (!stored.startsWith(QStringLiteral("b64:")))
        return stored; // migration path: plaintext old value
    return QString::fromUtf8(QByteArray::fromBase64(stored.mid(4).toLatin1()));
#else
    if (!stored.startsWith(QStringLiteral("b64:")))
        return stored; // migration path: plaintext old value
    return QString::fromUtf8(QByteArray::fromBase64(stored.mid(4).toLatin1()));
#endif
}
