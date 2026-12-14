#pragma once
#include <QString>
#include <QVariant>
#include <QVector>
namespace nb {
struct Column { QString name; QString type{"Text"}; bool required{false}; bool unique{false}; QString defaultValue; QString source; QString transform; QString description; };
struct Record { QVariantMap values; QString error; bool valid() const { return error.isEmpty(); } };
struct ProcessResult { QVector<Record> records; QStringList warnings; QString error; bool ok() const { return error.isEmpty(); } };
}