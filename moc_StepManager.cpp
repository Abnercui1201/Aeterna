/****************************************************************************
** Meta object code from reading C++ file 'StepManager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "core/StepManager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'StepManager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_StepManager_t {
    QByteArrayData data[27];
    char stringdata0[306];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_StepManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_StepManager_t qt_meta_stringdata_StepManager = {
    {
QT_MOC_LITERAL(0, 0, 11), // "StepManager"
QT_MOC_LITERAL(1, 12, 15), // "sequenceStarted"
QT_MOC_LITERAL(2, 28, 0), // ""
QT_MOC_LITERAL(3, 29, 16), // "sequenceFinished"
QT_MOC_LITERAL(4, 46, 7), // "success"
QT_MOC_LITERAL(5, 54, 15), // "sequenceAborted"
QT_MOC_LITERAL(6, 70, 11), // "stepStarted"
QT_MOC_LITERAL(7, 82, 5), // "index"
QT_MOC_LITERAL(8, 88, 4), // "type"
QT_MOC_LITERAL(9, 93, 4), // "name"
QT_MOC_LITERAL(10, 98, 12), // "stepFinished"
QT_MOC_LITERAL(11, 111, 10), // "StepResult"
QT_MOC_LITERAL(12, 122, 6), // "result"
QT_MOC_LITERAL(13, 129, 11), // "stepAborted"
QT_MOC_LITERAL(14, 141, 15), // "progressChanged"
QT_MOC_LITERAL(15, 157, 7), // "current"
QT_MOC_LITERAL(16, 165, 5), // "total"
QT_MOC_LITERAL(17, 171, 13), // "statusChanged"
QT_MOC_LITERAL(18, 185, 6), // "status"
QT_MOC_LITERAL(19, 192, 13), // "errorOccurred"
QT_MOC_LITERAL(20, 206, 5), // "error"
QT_MOC_LITERAL(21, 212, 12), // "pluginLoaded"
QT_MOC_LITERAL(22, 225, 14), // "pluginUnloaded"
QT_MOC_LITERAL(23, 240, 15), // "executeNextStep"
QT_MOC_LITERAL(24, 256, 19), // "checkStepCompletion"
QT_MOC_LITERAL(25, 276, 13), // "handleTimeout"
QT_MOC_LITERAL(26, 290, 15) // "onStepCompleted"

    },
    "StepManager\0sequenceStarted\0\0"
    "sequenceFinished\0success\0sequenceAborted\0"
    "stepStarted\0index\0type\0name\0stepFinished\0"
    "StepResult\0result\0stepAborted\0"
    "progressChanged\0current\0total\0"
    "statusChanged\0status\0errorOccurred\0"
    "error\0pluginLoaded\0pluginUnloaded\0"
    "executeNextStep\0checkStepCompletion\0"
    "handleTimeout\0onStepCompleted"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_StepManager[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      15,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      11,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   89,    2, 0x06 /* Public */,
       3,    1,   90,    2, 0x06 /* Public */,
       5,    0,   93,    2, 0x06 /* Public */,
       6,    3,   94,    2, 0x06 /* Public */,
      10,    2,  101,    2, 0x06 /* Public */,
      13,    1,  106,    2, 0x06 /* Public */,
      14,    2,  109,    2, 0x06 /* Public */,
      17,    1,  114,    2, 0x06 /* Public */,
      19,    2,  117,    2, 0x06 /* Public */,
      21,    1,  122,    2, 0x06 /* Public */,
      22,    1,  125,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      23,    0,  128,    2, 0x08 /* Private */,
      24,    0,  129,    2, 0x08 /* Private */,
      25,    0,  130,    2, 0x08 /* Private */,
      26,    0,  131,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,    4,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, QMetaType::QString, QMetaType::QString,    7,    8,    9,
    QMetaType::Void, QMetaType::Int, 0x80000000 | 11,    7,   12,
    QMetaType::Void, QMetaType::Int,    7,
    QMetaType::Void, QMetaType::Int, QMetaType::Int,   15,   16,
    QMetaType::Void, QMetaType::QString,   18,
    QMetaType::Void, QMetaType::Int, QMetaType::QString,    7,   20,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void StepManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<StepManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->sequenceStarted(); break;
        case 1: _t->sequenceFinished((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 2: _t->sequenceAborted(); break;
        case 3: _t->stepStarted((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 4: _t->stepFinished((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const StepResult(*)>(_a[2]))); break;
        case 5: _t->stepAborted((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 6: _t->progressChanged((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 7: _t->statusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 8: _t->errorOccurred((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 9: _t->pluginLoaded((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 10: _t->pluginUnloaded((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 11: _t->executeNextStep(); break;
        case 12: _t->checkStepCompletion(); break;
        case 13: _t->handleTimeout(); break;
        case 14: _t->onStepCompleted(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (StepManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::sequenceStarted)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::sequenceFinished)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (StepManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::sequenceAborted)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(int , const QString & , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::stepStarted)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(int , const StepResult & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::stepFinished)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::stepAborted)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::progressChanged)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::statusChanged)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(int , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::errorOccurred)) {
                *result = 8;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::pluginLoaded)) {
                *result = 9;
                return;
            }
        }
        {
            using _t = void (StepManager::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepManager::pluginUnloaded)) {
                *result = 10;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject StepManager::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_StepManager.data,
    qt_meta_data_StepManager,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *StepManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StepManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_StepManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int StepManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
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
void StepManager::sequenceStarted()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void StepManager::sequenceFinished(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void StepManager::sequenceAborted()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void StepManager::stepStarted(int _t1, const QString & _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void StepManager::stepFinished(int _t1, const StepResult & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void StepManager::stepAborted(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void StepManager::progressChanged(int _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void StepManager::statusChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void StepManager::errorOccurred(int _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}

// SIGNAL 9
void StepManager::pluginLoaded(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 9, _a);
}

// SIGNAL 10
void StepManager::pluginUnloaded(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 10, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
