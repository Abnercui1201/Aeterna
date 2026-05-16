/****************************************************************************
** Meta object code from reading C++ file 'StepQueueWidget.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "ui/StepQueueWidget.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'StepQueueWidget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_StepQueueWidget_t {
    QByteArrayData data[15];
    char stringdata0[186];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_StepQueueWidget_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_StepQueueWidget_t qt_meta_stringdata_StepQueueWidget = {
    {
QT_MOC_LITERAL(0, 0, 15), // "StepQueueWidget"
QT_MOC_LITERAL(1, 16, 12), // "onAddClicked"
QT_MOC_LITERAL(2, 29, 0), // ""
QT_MOC_LITERAL(3, 30, 15), // "onDeleteClicked"
QT_MOC_LITERAL(4, 46, 14), // "onClearClicked"
QT_MOC_LITERAL(5, 61, 12), // "onRunClicked"
QT_MOC_LITERAL(6, 74, 13), // "onStopClicked"
QT_MOC_LITERAL(7, 88, 13), // "onSaveClicked"
QT_MOC_LITERAL(8, 102, 13), // "onLoadClicked"
QT_MOC_LITERAL(9, 116, 13), // "onStepStarted"
QT_MOC_LITERAL(10, 130, 5), // "index"
QT_MOC_LITERAL(11, 136, 10), // "StepAction"
QT_MOC_LITERAL(12, 147, 4), // "step"
QT_MOC_LITERAL(13, 152, 14), // "onStepFinished"
QT_MOC_LITERAL(14, 167, 18) // "onSequenceFinished"

    },
    "StepQueueWidget\0onAddClicked\0\0"
    "onDeleteClicked\0onClearClicked\0"
    "onRunClicked\0onStopClicked\0onSaveClicked\0"
    "onLoadClicked\0onStepStarted\0index\0"
    "StepAction\0step\0onStepFinished\0"
    "onSequenceFinished"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_StepQueueWidget[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,   64,    2, 0x08 /* Private */,
       3,    0,   65,    2, 0x08 /* Private */,
       4,    0,   66,    2, 0x08 /* Private */,
       5,    0,   67,    2, 0x08 /* Private */,
       6,    0,   68,    2, 0x08 /* Private */,
       7,    0,   69,    2, 0x08 /* Private */,
       8,    0,   70,    2, 0x08 /* Private */,
       9,    2,   71,    2, 0x08 /* Private */,
      13,    2,   76,    2, 0x08 /* Private */,
      14,    0,   81,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, 0x80000000 | 11,   10,   12,
    QMetaType::Void, QMetaType::Int, 0x80000000 | 11,   10,   12,
    QMetaType::Void,

       0        // eod
};

void StepQueueWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<StepQueueWidget *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->onAddClicked(); break;
        case 1: _t->onDeleteClicked(); break;
        case 2: _t->onClearClicked(); break;
        case 3: _t->onRunClicked(); break;
        case 4: _t->onStopClicked(); break;
        case 5: _t->onSaveClicked(); break;
        case 6: _t->onLoadClicked(); break;
        case 7: _t->onStepStarted((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const StepAction(*)>(_a[2]))); break;
        case 8: _t->onStepFinished((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const StepAction(*)>(_a[2]))); break;
        case 9: _t->onSequenceFinished(); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject StepQueueWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_StepQueueWidget.data,
    qt_meta_data_StepQueueWidget,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *StepQueueWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StepQueueWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_StepQueueWidget.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int StepQueueWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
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
QT_WARNING_POP
QT_END_MOC_NAMESPACE
