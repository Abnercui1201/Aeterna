/****************************************************************************
** Meta object code from reading C++ file 'FlowExecutor.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "core/FlowExecutor.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'FlowExecutor.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_FlowExecutor_t {
    QByteArrayData data[19];
    char stringdata0[202];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_FlowExecutor_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_FlowExecutor_t qt_meta_stringdata_FlowExecutor = {
    {
QT_MOC_LITERAL(0, 0, 12), // "FlowExecutor"
QT_MOC_LITERAL(1, 13, 11), // "stepStarted"
QT_MOC_LITERAL(2, 25, 0), // ""
QT_MOC_LITERAL(3, 26, 9), // "stepIndex"
QT_MOC_LITERAL(4, 36, 8), // "stepName"
QT_MOC_LITERAL(5, 45, 13), // "stepCompleted"
QT_MOC_LITERAL(6, 59, 19), // "flowProgressChanged"
QT_MOC_LITERAL(7, 79, 11), // "currentStep"
QT_MOC_LITERAL(8, 91, 10), // "totalSteps"
QT_MOC_LITERAL(9, 102, 13), // "flowCompleted"
QT_MOC_LITERAL(10, 116, 7), // "success"
QT_MOC_LITERAL(11, 124, 5), // "error"
QT_MOC_LITERAL(12, 130, 15), // "executionPaused"
QT_MOC_LITERAL(13, 146, 16), // "executionResumed"
QT_MOC_LITERAL(14, 163, 11), // "alarmRaised"
QT_MOC_LITERAL(15, 175, 4), // "code"
QT_MOC_LITERAL(16, 180, 7), // "station"
QT_MOC_LITERAL(17, 188, 7), // "message"
QT_MOC_LITERAL(18, 196, 5) // "level"

    },
    "FlowExecutor\0stepStarted\0\0stepIndex\0"
    "stepName\0stepCompleted\0flowProgressChanged\0"
    "currentStep\0totalSteps\0flowCompleted\0"
    "success\0error\0executionPaused\0"
    "executionResumed\0alarmRaised\0code\0"
    "station\0message\0level"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_FlowExecutor[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       7,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   49,    2, 0x06 /* Public */,
       5,    2,   54,    2, 0x06 /* Public */,
       6,    2,   59,    2, 0x06 /* Public */,
       9,    2,   64,    2, 0x06 /* Public */,
      12,    0,   69,    2, 0x06 /* Public */,
      13,    0,   70,    2, 0x06 /* Public */,
      14,    4,   71,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::QString,    3,    4,
    QMetaType::Void, QMetaType::Int, QMetaType::QString,    3,    4,
    QMetaType::Void, QMetaType::Int, QMetaType::Int,    7,    8,
    QMetaType::Void, QMetaType::Bool, QMetaType::QString,   10,   11,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, QMetaType::QString, QMetaType::QString, QMetaType::Int,   15,   16,   17,   18,

       0        // eod
};

void FlowExecutor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<FlowExecutor *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->stepStarted((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 1: _t->stepCompleted((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 2: _t->flowProgressChanged((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 3: _t->flowCompleted((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 4: _t->executionPaused(); break;
        case 5: _t->executionResumed(); break;
        case 6: _t->alarmRaised((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (FlowExecutor::*)(int , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowExecutor::stepStarted)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (FlowExecutor::*)(int , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowExecutor::stepCompleted)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (FlowExecutor::*)(int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowExecutor::flowProgressChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (FlowExecutor::*)(bool , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowExecutor::flowCompleted)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (FlowExecutor::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowExecutor::executionPaused)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (FlowExecutor::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowExecutor::executionResumed)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (FlowExecutor::*)(int , const QString & , const QString & , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowExecutor::alarmRaised)) {
                *result = 6;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject FlowExecutor::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_FlowExecutor.data,
    qt_meta_data_FlowExecutor,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *FlowExecutor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *FlowExecutor::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_FlowExecutor.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int FlowExecutor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 7)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 7)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 7;
    }
    return _id;
}

// SIGNAL 0
void FlowExecutor::stepStarted(int _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void FlowExecutor::stepCompleted(int _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void FlowExecutor::flowProgressChanged(int _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void FlowExecutor::flowCompleted(bool _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void FlowExecutor::executionPaused()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void FlowExecutor::executionResumed()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void FlowExecutor::alarmRaised(int _t1, const QString & _t2, const QString & _t3, int _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
