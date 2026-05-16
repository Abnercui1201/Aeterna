/****************************************************************************
** Meta object code from reading C++ file 'SystemStateManager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "core/SystemStateManager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'SystemStateManager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_SystemStateManager_t {
    QByteArrayData data[22];
    char stringdata0[267];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SystemStateManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SystemStateManager_t qt_meta_stringdata_SystemStateManager = {
    {
QT_MOC_LITERAL(0, 0, 18), // "SystemStateManager"
QT_MOC_LITERAL(1, 19, 12), // "stateChanged"
QT_MOC_LITERAL(2, 32, 0), // ""
QT_MOC_LITERAL(3, 33, 11), // "SystemState"
QT_MOC_LITERAL(4, 45, 8), // "newState"
QT_MOC_LITERAL(5, 54, 8), // "oldState"
QT_MOC_LITERAL(6, 63, 11), // "modeChanged"
QT_MOC_LITERAL(7, 75, 10), // "SystemMode"
QT_MOC_LITERAL(8, 86, 7), // "newMode"
QT_MOC_LITERAL(9, 94, 7), // "oldMode"
QT_MOC_LITERAL(10, 102, 15), // "commandReceived"
QT_MOC_LITERAL(11, 118, 7), // "command"
QT_MOC_LITERAL(12, 126, 17), // "systemAlarmRaised"
QT_MOC_LITERAL(13, 144, 11), // "stationName"
QT_MOC_LITERAL(14, 156, 4), // "code"
QT_MOC_LITERAL(15, 161, 7), // "message"
QT_MOC_LITERAL(16, 169, 10), // "AlarmLevel"
QT_MOC_LITERAL(17, 180, 5), // "level"
QT_MOC_LITERAL(18, 186, 18), // "systemAlarmCleared"
QT_MOC_LITERAL(19, 205, 24), // "alarmPropagationReceived"
QT_MOC_LITERAL(20, 230, 14), // "onStationAlarm"
QT_MOC_LITERAL(21, 245, 21) // "onStationAlarmCleared"

    },
    "SystemStateManager\0stateChanged\0\0"
    "SystemState\0newState\0oldState\0modeChanged\0"
    "SystemMode\0newMode\0oldMode\0commandReceived\0"
    "command\0systemAlarmRaised\0stationName\0"
    "code\0message\0AlarmLevel\0level\0"
    "systemAlarmCleared\0alarmPropagationReceived\0"
    "onStationAlarm\0onStationAlarmCleared"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SystemStateManager[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       8,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       6,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   54,    2, 0x06 /* Public */,
       6,    2,   59,    2, 0x06 /* Public */,
      10,    1,   64,    2, 0x06 /* Public */,
      12,    4,   67,    2, 0x06 /* Public */,
      18,    2,   76,    2, 0x06 /* Public */,
      19,    4,   81,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      20,    4,   90,    2, 0x0a /* Public */,
      21,    2,   99,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 3,    4,    5,
    QMetaType::Void, 0x80000000 | 7, 0x80000000 | 7,    8,    9,
    QMetaType::Void, QMetaType::QString,   11,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString, 0x80000000 | 16,   13,   14,   15,   17,
    QMetaType::Void, QMetaType::QString, QMetaType::Int,   13,   14,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString, 0x80000000 | 16,   13,   14,   15,   17,

 // slots: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString, 0x80000000 | 16,   13,   14,   15,   17,
    QMetaType::Void, QMetaType::QString, QMetaType::Int,   13,   14,

       0        // eod
};

void SystemStateManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<SystemStateManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->stateChanged((*reinterpret_cast< SystemState(*)>(_a[1])),(*reinterpret_cast< SystemState(*)>(_a[2]))); break;
        case 1: _t->modeChanged((*reinterpret_cast< SystemMode(*)>(_a[1])),(*reinterpret_cast< SystemMode(*)>(_a[2]))); break;
        case 2: _t->commandReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 3: _t->systemAlarmRaised((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< AlarmLevel(*)>(_a[4]))); break;
        case 4: _t->systemAlarmCleared((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 5: _t->alarmPropagationReceived((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< AlarmLevel(*)>(_a[4]))); break;
        case 6: _t->onStationAlarm((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< AlarmLevel(*)>(_a[4]))); break;
        case 7: _t->onStationAlarmCleared((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (SystemStateManager::*)(SystemState , SystemState );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SystemStateManager::stateChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (SystemStateManager::*)(SystemMode , SystemMode );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SystemStateManager::modeChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (SystemStateManager::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SystemStateManager::commandReceived)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (SystemStateManager::*)(const QString & , int , const QString & , AlarmLevel );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SystemStateManager::systemAlarmRaised)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (SystemStateManager::*)(const QString & , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SystemStateManager::systemAlarmCleared)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (SystemStateManager::*)(const QString & , int , const QString & , AlarmLevel );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SystemStateManager::alarmPropagationReceived)) {
                *result = 5;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject SystemStateManager::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_SystemStateManager.data,
    qt_meta_data_SystemStateManager,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *SystemStateManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SystemStateManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_SystemStateManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int SystemStateManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
void SystemStateManager::stateChanged(SystemState _t1, SystemState _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void SystemStateManager::modeChanged(SystemMode _t1, SystemMode _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void SystemStateManager::commandReceived(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void SystemStateManager::systemAlarmRaised(const QString & _t1, int _t2, const QString & _t3, AlarmLevel _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void SystemStateManager::systemAlarmCleared(const QString & _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void SystemStateManager::alarmPropagationReceived(const QString & _t1, int _t2, const QString & _t3, AlarmLevel _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
