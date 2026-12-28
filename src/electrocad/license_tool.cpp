#include "license.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include <cstdio>

#include <openssl/evp.h>
#include <openssl/pem.h>

#include <memory>

namespace {

using PKeyPtr = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using BioPtr = std::unique_ptr<BIO, decltype(&BIO_free)>;

bool writeNewFile(const QString &path, const QByteArray &contents, QString *error)
{
    // NewOnly performs the existence check and creation as one filesystem
    // operation, so a concurrent process cannot replace an existing key or
    // license in the gap between a separate exists() check and file creation.
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        *error = QStringLiteral("Unable to create new file %1 without overwriting: %2")
                     .arg(path, file.errorString());
        return false;
    }
    const bool written = file.write(contents) == contents.size() && file.flush();
    const QString fileError = file.errorString();
    file.close();
    if (!written) {
        QFile::remove(path);
        *error = QStringLiteral("Unable to write %1: %2").arg(path, fileError);
        return false;
    }
    return true;
}

int fail(const QString &message)
{
    QTextStream(stderr) << "ElectroCAD License Tool: " << message << Qt::endl;
    return 2;
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("electrocad-license-tool"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Private offline license generator for ElectroCAD."));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption keygenOption(QStringLiteral("keygen"),
                                    QStringLiteral("Generate a new Ed25519 signing key pair."));
    QCommandLineOption issueOption(QStringLiteral("issue"),
                                   QStringLiteral("Issue a signed license file."));
    QCommandLineOption privateOption(QStringLiteral("private-key"),
                                     QStringLiteral("Private PEM key path."),
                                     QStringLiteral("path"));
    QCommandLineOption publicOption(QStringLiteral("public-key"),
                                    QStringLiteral("Public PEM key path."),
                                    QStringLiteral("path"));
    QCommandLineOption outputOption(QStringLiteral("output"),
                                    QStringLiteral("Output file path."),
                                    QStringLiteral("path"));
    QCommandLineOption idOption(QStringLiteral("license-id"),
                                QStringLiteral("Unique license identifier."),
                                QStringLiteral("id"));
    QCommandLineOption customerOption(QStringLiteral("customer"),
                                      QStringLiteral("Customer or organization name."),
                                      QStringLiteral("name"));
    QCommandLineOption editionOption(QStringLiteral("edition"),
                                     QStringLiteral("Product edition."),
                                     QStringLiteral("edition"));
    QCommandLineOption expiryOption(QStringLiteral("expires"),
                                    QStringLiteral("Expiry date YYYY-MM-DD or 'never'."),
                                    QStringLiteral("date"));
    QCommandLineOption devicesOption(QStringLiteral("devices"),
                                     QStringLiteral("Maximum activated devices (default: 1)."),
                                     QStringLiteral("count"), QStringLiteral("1"));
    QCommandLineOption featuresOption(QStringLiteral("features"),
                                      QStringLiteral("Comma-separated feature identifiers."),
                                      QStringLiteral("list"));
    parser.addOption(keygenOption);
    parser.addOption(issueOption);
    parser.addOption(privateOption);
    parser.addOption(publicOption);
    parser.addOption(outputOption);
    parser.addOption(idOption);
    parser.addOption(customerOption);
    parser.addOption(editionOption);
    parser.addOption(expiryOption);
    parser.addOption(devicesOption);
    parser.addOption(featuresOption);
    parser.process(app);

    const QByteArray keyPassphrase = qgetenv("ELECTROCAD_LICENSE_KEY_PASSPHRASE");
    if ((parser.isSet(keygenOption) || parser.isSet(issueOption)) && keyPassphrase.size() < 12)
        return fail(QStringLiteral("Set ELECTROCAD_LICENSE_KEY_PASSPHRASE to a passphrase of at least 12 characters."));

    QString error;
    if (parser.isSet(keygenOption)) {
        const QString privatePath = parser.value(privateOption);
        const QString publicPath = parser.value(publicOption);
        if (privatePath.isEmpty() || publicPath.isEmpty())
            return fail(QStringLiteral("--keygen requires --private-key and --public-key."));
        if (QFileInfo(privatePath).absoluteFilePath()
            == QFileInfo(publicPath).absoluteFilePath()) {
            return fail(QStringLiteral("Private and public key paths must be different."));
        }
        QByteArray privatePem;
        QByteArray publicPem;
        if (!electrocad::License::generateKeyPair(&privatePem, &publicPem, &error, keyPassphrase))
            return fail(error);
        if (!writeNewFile(privatePath, privatePem, &error))
            return fail(error);
        if (!writeNewFile(publicPath, publicPem, &error)) {
            QFile::remove(privatePath);
            return fail(error);
        }
        QFile::setPermissions(privatePath, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        QTextStream(stdout) << "Ed25519 key pair generated.\n"
                            << "The private key is AES-256 encrypted; keep it offline and backed up securely.\n"
                            << "Only distribute the public key with ElectroCAD.\n";
        return 0;
    }

    if (parser.isSet(issueOption)) {
        const QString privatePath = parser.value(privateOption);
        const QString outputPath = parser.value(outputOption);
        const QString expiryText = parser.value(expiryOption);
        bool deviceCountOk = false;
        const int deviceCount = parser.value(devicesOption).toInt(&deviceCountOk);
        if (privatePath.isEmpty() || outputPath.isEmpty()
            || !parser.isSet(idOption) || !parser.isSet(customerOption)
            || !parser.isSet(editionOption) || expiryText.isEmpty() || !deviceCountOk) {
            return fail(QStringLiteral(
                "--issue requires --private-key, --output, --license-id, --customer, "
                "--edition, --expires and a valid --devices value."));
        }

        QFile privateFile(privatePath);
        if (!privateFile.open(QIODevice::ReadOnly))
            return fail(QStringLiteral("Cannot read private key: %1").arg(privateFile.errorString()));

        electrocad::LicenseClaims claims;
        claims.licenseId = parser.value(idOption).trimmed();
        claims.customerName = parser.value(customerOption).trimmed();
        claims.edition = parser.value(editionOption).trimmed();
        claims.issuedOn = QDate::currentDate();
        claims.maxDevices = deviceCount;
        if (expiryText != QStringLiteral("never")) {
            claims.expiresOn = QDate::fromString(expiryText, Qt::ISODate);
            if (!claims.expiresOn.isValid())
                return fail(QStringLiteral("--expires must be YYYY-MM-DD or 'never'."));
        }
        if (parser.isSet(featuresOption)) {
            const QStringList features = parser.value(featuresOption)
                                             .split(QLatin1Char(','), Qt::KeepEmptyParts);
            for (const QString &feature : features) {
                const QString identifier = feature.trimmed();
                if (identifier.isEmpty())
                    return fail(QStringLiteral("--features must not contain empty entries."));
                claims.features.append(identifier);
            }
        }

        const QByteArray license = electrocad::License::createSignedFile(
            claims, privateFile.readAll(), &error, keyPassphrase);
        if (license.isEmpty())
            return fail(error);
        if (!writeNewFile(outputPath, license, &error))
            return fail(error);

        QTextStream(stdout) << "Signed license created: " << outputPath << Qt::endl;
        return 0;
    }

    parser.showHelp(2);
}
