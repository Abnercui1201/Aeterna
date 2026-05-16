/****************************************************************************
** Meta object code from reading C++ file 'StationController.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "framework/MVC/StationController.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'StationController.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_StationController_t {
    QByteArrayData data[32];
    char stringdata0[391];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_StationController_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_StationController_t qt_meta_stringdata_StationController = {
    {
QT_MOC_LITERAL(0, 0, 17), // "StationController"
QT_MOC_LITERAL(1, 18, 11), // "commandSent"
QT_MOC_LITERAL(2, 30, 0), // ""
QT_MOC_LITERAL(3, 31, 7), // "command"
QT_MOC_LITERAL(4, 39, 12), // "paramChanged"
QT_MOC_LITERAL(5, 52, 9), // "paramName"
QT_MOC_LITERAL(6, 62, 5), // "value"
QT_MOC_LITERAL(7, 68, 7), // "onStart"
QT_MOC_LITERAL(8, 76, 6), // "onStop"
QT_MOC_LITERAL(9, 83, 7), // "onAbort"
QT_MOC_LITERAL(10, 91, 7), // "onReset"
QT_MOC_LITERAL(11, 99, 12), // "onClearAlarm"
QT_MOC_LITERAL(12, 112, 13), // "setParamValue"
QT_MOC_LITERAL(13, 126, 13), // "getParamValue"
QT_MOC_LITERAL(14, 140, 14), // "onStationAlarm"
QT_MOC_LITERAL(15, 155, 11), // "stationName"
QT_MOC_LITERAL(16, 167, 4), // "code"
QT_MOC_LITERAL(17, 172, 7), // "message"
QT_MOC_LITERAL(18, 180, 10), // "AlarmLevel"
QT_MOC_LITERAL(19, 191, 5), // "level"
QT_MOC_LITERAL(20, 197, 21), // "onStationAlarmCleared"
QT_MOC_LITERAL(21, 219, 22), // "onExecutorStateChanged"
QT_MOC_LITERAL(22, 242, 11), // "PackMLState"
QT_MOC_LITERAL(23, 254, 8), // "oldState"
QT_MOC_LITERAL(24, 263, 8), // "newState"
QT_MOC_LITERAL(25, 272, 21), // "onExecutorStepStarted"
QT_MOC_LITERAL(26, 294, 9), // "stepIndex"
QT_MOC_LITERAL(27, 304, 8), // "stepName"
QT_MOC_LITERAL(28, 313, 23), // "onExecutorStepCompleted"
QT_MOC_LITERAL(29, 337, 22), // "onRecoveryStateChanged"
QT_MOC_LITERAL(30, 360, 21), // "AlarmRecoveryStrategy"
QT_MOC_LITERAL(31, 382, 8) // "strategy"

    },
    "StationController\0commandSent\0\0command\0"
    "paramChanged\0paramName\0value\0onStart\0"
    "onStop\0onAbort\0onReset\0onClearAlarm\0"
    "setParamValue\0getParamValue\0onStationAlarm\0"
    "stationName\0code\0message\0AlarmLevel\0"
    "level\0onStationAlarmCleared\0"
    "onExecutorStateChanged\0PackMLState\0"
    "oldState\0newState\0onExecutorStepStarted\0"
    "stepIndex\0stepName\0onExecutorStepCompleted\0"
    "onRecoveryStateChanged\0AlarmRecoveryStrategy\0"
    "strategy"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_StationController[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      15,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   89,    2, 0x06 /* Public */,
       4,    2,   92,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       7,    0,   97,    2, 0x0a /* Public */,
       8,    0,   98,    2, 0x0a /* Public */,
       9,    0,   99,    2, 0x0a /* Public */,
      10,    0,  100,    2, 0x0a /* Public */,
      11,    0,  101,    2, 0x0a /* Public */,
      12,    2,  102,    2, 0x0a /* Public */,
      13,    1,  107,    2, 0x0a /* Public */,
      14,    4,  110,    2, 0x08 /* Private */,
      20,    2,  119,    2, 0x08 /* Private */,
      21,    2,  124,    2, 0x08 /* Private */,
      25,    3,  129,    2, 0x08 /* Private */,
      28,    3,  136,    2, 0x08 /* Private */,
      29,    2,  143,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,    5,    6,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,    5,    6,
    QMetaType::QVariant, QMetaType::QString,    5,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString, 0x80000000 | 18,   15,   16,   17,   19,
    QMetaType::Void, QMetaType::QString, QMetaType::Int,   15,   16,
    QMetaType::Void, 0x80000000 | 22, 0x80000000 | 22,   23,   24,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString,   15,   26,   27,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString,   15,   26,   27,
    QMetaType::Void, QMetaType::QString, 0x80000000 | 30,   15,   31,

       0        // eod
};

void StationController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<StationController *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->commandSent((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 1: _t->paramChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        case 2: _t->onStart(); break;
        case 3: _t->onStop(); break;
        case 4: _t->onAbort(); break;
        case 5: _t->onReset(); break;
        case 6: _t->onClearAlarm(); break;
        case 7: _t->setParamValue((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        case 8: { QVariant _r = _t->getParamValue((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariant*>(_a[0]) = std::move(_r); }  break;
        case 9: _t->onStationAlarm((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< AlarmLevel(*)>(_a[4]))); break;
        case 10: _t->onStationAlarmCleared((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 11: _t->onExecutorStateChanged((*reinterpret_cast< PackMLState(*)>(_a[1])),(*reinterpret_cast< PackMLState(*)>(_a[2]))); break;
        case 12: _t->onExecutorStepStarted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 13: _t->onExecutorStepCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 14: _t->onRecoveryStateChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< AlarmRecoveryStrategy(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (StationController::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationController::commandSent)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (StationController::*)(const QString & , const QVariant & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationController::paramChanged)) {
                *result = 1;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject StationController::staticMetaObject = { {
    QMetaObject::SuperData::link<BaseController::staticMetaObject>(),
    qt_meta_stringdata_StationController.data,
    qt_meta_data_StationController,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *StationController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StationController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_StationController.stringdata0))
        return static_cast<void*>(this);
    return BaseController::qt_metacast(_clname);
}

int StationController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = BaseController::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 15)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 15;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 15)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 15;
    }
    return _id;
}

// SIGNAL 0
void StationController::commandSent(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void StationController::paramChanged(const QString & _t1, const QVariant & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
