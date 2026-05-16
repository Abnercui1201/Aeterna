/****************************************************************************
** Meta object code from reading C++ file 'TaskEngine.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "core/TaskEngine.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'TaskEngine.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_TaskEngine_t {
    QByteArrayData data[20];
    char stringdata0[237];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_TaskEngine_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_TaskEngine_t qt_meta_stringdata_TaskEngine = {
    {
QT_MOC_LITERAL(0, 0, 10), // "TaskEngine"
QT_MOC_LITERAL(1, 11, 14), // "taskRegistered"
QT_MOC_LITERAL(2, 26, 0), // ""
QT_MOC_LITERAL(3, 27, 6), // "taskId"
QT_MOC_LITERAL(4, 34, 8), // "taskName"
QT_MOC_LITERAL(5, 43, 16), // "taskUnregistered"
QT_MOC_LITERAL(6, 60, 11), // "taskStarted"
QT_MOC_LITERAL(7, 72, 10), // "taskPaused"
QT_MOC_LITERAL(8, 83, 11), // "taskResumed"
QT_MOC_LITERAL(9, 95, 11), // "taskStopped"
QT_MOC_LITERAL(10, 107, 13), // "taskCompleted"
QT_MOC_LITERAL(11, 121, 7), // "success"
QT_MOC_LITERAL(12, 129, 5), // "error"
QT_MOC_LITERAL(13, 135, 15), // "taskStepStarted"
QT_MOC_LITERAL(14, 151, 9), // "stepIndex"
QT_MOC_LITERAL(15, 161, 8), // "stepName"
QT_MOC_LITERAL(16, 170, 17), // "taskStepCompleted"
QT_MOC_LITERAL(17, 188, 21), // "taskExceptionOccurred"
QT_MOC_LITERAL(18, 210, 17), // "ExceptionStrategy"
QT_MOC_LITERAL(19, 228, 8) // "strategy"

    },
    "TaskEngine\0taskRegistered\0\0taskId\0"
    "taskName\0taskUnregistered\0taskStarted\0"
    "taskPaused\0taskResumed\0taskStopped\0"
    "taskCompleted\0success\0error\0taskStepStarted\0"
    "stepIndex\0stepName\0taskStepCompleted\0"
    "taskExceptionOccurred\0ExceptionStrategy\0"
    "strategy"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_TaskEngine[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      10,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   64,    2, 0x06 /* Public */,
       5,    1,   69,    2, 0x06 /* Public */,
       6,    1,   72,    2, 0x06 /* Public */,
       7,    1,   75,    2, 0x06 /* Public */,
       8,    1,   78,    2, 0x06 /* Public */,
       9,    1,   81,    2, 0x06 /* Public */,
      10,    3,   84,    2, 0x06 /* Public */,
      13,    3,   91,    2, 0x06 /* Public */,
      16,    3,   98,    2, 0x06 /* Public */,
      17,    3,  105,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString, QMetaType::Bool, QMetaType::QString,    3,   11,   12,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString,    3,   14,   15,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString,    3,   14,   15,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, 0x80000000 | 18,    3,   12,   19,

       0        // eod
};

void TaskEngine::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<TaskEngine *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->taskRegistered((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 1: _t->taskUnregistered((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->taskStarted((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 3: _t->taskPaused((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: _t->taskResumed((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 5: _t->taskStopped((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 6: _t->taskCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 7: _t->taskStepStarted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 8: _t->taskStepCompleted((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 9: _t->taskExceptionOccurred((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< ExceptionStrategy(*)>(_a[3]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (TaskEngine::*)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskRegistered)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskUnregistered)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskStarted)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskPaused)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskResumed)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskStopped)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & , bool , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskCompleted)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & , int , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskStepStarted)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & , int , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskStepCompleted)) {
                *result = 8;
                return;
            }
        }
        {
            using _t = void (TaskEngine::*)(const QString & , const QString & , ExceptionStrategy );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TaskEngine::taskExceptionOccurred)) {
                *result = 9;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject TaskEngine::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_TaskEngine.data,
    qt_meta_data_TaskEngine,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *TaskEngine::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *TaskEngine::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_TaskEngine.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int TaskEngine::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 10)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 10;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 10)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 10;
    }
    return _id;
}

// SIGNAL 0
void TaskEngine::taskRegistered(const QString & _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void TaskEngine::taskUnregistered(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void TaskEngine::taskStarted(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void TaskEngine::taskPaused(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void TaskEngine::taskResumed(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void TaskEngine::taskStopped(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void TaskEngine::taskCompleted(const QString & _t1, bool _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void TaskEngine::taskStepStarted(const QString & _t1, int _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void TaskEngine::taskStepCompleted(const QString & _t1, int _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}

// SIGNAL 9
void TaskEngine::taskExceptionOccurred(const QString & _t1, const QString & _t2, ExceptionStrategy _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 9, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
