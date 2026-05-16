#ifndef SQLITE_TYPES_H
#define SQLITE_TYPES_H

#include <QString>
#include <QVariant>

enum class DataType {
    TEXT,
    INTEGER,
    REAL,
    DOUBLE,
    BLOB,
    NULL_TYPE,
    DATE,
    TIME,
    DATETIME
};

enum class LimitStyle {
    LIKE,
    LIMIT_COUNT,
    MIN,
    MINEQU,
    MAX,
    MAXEQU,
    MINMAX,
    MINEQUMAX,
    MINMAXEQU,
    MINEQUMAXEQU,
    NOEQU,
    EQU,
    ASC,
    DESC,
    COLUMN
};

struct LimitStruct {
    int column;
    LimitStyle style;
    QVector<QVariant> values;
};

#endif // SQLITE_TYPES_H 