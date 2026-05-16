/****************************************************************************
** Meta object code from reading C++ file 'BaseController.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "framework/MVC/BaseController.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'BaseController.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_BaseController_t {
    QByteArrayData data[22];
    char stringdata0[231];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_BaseController_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_BaseController_t qt_meta_stringdata_BaseController = {
    {
QT_MOC_LITERAL(0, 0, 14), // "BaseController"
QT_MOC_LITERAL(1, 15, 15), // "actionCompleted"
QT_MOC_LITERAL(2, 31, 0), // ""
QT_MOC_LITERAL(3, 32, 6), // "action"
QT_MOC_LITERAL(4, 39, 7), // "success"
QT_MOC_LITERAL(5, 47, 6), // "result"
QT_MOC_LITERAL(6, 54, 5), // "error"
QT_MOC_LITERAL(7, 60, 22), // "businessLogicCompleted"
QT_MOC_LITERAL(8, 83, 9), // "operation"
QT_MOC_LITERAL(9, 93, 22), // "controllerStateChanged"
QT_MOC_LITERAL(10, 116, 5), // "state"
QT_MOC_LITERAL(11, 122, 13), // "errorOccurred"
QT_MOC_LITERAL(12, 136, 7), // "details"
QT_MOC_LITERAL(13, 144, 18), // "onModelDataChanged"
QT_MOC_LITERAL(14, 163, 3), // "key"
QT_MOC_LITERAL(15, 167, 8), // "oldValue"
QT_MOC_LITERAL(16, 176, 8), // "newValue"
QT_MOC_LITERAL(17, 185, 11), // "onViewEvent"
QT_MOC_LITERAL(18, 197, 5), // "event"
QT_MOC_LITERAL(19, 203, 4), // "data"
QT_MOC_LITERAL(20, 208, 14), // "onTimerTimeout"
QT_MOC_LITERAL(21, 223, 7) // "timerId"

    },
    "BaseController\0actionCompleted\0\0action\0"
    "success\0result\0error\0businessLogicCompleted\0"
    "operation\0controllerStateChanged\0state\0"
    "errorOccurred\0details\0onModelDataChanged\0"
    "key\0oldValue\0newValue\0onViewEvent\0"
    "event\0data\0onTimerTimeout\0timerId"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_BaseController[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      11,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       7,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    4,   69,    2, 0x06 /* Public */,
       1,    3,   78,    2, 0x26 /* Public | MethodCloned */,
       1,    2,   85,    2, 0x26 /* Public | MethodCloned */,
       7,    2,   90,    2, 0x06 /* Public */,
       9,    1,   95,    2, 0x06 /* Public */,
      11,    2,   98,    2, 0x06 /* Public */,
      11,    1,  103,    2, 0x26 /* Public | MethodCloned */,

 // slots: name, argc, parameters, tag, flags
      13,    3,  106,    2, 0x09 /* Protected */,
      17,    2,  113,    2, 0x09 /* Protected */,
      17,    1,  118,    2, 0x29 /* Protected | MethodCloned */,
      20,    1,  121,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::Bool, QMetaType::QVariant, QMetaType::QString,    3,    4,    5,    6,
    QMetaType::Void, QMetaType::QString, QMetaType::Bool, QMetaType::QVariant,    3,    4,    5,
    QMetaType::Void, QMetaType::QString, QMetaType::Bool,    3,    4,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,    8,    5,
    QMetaType::Void, QMetaType::QString,   10,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,   12,
    QMetaType::Void, QMetaType::QString,    6,

 // slots: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant, QMetaType::QVariant,   14,   15,   16,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,   18,   19,
    QMetaType::Void, QMetaType::QString,   18,
    QMetaType::Void, QMetaType::Int,   21,

       0        // eod
};

void BaseController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<BaseController *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->actionCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2])),(*reinterpret_cast< const QVariant(*)>(_a[3])),(*reinterpret_cast< const QString(*)>(_a[4]))); break;
        case 1: _t->actionCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2])),(*reinterpret_cast< const QVariant(*)>(_a[3]))); break;
        case 2: _t->actionCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2]))); break;
        case 3: _t->businessLogicCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        case 4: _t->controllerStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 5: _t->errorOccurred((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 6: _t->errorOccurred((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 7: _t->onModelDataChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2])),(*reinterpret_cast< const QVariant(*)>(_a[3]))); break;
        case 8: _t->onViewEvent((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        case 9: _t->onViewEvent((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 10: _t->onTimerTimeout((*reinterpret_cast< int(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (BaseController::*)(const QString & , bool , const QVariant & , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseController::actionCompleted)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (BaseController::*)(const QString & , const QVariant & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseController::businessLogicCompleted)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (BaseController::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseController::controllerStateChanged)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (BaseController::*)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseController::errorOccurred)) {
                *result = 5;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject BaseController::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_BaseController.data,
    qt_meta_data_BaseController,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *BaseController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BaseController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_BaseController.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int BaseController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 11;
    }
    return _id;
}

// SIGNAL 0
void BaseController::actionCompleted(const QString & _t1, bool _t2, const QVariant & _t3, const QString & _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 3
void BaseController::businessLogicCompleted(const QString & _t1, const QVariant & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void BaseController::controllerStateChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void BaseController::errorOccurred(const QString & _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
