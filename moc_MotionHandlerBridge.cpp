/****************************************************************************
** Meta object code from reading C++ file 'MotionHandlerBridge.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "core/MotionHandlerBridge.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'MotionHandlerBridge.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MotionHandlerBridge_t {
    QByteArrayData data[14];
    char stringdata0[160];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MotionHandlerBridge_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MotionHandlerBridge_t qt_meta_stringdata_MotionHandlerBridge = {
    {
QT_MOC_LITERAL(0, 0, 19), // "MotionHandlerBridge"
QT_MOC_LITERAL(1, 20, 29), // "simulationTrajectoryGenerated"
QT_MOC_LITERAL(2, 50, 0), // ""
QT_MOC_LITERAL(3, 51, 4), // "axis"
QT_MOC_LITERAL(4, 56, 16), // "TrajectoryResult"
QT_MOC_LITERAL(5, 73, 6), // "result"
QT_MOC_LITERAL(6, 80, 22), // "simulationStateUpdated"
QT_MOC_LITERAL(7, 103, 3), // "pos"
QT_MOC_LITERAL(8, 107, 3), // "vel"
QT_MOC_LITERAL(9, 111, 3), // "acc"
QT_MOC_LITERAL(10, 115, 4), // "jerk"
QT_MOC_LITERAL(11, 120, 4), // "time"
QT_MOC_LITERAL(12, 125, 25), // "simulationMotionCompleted"
QT_MOC_LITERAL(13, 151, 8) // "finalPos"

    },
    "MotionHandlerBridge\0simulationTrajectoryGenerated\0"
    "\0axis\0TrajectoryResult\0result\0"
    "simulationStateUpdated\0pos\0vel\0acc\0"
    "jerk\0time\0simulationMotionCompleted\0"
    "finalPos"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MotionHandlerBridge[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       3,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   29,    2, 0x06 /* Public */,
       6,    6,   34,    2, 0x06 /* Public */,
      12,    2,   47,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, 0x80000000 | 4,    3,    5,
    QMetaType::Void, QMetaType::Int, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double,    3,    7,    8,    9,   10,   11,
    QMetaType::Void, QMetaType::Int, QMetaType::Double,    3,   13,

       0        // eod
};

void MotionHandlerBridge::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MotionHandlerBridge *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->simulationTrajectoryGenerated((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const TrajectoryResult(*)>(_a[2]))); break;
        case 1: _t->simulationStateUpdated((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])),(*reinterpret_cast< double(*)>(_a[6]))); break;
        case 2: _t->simulationMotionCompleted((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (MotionHandlerBridge::*)(int , const TrajectoryResult & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MotionHandlerBridge::simulationTrajectoryGenerated)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (MotionHandlerBridge::*)(int , double , double , double , double , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MotionHandlerBridge::simulationStateUpdated)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (MotionHandlerBridge::*)(int , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MotionHandlerBridge::simulationMotionCompleted)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject MotionHandlerBridge::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_MotionHandlerBridge.data,
    qt_meta_data_MotionHandlerBridge,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MotionHandlerBridge::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MotionHandlerBridge::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MotionHandlerBridge.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int MotionHandlerBridge::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 3)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 3)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 3;
    }
    return _id;
}

// SIGNAL 0
void MotionHandlerBridge::simulationTrajectoryGenerated(int _t1, const TrajectoryResult & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void MotionHandlerBridge::simulationStateUpdated(int _t1, double _t2, double _t3, double _t4, double _t5, double _t6)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t5))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t6))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void MotionHandlerBridge::simulationMotionCompleted(int _t1, double _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
