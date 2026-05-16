/****************************************************************************
** Meta object code from reading C++ file 'StatusManagerWidget.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "ui/StatusManagerWidget.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'StatusManagerWidget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_StatusManagerWidget_t {
    QByteArrayData data[18];
    char stringdata0[197];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_StatusManagerWidget_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_StatusManagerWidget_t qt_meta_stringdata_StatusManagerWidget = {
    {
QT_MOC_LITERAL(0, 0, 19), // "StatusManagerWidget"
QT_MOC_LITERAL(1, 20, 14), // "onStateChanged"
QT_MOC_LITERAL(2, 35, 0), // ""
QT_MOC_LITERAL(3, 36, 11), // "SystemState"
QT_MOC_LITERAL(4, 48, 8), // "newState"
QT_MOC_LITERAL(5, 57, 8), // "oldState"
QT_MOC_LITERAL(6, 66, 13), // "onModeChanged"
QT_MOC_LITERAL(7, 80, 10), // "SystemMode"
QT_MOC_LITERAL(8, 91, 7), // "newMode"
QT_MOC_LITERAL(9, 99, 7), // "oldMode"
QT_MOC_LITERAL(10, 107, 17), // "onCommandReceived"
QT_MOC_LITERAL(11, 125, 3), // "cmd"
QT_MOC_LITERAL(12, 129, 10), // "onBtnReset"
QT_MOC_LITERAL(13, 140, 10), // "onBtnStart"
QT_MOC_LITERAL(14, 151, 9), // "onBtnStop"
QT_MOC_LITERAL(15, 161, 10), // "onBtnAbort"
QT_MOC_LITERAL(16, 172, 18), // "onModeComboChanged"
QT_MOC_LITERAL(17, 191, 5) // "index"

    },
    "StatusManagerWidget\0onStateChanged\0\0"
    "SystemState\0newState\0oldState\0"
    "onModeChanged\0SystemMode\0newMode\0"
    "oldMode\0onCommandReceived\0cmd\0onBtnReset\0"
    "onBtnStart\0onBtnStop\0onBtnAbort\0"
    "onModeComboChanged\0index"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_StatusManagerWidget[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       8,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    2,   54,    2, 0x08 /* Private */,
       6,    2,   59,    2, 0x08 /* Private */,
      10,    1,   64,    2, 0x08 /* Private */,
      12,    0,   67,    2, 0x08 /* Private */,
      13,    0,   68,    2, 0x08 /* Private */,
      14,    0,   69,    2, 0x08 /* Private */,
      15,    0,   70,    2, 0x08 /* Private */,
      16,    1,   71,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 3,    4,    5,
    QMetaType::Void, 0x80000000 | 7, 0x80000000 | 7,    8,    9,
    QMetaType::Void, QMetaType::QString,   11,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   17,

       0        // eod
};

void StatusManagerWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<StatusManagerWidget *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->onStateChanged((*reinterpret_cast< SystemState(*)>(_a[1])),(*reinterpret_cast< SystemState(*)>(_a[2]))); break;
        case 1: _t->onModeChanged((*reinterpret_cast< SystemMode(*)>(_a[1])),(*reinterpret_cast< SystemMode(*)>(_a[2]))); break;
        case 2: _t->onCommandReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 3: _t->onBtnReset(); break;
        case 4: _t->onBtnStart(); break;
        case 5: _t->onBtnStop(); break;
        case 6: _t->onBtnAbort(); break;
        case 7: _t->onModeComboChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject StatusManagerWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_StatusManagerWidget.data,
    qt_meta_data_StatusManagerWidget,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *StatusManagerWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StatusManagerWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_StatusManagerWidget.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int StatusManagerWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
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
QT_WARNING_POP
QT_END_MOC_NAMESPACE
