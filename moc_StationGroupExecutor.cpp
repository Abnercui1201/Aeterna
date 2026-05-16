/****************************************************************************
** Meta object code from reading C++ file 'StationGroupExecutor.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "core/StationGroupExecutor.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'StationGroupExecutor.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_StationGroupExecutor_t {
    QByteArrayData data[30];
    char stringdata0[360];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_StationGroupExecutor_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_StationGroupExecutor_t qt_meta_stringdata_StationGroupExecutor = {
    {
QT_MOC_LITERAL(0, 0, 20), // "StationGroupExecutor"
QT_MOC_LITERAL(1, 21, 11), // "initialized"
QT_MOC_LITERAL(2, 33, 0), // ""
QT_MOC_LITERAL(3, 34, 12), // "stateChanged"
QT_MOC_LITERAL(4, 47, 11), // "PackMLState"
QT_MOC_LITERAL(5, 59, 8), // "oldState"
QT_MOC_LITERAL(6, 68, 8), // "newState"
QT_MOC_LITERAL(7, 77, 19), // "stationStateChanged"
QT_MOC_LITERAL(8, 97, 11), // "stationName"
QT_MOC_LITERAL(9, 109, 16), // "axisReadyChanged"
QT_MOC_LITERAL(10, 126, 5), // "ready"
QT_MOC_LITERAL(11, 132, 14), // "enabledChanged"
QT_MOC_LITERAL(12, 147, 7), // "enabled"
QT_MOC_LITERAL(13, 155, 11), // "stepStarted"
QT_MOC_LITERAL(14, 167, 9), // "stepIndex"
QT_MOC_LITERAL(15, 177, 8), // "stepName"
QT_MOC_LITERAL(16, 186, 13), // "stepCompleted"
QT_MOC_LITERAL(17, 200, 13), // "flowCompleted"
QT_MOC_LITERAL(18, 214, 7), // "success"
QT_MOC_LITERAL(19, 222, 5), // "error"
QT_MOC_LITERAL(20, 228, 11), // "alarmRaised"
QT_MOC_LITERAL(21, 240, 4), // "code"
QT_MOC_LITERAL(22, 245, 7), // "message"
QT_MOC_LITERAL(23, 253, 10), // "AlarmLevel"
QT_MOC_LITERAL(24, 264, 5), // "level"
QT_MOC_LITERAL(25, 270, 12), // "alarmCleared"
QT_MOC_LITERAL(26, 283, 24), // "alarmPropagationToSystem"
QT_MOC_LITERAL(27, 308, 20), // "recoveryStateChanged"
QT_MOC_LITERAL(28, 329, 21), // "AlarmRecoveryStrategy"
QT_MOC_LITERAL(29, 351, 8) // "strategy"

    },
    "StationGroupExecutor\0initialized\0\0"
    "stateChanged\0PackMLState\0oldState\0"
    "newState\0stationStateChanged\0stationName\0"
    "axisReadyChanged\0ready\0enabledChanged\0"
    "enabled\0stepStarted\0stepIndex\0stepName\0"
    "stepCompleted\0flowCompleted\0success\0"
    "error\0alarmRaised\0code\0message\0"
    "AlarmLevel\0level\0alarmCleared\0"
    "alarmPropagationToSystem\0recoveryStateChanged\0"
    "AlarmRecoveryStrategy\0strategy"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_StationGroupExecutor[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      12,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      12,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   74,    2, 0x06 /* Public */,
       3,    2,   75,    2, 0x06 /* Public */,
       7,    3,   80,    2, 0x06 /* Public */,
       9,    1,   87,    2, 0x06 /* Public */,
      11,    1,   90,    2, 0x06 /* Public */,
      13,    3,   93,    2, 0x06 /* Public */,
      16,    3,  100,    2, 0x06 /* Public */,
      17,    3,  107,    2, 0x06 /* Public */,
      20,    4,  114,    2, 0x06 /* Public */,
      25,    2,  123,    2, 0x06 /* Public */,
      26,    4,  128,    2, 0x06 /* Public */,
      27,    2,  137,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 4, 0x80000000 | 4,    5,    6,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::Int,    8,    5,    6,
    QMetaType::Void, QMetaType::Bool,   10,
    QMetaType::Void, QMetaType::Bool,   12,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString,    8,   14,   15,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString,    8,   14,   15,
    QMetaType::Void, QMetaType::QString, QMetaType::Bool, QMetaType::QString,    8,   18,   19,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString, 0x80000000 | 23,    8,   21,   22,   24,
    QMetaType::Void, QMetaType::QString, QMetaType::Int,    8,   21,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString, 0x80000000 | 23,    8,   21,   22,   24,
    QMetaType::Void, QMetaType::QString, 0x80000000 | 28,    8,   29,

       0        // eod
};

void StationGroupExecutor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<StationGroupExecutor *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->initialized(); break;
        case 1: _t->stateChanged((*reinterpret_cast< PackMLState(*)>(_a[1])),(*reinterpret_cast< PackMLState(*)>(_a[2]))); break;
        case 2: _t->stationStateChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3]))); break;
        case 3: _t->axisReadyChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->enabledChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 5: _t->stepStarted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 6: _t->stepCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 7: _t->flowCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 8: _t->alarmRaised((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< AlarmLevel(*)>(_a[4]))); break;
        case 9: _t->alarmCleared((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 10: _t->alarmPropagationToSystem((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< AlarmLevel(*)>(_a[4]))); break;
        case 11: _t->recoveryStateChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< AlarmRecoveryStrategy(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (StationGroupExecutor::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::initialized)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(PackMLState , PackMLState );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::stateChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(const QString & , int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::stationStateChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::axisReadyChanged)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::enabledChanged)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(const QString & , int , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::stepStarted)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(const QString & , int , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::stepCompleted)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(const QString & , bool , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::flowCompleted)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(const QString & , int , const QString & , AlarmLevel );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::alarmRaised)) {
                *result = 8;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(const QString & , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::alarmCleared)) {
                *result = 9;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(const QString & , int , const QString & , AlarmLevel );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::alarmPropagationToSystem)) {
                *result = 10;
                return;
            }
        }
        {
            using _t = void (StationGroupExecutor::*)(const QString & , AlarmRecoveryStrategy );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationGroupExecutor::recoveryStateChanged)) {
                *result = 11;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject StationGroupExecutor::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_StationGroupExecutor.data,
    qt_meta_data_StationGroupExecutor,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *StationGroupExecutor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StationGroupExecutor::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_StationGroupExecutor.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int StationGroupExecutor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 12)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 12;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 12)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 12;
    }
    return _id;
}

// SIGNAL 0
void StationGroupExecutor::initialized()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void StationGroupExecutor::stateChanged(PackMLState _t1, PackMLState _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void StationGroupExecutor::stationStateChanged(const QString & _t1, int _t2, int _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void StationGroupExecutor::axisReadyChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void StationGroupExecutor::enabledChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void StationGroupExecutor::stepStarted(const QString & _t1, int _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void StationGroupExecutor::stepCompleted(const QString & _t1, int _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void StationGroupExecutor::flowCompleted(const QString & _t1, bool _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void StationGroupExecutor::alarmRaised(const QString & _t1, int _t2, const QString & _t3, AlarmLevel _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}

// SIGNAL 9
void StationGroupExecutor::alarmCleared(const QString & _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 9, _a);
}

// SIGNAL 10
void StationGroupExecutor::alarmPropagationToSystem(const QString & _t1, int _t2, const QString & _t3, AlarmLevel _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 10, _a);
}

// SIGNAL 11
void StationGroupExecutor::recoveryStateChanged(const QString & _t1, AlarmRecoveryStrategy _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 11, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
