#pragma once

#include <QDate>
#include <QByteArray>
#include <QString>
#include <QStringList>

namespace electrocad {

struct LicenseClaims
{
    QString licenseId;
    QString customerName;
    QString edition;
    QDate issuedOn;
    QDate expiresOn; // Invalid date means perpetual.
    int maxDevices = 1;
    QStringList features;
};

enum class LicenseStatus
{
    Valid,
    Expired,
    NotYetValid,
    Invalid
};

struct LicenseVerification
{
    LicenseStatus status = LicenseStatus::Invalid;
    LicenseClaims claims;
    QString error;

    bool isValid() const { return status == LicenseStatus::Valid; }
};

class License
{
public:
    // Generates an Ed25519 key pair in PEM format. The private key must remain
    // in the operator's secure storage and must never ship with the client.
    static bool generateKeyPair(QByteArray *privateKeyPem,
                                QByteArray *publicKeyPem,
                                QString *error = nullptr,
                                const QByteArray &privateKeyPassphrase = {});

    // Creates a signed, versioned license envelope. The payload is canonical
    // compact JSON and the signature covers its exact bytes.
    static QByteArray createSignedFile(const LicenseClaims &claims,
                                       const QByteArray &privateKeyPem,
                                       QString *error = nullptr,
                                       const QByteArray &privateKeyPassphrase = {});

    // Verifies the envelope signature and claims. Signature verification is
    // always performed before any claim is trusted.
    static LicenseVerification verify(const QByteArray &licenseFile,
                                      const QByteArray &publicKeyPem,
                                      const QDate &today = QDate::currentDate());
};

} // namespace electrocad
