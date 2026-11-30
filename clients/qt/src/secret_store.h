#pragma once

#include <QString>

/// 系统密钥保护。
/// Windows：DPAPI（当前用户），密文只在本机本用户下可解。
/// 其他平台：v35.11.0.5 先保留可编译的占位，后续接 libsecret/Keychain。
class SecretStore
{
public:
    static bool available();
    static QString backend();
    static QString protect(const QString &plain);
    static QString unprotect(const QString &stored);
};
