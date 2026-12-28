#include "license.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

class LicenseTests : public QObject
{
    Q_OBJECT

private:
    QByteArray m_privateKey;
    QByteArray m_publicKey;

    electrocad::LicenseClaims sampleClaims() const
    {
        electrocad::LicenseClaims claims;
        claims.licenseId = QStringLiteral("ECAD-TEST-0001");
        claims.customerName = QStringLiteral("Example Engineering");
        claims.edition = QStringLiteral("professional");
        claims.issuedOn = QDate(2026, 1, 1);
        claims.expiresOn = QDate(2027, 1, 1);
        claims.maxDevices = 3;
        claims.features = {QStringLiteral("schematics"), QStringLiteral("pdf-export")};
        return claims;
    }

private slots:
    void initTestCase()
    {
        QString error;
        QVERIFY2(electrocad::License::generateKeyPair(&m_privateKey, &m_publicKey, &error),
                 qPrintable(error));
        QVERIFY(!m_privateKey.isEmpty());
        QVERIFY(!m_publicKey.isEmpty());
    }

    void generatedKeyPairCanSignAndVerify()
    {
        QString error;
        const QByteArray file = electrocad::License::createSignedFile(
            sampleClaims(), m_privateKey, &error);
        QVERIFY2(!file.isEmpty(), qPrintable(error));

        const auto result = electrocad::License::verify(
            file, m_publicKey, QDate(2026, 6, 1));
        QVERIFY2(result.isValid(), qPrintable(result.error));
        QCOMPARE(result.claims.licenseId, QStringLiteral("ECAD-TEST-0001"));
        QCOMPARE(result.claims.customerName, QStringLiteral("Example Engineering"));
        QCOMPARE(result.claims.maxDevices, 3);
        QCOMPARE(result.claims.features.size(), 2);
    }

    void tamperedPayloadIsRejected()
    {
        QString error;
        QByteArray file = electrocad::License::createSignedFile(sampleClaims(), m_privateKey, &error);
        QVERIFY(!file.isEmpty());

        QJsonObject envelope = QJsonDocument::fromJson(file).object();
        QByteArray payload = QByteArray::fromBase64(
            envelope.value(QStringLiteral("payload")).toString().toLatin1());
        payload.replace("Example Engineering", "Attacker Engineering");
        envelope.insert(QStringLiteral("payload"), QString::fromLatin1(payload.toBase64()));
        const QByteArray tampered = QJsonDocument(envelope).toJson(QJsonDocument::Compact);

        const auto result = electrocad::License::verify(tampered, m_publicKey, QDate(2026, 6, 1));
        QCOMPARE(result.status, electrocad::LicenseStatus::Invalid);
    }

    void wrongPublicKeyIsRejected()
    {
        QByteArray otherPrivate;
        QByteArray otherPublic;
        QString error;
        QVERIFY(electrocad::License::generateKeyPair(&otherPrivate, &otherPublic, &error));
        const QByteArray file = electrocad::License::createSignedFile(sampleClaims(), m_privateKey, &error);
        const auto result = electrocad::License::verify(file, otherPublic, QDate(2026, 6, 1));
        QCOMPARE(result.status, electrocad::LicenseStatus::Invalid);
    }

    void expiryAndNotYetValidAreEnforced()
    {
        QString error;
        const QByteArray file = electrocad::License::createSignedFile(sampleClaims(), m_privateKey, &error);
        QVERIFY(!file.isEmpty());

        QCOMPARE(electrocad::License::verify(file, m_publicKey, QDate(2025, 12, 31)).status,
                 electrocad::LicenseStatus::NotYetValid);
        QCOMPARE(electrocad::License::verify(file, m_publicKey, QDate(2027, 1, 2)).status,
                 electrocad::LicenseStatus::Expired);
        QCOMPARE(electrocad::License::verify(file, m_publicKey, QDate(2027, 1, 1)).status,
                 electrocad::LicenseStatus::Valid);
    }

    void encryptedPrivateKeyRequiresCorrectPassphrase()
    {
        const QByteArray passphrase = QByteArrayLiteral("correct horse battery staple");
        QByteArray encryptedPrivate;
        QByteArray publicKey;
        QString error;
        QVERIFY2(electrocad::License::generateKeyPair(
                     &encryptedPrivate, &publicKey, &error, passphrase),
                 qPrintable(error));
        QVERIFY(encryptedPrivate.startsWith(
            QByteArrayLiteral("-----BEGIN ENCRYPTED PRIVATE KEY-----")));
        QVERIFY(electrocad::License::createSignedFile(
                    sampleClaims(), encryptedPrivate, &error).isEmpty());

        const QByteArray signedFile = electrocad::License::createSignedFile(
            sampleClaims(), encryptedPrivate, &error, passphrase);
        QVERIFY2(!signedFile.isEmpty(), qPrintable(error));
        QVERIFY(electrocad::License::verify(
                    signedFile, publicKey, QDate(2026, 6, 1)).isValid());

        QVERIFY(electrocad::License::createSignedFile(
                    sampleClaims(), encryptedPrivate, &error,
                    QByteArrayLiteral("incorrect passphrase")).isEmpty());
    }

    void perpetualLicenseIsAccepted()
    {
        auto claims = sampleClaims();
        claims.expiresOn = {};
        QString error;
        const QByteArray file = electrocad::License::createSignedFile(claims, m_privateKey, &error);
        QVERIFY2(!file.isEmpty(), qPrintable(error));
        QCOMPARE(electrocad::License::verify(file, m_publicKey, QDate(2035, 1, 1)).status,
                 electrocad::LicenseStatus::Valid);
    }

    void invalidClaimsAreRejectedBeforeSigning()
    {
        auto claims = sampleClaims();
        claims.maxDevices = 0;
        QString error;
        QVERIFY(electrocad::License::createSignedFile(claims, m_privateKey, &error).isEmpty());
        QVERIFY(!error.isEmpty());
    }

    void duplicateFeatureClaimsAreRejectedBeforeSigning()
    {
        auto claims = sampleClaims();
        claims.features.append(QStringLiteral("schematics"));
        QString error;
        QVERIFY(electrocad::License::createSignedFile(
                    claims, m_privateKey, &error).isEmpty());
        QVERIFY(error.contains(QStringLiteral("unique")));

        claims.features = {QStringLiteral("schematics"), QStringLiteral("  ")};
        error.clear();
        QVERIFY(electrocad::License::createSignedFile(
                    claims, m_privateKey, &error).isEmpty());
        QVERIFY(error.contains(QStringLiteral("empty")));
    }

    void malformedEnvelopesAreRejected()
    {
        QCOMPARE(electrocad::License::verify(QByteArrayLiteral("{"), m_publicKey).status,
                 electrocad::LicenseStatus::Invalid);
        QCOMPARE(electrocad::License::verify(QByteArrayLiteral("{}"), m_publicKey).status,
                 electrocad::LicenseStatus::Invalid);

        QString error;
        const QByteArray validFile = electrocad::License::createSignedFile(
            sampleClaims(), m_privateKey, &error);
        QVERIFY2(!validFile.isEmpty(), qPrintable(error));

        QJsonObject envelope = QJsonDocument::fromJson(validFile).object();
        envelope.insert(QStringLiteral("version"), 2);
        QCOMPARE(electrocad::License::verify(
                     QJsonDocument(envelope).toJson(QJsonDocument::Compact),
                     m_publicKey).status,
                 electrocad::LicenseStatus::Invalid);

        envelope = QJsonDocument::fromJson(validFile).object();
        envelope.insert(QStringLiteral("signature"), QStringLiteral("not-a-signature"));
        QCOMPARE(electrocad::License::verify(
                     QJsonDocument(envelope).toJson(QJsonDocument::Compact),
                     m_publicKey).status,
                 electrocad::LicenseStatus::Invalid);
    }

    void oversizedLicenseIsRejected()
    {
        const QByteArray oversized(64 * 1024 + 1, 'x');
        const auto result = electrocad::License::verify(oversized, m_publicKey);
        QCOMPARE(result.status, electrocad::LicenseStatus::Invalid);
        QVERIFY(result.error.contains(QStringLiteral("64 KiB")));
    }
};

QTEST_GUILESS_MAIN(LicenseTests)
#include "license_tests.moc"
