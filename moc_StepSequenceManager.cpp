/****************************************************************************
** Meta object code from reading C++ file 'StepSequenceManager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "core/StepSequenceManager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'StepSequenceManager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_StepSequenceManager_t {
    QByteArrayData data[14];
    char stringdata0[154];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_StepSequenceManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_StepSequenceManager_t qt_meta_stringdata_StepSequenceManager = {
    {
QT_MOC_LITERAL(0, 0, 19), // "StepSequenceManager"
QT_MOC_LITERAL(1, 20, 11), // "stepStarted"
QT_MOC_LITERAL(2, 32, 0), // ""
QT_MOC_LITERAL(3, 33, 5), // "index"
QT_MOC_LITERAL(4, 39, 10), // "StepAction"
QT_MOC_LITERAL(5, 50, 4), // "step"
QT_MOC_LITERAL(6, 55, 12), // "stepFinished"
QT_MOC_LITERAL(7, 68, 16), // "sequenceFinished"
QT_MOC_LITERAL(8, 85, 13), // "errorOccurred"
QT_MOC_LITERAL(9, 99, 5), // "error"
QT_MOC_LITERAL(10, 105, 13), // "statusChanged"
QT_MOC_LITERAL(11, 119, 6), // "status"
QT_MOC_LITERAL(12, 126, 11), // "processNext"
QT_MOC_LITERAL(13, 138, 15) // "checkCompletion"

    },
    "StepSequenceManager\0stepStarted\0\0index\0"
    "StepAction\0step\0stepFinished\0"
    "sequenceFinished\0errorOccurred\0error\0"
    "statusChanged\0status\0processNext\0"
    "checkCompletion"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_StepSequenceManager[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   49,    2, 0x06 /* Public */,
       6,    2,   54,    2, 0x06 /* Public */,
       7,    0,   59,    2, 0x06 /* Public */,
       8,    2,   60,    2, 0x06 /* Public */,
      10,    1,   65,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      12,    0,   68,    2, 0x08 /* Private */,
      13,    0,   69,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, 0x80000000 | 4,    3,    5,
    QMetaType::Void, QMetaType::Int, 0x80000000 | 4,    3,    5,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, QMetaType::QString,    3,    9,
    QMetaType::Void, QMetaType::QString,   11,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void StepSequenceManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<StepSequenceManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->stepStarted((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const StepAction(*)>(_a[2]))); break;
        case 1: _t->stepFinished((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const StepAction(*)>(_a[2]))); break;
        case 2: _t->sequenceFinished(); break;
        case 3: _t->errorOccurred((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 4: _t->statusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 5: _t->processNext(); break;
        case 6: _t->checkCompletion(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (StepSequenceManager::*)(int , const StepAction & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepSequenceManager::stepStarted)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (StepSequenceManager::*)(int , const StepAction & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepSequenceManager::stepFinished)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (StepSequenceManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepSequenceManager::sequenceFinished)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (StepSequenceManager::*)(int , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepSequenceManager::errorOccurred)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (StepSequenceManager::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StepSequenceManager::statusChanged)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject StepSequenceManager::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_StepSequenceManager.data,
    qt_meta_data_StepSequenceManager,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *StepSequenceManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StepSequenceManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_StepSequenceManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int StepSequenceManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
void StepSequenceManager::stepStarted(int _t1, const StepAction & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void StepSequenceManager::stepFinished(int _t1, const StepAction & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void StepSequenceManager::sequenceFinished()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void StepSequenceManager::errorOccurred(int _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void StepSequenceManager::statusChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
