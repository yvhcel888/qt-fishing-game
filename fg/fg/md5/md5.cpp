#include "md5.h"
#include <QCryptographicHash>
#include <QByteArrayView>

std::string md5(const std::string& str)
{
    QCryptographicHash hash(QCryptographicHash::Md5);
    hash.addData(QByteArrayView(str.data(), static_cast<qsizetype>(str.size())));
    return hash.result().toHex().toStdString();
}