#include "license.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>

#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/pkcs12.h>

#include <cstring>
#include <memory>

namespace electrocad {
namespace {

using PKeyPtr = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using BioPtr = std::unique_ptr<BIO, decltype(&BIO_free)>;

void setError(QString *target, const QString &message)
{
    if (target)
        *target = message;
}

QJsonObject claimsToJson(const LicenseClaims &claims)
{
    QJsonArray features;
    QStringList sortedFeatures = claims.features;
    sortedFeatures.removeDuplicates();
    sortedFeatures.sort(Qt::CaseSensitive);
    for (const QString &feature : sortedFeatures)
        features.append(feature);

    QJsonObject object;
    object.insert(QStringLiteral("customer"), claims.customerName);
    object.insert(QStringLiteral("edition"), claims.edition);
    object.insert(QStringLiteral("expiresOn"),
                  claims.expiresOn.isValid()
                      ? claims.expiresOn.toString(Qt::ISODate)
                      : QStringLiteral("never"));
    object.insert(QStringLiteral("features"), features);
    object.insert(QStringLiteral("issuedOn"), claims.issuedOn.toString(Qt::ISODate));
    object.insert(QStringLiteral("licenseId"), claims.licenseId);
    object.insert(QStringLiteral("maxDevices"), claims.maxDevices);
    return object;
}

bool claimsAreSane(const LicenseClaims &claims, QString *error)
{
    if (claims.licenseId.trimmed().isEmpty()
        || claims.customerName.trimmed().isEmpty()
        || claims.edition.trimmed().isEmpty()) {
        setError(error, QStringLiteral("License ID, customer and edition are required."));
        return false;
    }
    if (!claims.issuedOn.isValid()) {
        setError(error, QStringLiteral("A valid issue date is required."));
        return false;
    }
    if (claims.expiresOn.isValid() && claims.expiresOn < claims.issuedOn) {
        setError(error, QStringLiteral("The expiry date cannot precede the issue date."));
        return false;
    }
    if (claims.maxDevices < 1 || claims.maxDevices > 1000) {
        setError(error, QStringLiteral("The device limit must be between 1 and 1000."));
        return false;
    }
    QSet<QString> uniqueFeatures;
    for (const QString &feature : claims.features) {
        if (feature.trimmed().isEmpty()) {
            setError(error, QStringLiteral("Feature identifiers cannot be empty."));
            return false;
        }
        if (uniqueFeatures.contains(feature)) {
            setError(error, QStringLiteral("Feature identifiers must be unique."));
            return false;
        }
        uniqueFeatures.insert(feature);
    }
    return true;
}

int privateKeyPasswordCallback(char *buffer, int bufferSize, int /*writing*/, void *userData)
{
    const auto *passphrase = static_cast<const QByteArray *>(userData);
    if (!passphrase || passphrase->isEmpty() || bufferSize <= 0
        || passphrase->size() > bufferSize) {
        return 0;
    }

    std::memcpy(buffer, passphrase->constData(),
                static_cast<size_t>(passphrase->size()));
    return static_cast<int>(passphrase->size());
}

PKeyPtr readPrivateKey(const QByteArray &pem, const QByteArray &passphrase)
{
    BioPtr bio(BIO_new_mem_buf(pem.constData(), pem.size()), BIO_free);
    if (!bio)
        return PKeyPtr(nullptr, EVP_PKEY_free);

    // Always use a non-interactive callback. An absent or incorrect passphrase
    // must fail closed instead of invoking OpenSSL's terminal password prompt.
    return PKeyPtr(PEM_read_bio_PrivateKey(
                       bio.get(), nullptr, privateKeyPasswordCallback,
                       const_cast<QByteArray *>(&passphrase)),
                   EVP_PKEY_free);
}

PKeyPtr readPublicKey(const QByteArray &pem)
{
    BioPtr bio(BIO_new_mem_buf(pem.constData(), pem.size()), BIO_free);
    if (!bio)
        return PKeyPtr(nullptr, EVP_PKEY_free);
    return PKeyPtr(PEM_read_bio_PUBKEY(bio.get(), nullptr, nullptr, nullptr),
                   EVP_PKEY_free);
}

bool signPayload(const QByteArray &payload,
                 EVP_PKEY *key,
                 QByteArray *signature,
                 QString *error)
{
    if (!key || EVP_PKEY_base_id(key) != EVP_PKEY_ED25519) {
        setError(error, QStringLiteral("The signing key is not an Ed25519 private key."));
        return false;
    }

    EVP_MD_CTX *context = EVP_MD_CTX_new();
    if (!context) {
        setError(error, QStringLiteral("Unable to allocate the signature context."));
        return false;
    }

    size_t signatureLength = 0;
    const bool initialized = EVP_DigestSignInit(context, nullptr, nullptr, nullptr, key) == 1;
    const bool sized = initialized
        && EVP_DigestSign(context, nullptr, &signatureLength,
                          reinterpret_cast<const unsigned char *>(payload.constData()),
                          static_cast<size_t>(payload.size())) == 1;
    if (!sized) {
        EVP_MD_CTX_free(context);
        setError(error, QStringLiteral("Unable to initialize Ed25519 signing."));
        return false;
    }

    QByteArray result(static_cast<qsizetype>(signatureLength), Qt::Uninitialized);
    const bool signedOk = EVP_DigestSign(
        context,
        reinterpret_cast<unsigned char *>(result.data()),
        &signatureLength,
        reinterpret_cast<const unsigned char *>(payload.constData()),
        static_cast<size_t>(payload.size())) == 1;
    EVP_MD_CTX_free(context);

    if (!signedOk) {
        setError(error, QStringLiteral("Ed25519 signing failed."));
        return false;
    }
    result.resize(static_cast<qsizetype>(signatureLength));
    *signature = result;
    return true;
}

bool verifySignature(const QByteArray &payload,
                     const QByteArray &signature,
                     EVP_PKEY *key)
{
    if (!key || EVP_PKEY_base_id(key) != EVP_PKEY_ED25519)
        return false;

    EVP_MD_CTX *context = EVP_MD_CTX_new();
    if (!context)
        return false;
    const bool initialized = EVP_DigestVerifyInit(context, nullptr, nullptr, nullptr, key) == 1;
    const bool verified = initialized
        && EVP_DigestVerify(
            context,
            reinterpret_cast<const unsigned char *>(signature.constData()),
            static_cast<size_t>(signature.size()),
            reinterpret_cast<const unsigned char *>(payload.constData()),
            static_cast<size_t>(payload.size())) == 1;
    EVP_MD_CTX_free(context);
    return verified;
}

} // namespace

bool License::generateKeyPair(QByteArray *privateKeyPem,
                              QByteArray *publicKeyPem,
                              QString *error,
                              const QByteArray &privateKeyPassphrase)
{
    if (!privateKeyPem || !publicKeyPem) {
        setError(error, QStringLiteral("Both key output buffers are required."));
        return false;
    }

    EVP_PKEY_CTX *context = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, nullptr);
    if (!context) {
        setError(error, QStringLiteral("Unable to create the Ed25519 key context."));
        return false;
    }

    EVP_PKEY *rawKey = nullptr;
    const bool generated = EVP_PKEY_keygen_init(context) == 1
        && EVP_PKEY_keygen(context, &rawKey) == 1;
    EVP_PKEY_CTX_free(context);
    PKeyPtr key(rawKey, EVP_PKEY_free);
    if (!generated || !key) {
        setError(error, QStringLiteral("Ed25519 key generation failed."));
        return false;
    }

    BioPtr privateBio(BIO_new(BIO_s_mem()), BIO_free);
    BioPtr publicBio(BIO_new(BIO_s_mem()), BIO_free);
    if (!privateBio || !publicBio) {
        setError(error, QStringLiteral("Unable to allocate PEM output buffers."));
        return false;
    }

    // Use encrypted PKCS#8 (PBKDF2 + AES-256-CBC) for generated
    // signing keys. Set the PBKDF2 work factor explicitly rather than relying
    // on OpenSSL's low default iteration count for PEM convenience writers.
    // The unencrypted path is retained only for internal test fixtures.
    constexpr int kPrivateKeyPbkdf2Iterations = 600000;
    int privateKeyWritten = 0;
    if (privateKeyPassphrase.isEmpty()) {
        privateKeyWritten = PEM_write_bio_PKCS8PrivateKey(
            privateBio.get(), key.get(), nullptr, nullptr, 0, nullptr, nullptr);
    } else {
        using P8InfoPtr = std::unique_ptr<PKCS8_PRIV_KEY_INFO, decltype(&PKCS8_PRIV_KEY_INFO_free)>;
        using X509SigPtr = std::unique_ptr<X509_SIG, decltype(&X509_SIG_free)>;
        P8InfoPtr privateKeyInfo(EVP_PKEY2PKCS8(key.get()), PKCS8_PRIV_KEY_INFO_free);
        if (!privateKeyInfo) {
            setError(error, QStringLiteral("Unable to convert the Ed25519 key to PKCS#8."));
            return false;
        }
        X509SigPtr encryptedKey(
            PKCS8_encrypt(-1, EVP_aes_256_cbc(),
                          privateKeyPassphrase.constData(), privateKeyPassphrase.size(),
                          nullptr, 0, kPrivateKeyPbkdf2Iterations, privateKeyInfo.get()),
            X509_SIG_free);
        if (!encryptedKey) {
            setError(error, QStringLiteral("Unable to encrypt the PKCS#8 private key."));
            return false;
        }
        privateKeyWritten = PEM_write_bio_PKCS8(privateBio.get(), encryptedKey.get());
    }
    if (privateKeyWritten != 1
        || PEM_write_bio_PUBKEY(publicBio.get(), key.get()) != 1) {
        setError(error, QStringLiteral("Unable to encode the generated key pair as PEM."));
        return false;
    }

    char *privateData = nullptr;
    char *publicData = nullptr;
    const long privateLength = BIO_get_mem_data(privateBio.get(), &privateData);
    const long publicLength = BIO_get_mem_data(publicBio.get(), &publicData);
    if (privateLength <= 0 || publicLength <= 0) {
        setError(error, QStringLiteral("Generated key material is empty."));
        return false;
    }

    *privateKeyPem = QByteArray(privateData, static_cast<qsizetype>(privateLength));
    *publicKeyPem = QByteArray(publicData, static_cast<qsizetype>(publicLength));
    return true;
}

QByteArray License::createSignedFile(const LicenseClaims &claims,
                                     const QByteArray &privateKeyPem,
                                     QString *error,
                                     const QByteArray &privateKeyPassphrase)
{
    if (!claimsAreSane(claims, error))
        return {};

    PKeyPtr key = readPrivateKey(privateKeyPem, privateKeyPassphrase);
    if (!key || EVP_PKEY_base_id(key.get()) != EVP_PKEY_ED25519) {
        setError(error, QStringLiteral("Unable to read an Ed25519 private key."));
        return {};
    }

    const QByteArray payload = QJsonDocument(claimsToJson(claims))
                                   .toJson(QJsonDocument::Compact);
    QByteArray signature;
    if (!signPayload(payload, key.get(), &signature, error))
        return {};

    QJsonObject envelope;
    envelope.insert(QStringLiteral("format"), QStringLiteral("electrocad-license"));
    envelope.insert(QStringLiteral("payload"), QString::fromLatin1(payload.toBase64()));
    envelope.insert(QStringLiteral("signature"), QString::fromLatin1(signature.toBase64()));
    envelope.insert(QStringLiteral("version"), 1);
    return QJsonDocument(envelope).toJson(QJsonDocument::Indented);
}

LicenseVerification License::verify(const QByteArray &licenseFile,
                                    const QByteArray &publicKeyPem,
                                    const QDate &today)
{
    LicenseVerification result;
    if (licenseFile.isEmpty() || licenseFile.size() > 64 * 1024) {
        result.error = QStringLiteral("License file is empty or exceeds 64 KiB.");
        return result;
    }

    QJsonParseError parseError;
    const QJsonDocument envelopeDocument =
        QJsonDocument::fromJson(licenseFile, &parseError);
    if (parseError.error != QJsonParseError::NoError || !envelopeDocument.isObject()) {
        result.error = QStringLiteral("License envelope is not valid JSON.");
        return result;
    }

    const QJsonObject envelope = envelopeDocument.object();
    if (envelope.value(QStringLiteral("format")).toString()
            != QStringLiteral("electrocad-license")
        || envelope.value(QStringLiteral("version")).toInt(-1) != 1) {
        result.error = QStringLiteral("Unsupported license format or version.");
        return result;
    }

    const QByteArray payload = QByteArray::fromBase64(
        envelope.value(QStringLiteral("payload")).toString().toLatin1());
    const QByteArray signature = QByteArray::fromBase64(
        envelope.value(QStringLiteral("signature")).toString().toLatin1());
    if (payload.isEmpty() || signature.size() != 64) {
        result.error = QStringLiteral("License payload or Ed25519 signature is malformed.");
        return result;
    }

    PKeyPtr key = readPublicKey(publicKeyPem);
    if (!key || EVP_PKEY_base_id(key.get()) != EVP_PKEY_ED25519
        || !verifySignature(payload, signature, key.get())) {
        result.error = QStringLiteral("License signature is invalid.");
        return result;
    }

    QJsonParseError payloadError;
    const QJsonDocument payloadDocument =
        QJsonDocument::fromJson(payload, &payloadError);
    if (payloadError.error != QJsonParseError::NoError || !payloadDocument.isObject()
        || QJsonDocument(payloadDocument.object()).toJson(QJsonDocument::Compact) != payload) {
        result.error = QStringLiteral("Signed license payload is not canonical JSON.");
        return result;
    }

    const QJsonObject object = payloadDocument.object();
    LicenseClaims claims;
    claims.licenseId = object.value(QStringLiteral("licenseId")).toString();
    claims.customerName = object.value(QStringLiteral("customer")).toString();
    claims.edition = object.value(QStringLiteral("edition")).toString();
    claims.issuedOn = QDate::fromString(
        object.value(QStringLiteral("issuedOn")).toString(), Qt::ISODate);
    const QString expiry = object.value(QStringLiteral("expiresOn")).toString();
    if (expiry != QStringLiteral("never"))
        claims.expiresOn = QDate::fromString(expiry, Qt::ISODate);
    claims.maxDevices = object.value(QStringLiteral("maxDevices")).toInt(0);

    const QJsonArray features = object.value(QStringLiteral("features")).toArray();
    for (const QJsonValue &feature : features) {
        if (!feature.isString()) {
            result.error = QStringLiteral("License feature list contains a non-string value.");
            return result;
        }
        claims.features.append(feature.toString());
    }

    if (!claimsAreSane(claims, &result.error))
        return result;
    if (expiry != QStringLiteral("never") && !claims.expiresOn.isValid()) {
        result.error = QStringLiteral("License expiry date is invalid.");
        return result;
    }

    result.claims = claims;
    if (today < claims.issuedOn) {
        result.status = LicenseStatus::NotYetValid;
        result.error = QStringLiteral("License is not valid yet.");
    } else if (claims.expiresOn.isValid() && today > claims.expiresOn) {
        result.status = LicenseStatus::Expired;
        result.error = QStringLiteral("License has expired.");
    } else {
        result.status = LicenseStatus::Valid;
    }
    return result;
}

} // namespace electrocad
