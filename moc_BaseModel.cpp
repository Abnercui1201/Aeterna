/****************************************************************************
** Meta object code from reading C++ file 'BaseModel.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "framework/MVC/BaseModel.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'BaseModel.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_BaseModel_t {
    QByteArrayData data[15];
    char stringdata0[152];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_BaseModel_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_BaseModel_t qt_meta_stringdata_BaseModel = {
    {
QT_MOC_LITERAL(0, 0, 9), // "BaseModel"
QT_MOC_LITERAL(1, 10, 11), // "dataChanged"
QT_MOC_LITERAL(2, 22, 0), // ""
QT_MOC_LITERAL(3, 23, 3), // "key"
QT_MOC_LITERAL(4, 27, 8), // "oldValue"
QT_MOC_LITERAL(5, 36, 8), // "newValue"
QT_MOC_LITERAL(6, 45, 16), // "dataBatchChanged"
QT_MOC_LITERAL(7, 62, 11), // "changedData"
QT_MOC_LITERAL(8, 74, 20), // "dataValidationFailed"
QT_MOC_LITERAL(9, 95, 5), // "value"
QT_MOC_LITERAL(10, 101, 5), // "error"
QT_MOC_LITERAL(11, 107, 9), // "dataSaved"
QT_MOC_LITERAL(12, 117, 7), // "success"
QT_MOC_LITERAL(13, 125, 10), // "dataLoaded"
QT_MOC_LITERAL(14, 136, 15) // "onAutoSaveTimer"

    },
    "BaseModel\0dataChanged\0\0key\0oldValue\0"
    "newValue\0dataBatchChanged\0changedData\0"
    "dataValidationFailed\0value\0error\0"
    "dataSaved\0success\0dataLoaded\0"
    "onAutoSaveTimer"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_BaseModel[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       8,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       7,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,   54,    2, 0x06 /* Public */,
       6,    1,   61,    2, 0x06 /* Public */,
       8,    3,   64,    2, 0x06 /* Public */,
      11,    2,   71,    2, 0x06 /* Public */,
      11,    1,   76,    2, 0x26 /* Public | MethodCloned */,
      13,    2,   79,    2, 0x06 /* Public */,
      13,    1,   84,    2, 0x26 /* Public | MethodCloned */,

 // slots: name, argc, parameters, tag, flags
      14,    0,   87,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant, QMetaType::QVariant,    3,    4,    5,
    QMetaType::Void, QMetaType::QVariantMap,    7,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant, QMetaType::QString,    3,    9,   10,
    QMetaType::Void, QMetaType::Bool, QMetaType::QString,   12,   10,
    QMetaType::Void, QMetaType::Bool,   12,
    QMetaType::Void, QMetaType::Bool, QMetaType::QString,   12,   10,
    QMetaType::Void, QMetaType::Bool,   12,

 // slots: parameters
    QMetaType::Void,

       0        // eod
};

void BaseModel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<BaseModel *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->dataChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2])),(*reinterpret_cast< const QVariant(*)>(_a[3]))); break;
        case 1: _t->dataBatchChanged((*reinterpret_cast< const QMap<QString,QVariant>(*)>(_a[1]))); break;
        case 2: _t->dataValidationFailed((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 3: _t->dataSaved((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 4: _t->dataSaved((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 5: _t->dataLoaded((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 6: _t->dataLoaded((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 7: _t->onAutoSaveTimer(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (BaseModel::*)(const QString & , const QVariant & , const QVariant & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseModel::dataChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (BaseModel::*)(const QMap<QString,QVariant> & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseModel::dataBatchChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (BaseModel::*)(const QString & , const QVariant & , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseModel::dataValidationFailed)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (BaseModel::*)(bool , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseModel::dataSaved)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (BaseModel::*)(bool , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseModel::dataLoaded)) {
                *result = 5;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject BaseModel::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_BaseModel.data,
    qt_meta_data_BaseModel,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *BaseModel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BaseModel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_BaseModel.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int BaseModel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 8)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 8;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 8)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 8;
    }
    return _id;
}

// SIGNAL 0
void BaseModel::dataChanged(const QString & _t1, const QVariant & _t2, const QVariant & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void BaseModel::dataBatchChanged(const QMap<QString,QVariant> & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void BaseModel::dataValidationFailed(const QString & _t1, const QVariant & _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void BaseModel::dataSaved(bool _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 5
void BaseModel::dataLoaded(bool _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
