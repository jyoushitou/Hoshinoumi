#include "secret_store.h"

#include <QByteArray>
#include <QString>

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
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
    return false;
#endif
}

QString SecretStore::backend()
{
#ifdef Q_OS_WIN
    return QStringLiteral("Windows DPAPI");
#else
    return QStringLiteral("文件 Base64（Linux 密钥环待接）");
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
#else
    if (!stored.startsWith(QStringLiteral("b64:")))
        return stored; // migration path: plaintext old value
    return QString::fromUtf8(QByteArray::fromBase64(stored.mid(4).toLatin1()));
#endif
}
