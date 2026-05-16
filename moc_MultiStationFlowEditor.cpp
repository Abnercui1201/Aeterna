/****************************************************************************
** Meta object code from reading C++ file 'MultiStationFlowEditor.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "ui/MultiStationFlowEditor.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'MultiStationFlowEditor.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MultiStationFlowEditor_t {
    QByteArrayData data[15];
    char stringdata0[220];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MultiStationFlowEditor_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MultiStationFlowEditor_t qt_meta_stringdata_MultiStationFlowEditor = {
    {
QT_MOC_LITERAL(0, 0, 22), // "MultiStationFlowEditor"
QT_MOC_LITERAL(1, 23, 12), // "flowCompiled"
QT_MOC_LITERAL(2, 36, 0), // ""
QT_MOC_LITERAL(3, 37, 12), // "flowExecuted"
QT_MOC_LITERAL(4, 50, 14), // "onNodeSelected"
QT_MOC_LITERAL(5, 65, 13), // "FlowTreeNode*"
QT_MOC_LITERAL(6, 79, 4), // "node"
QT_MOC_LITERAL(7, 84, 19), // "onNodeDoubleClicked"
QT_MOC_LITERAL(8, 104, 18), // "onStructureChanged"
QT_MOC_LITERAL(9, 123, 20), // "onCompilationStarted"
QT_MOC_LITERAL(10, 144, 21), // "onCompilationFinished"
QT_MOC_LITERAL(11, 166, 7), // "success"
QT_MOC_LITERAL(12, 174, 7), // "message"
QT_MOC_LITERAL(13, 182, 18), // "onExecutionStarted"
QT_MOC_LITERAL(14, 201, 18) // "onExecutionStopped"

    },
    "MultiStationFlowEditor\0flowCompiled\0"
    "\0flowExecuted\0onNodeSelected\0FlowTreeNode*\0"
    "node\0onNodeDoubleClicked\0onStructureChanged\0"
    "onCompilationStarted\0onCompilationFinished\0"
    "success\0message\0onExecutionStarted\0"
    "onExecutionStopped"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MultiStationFlowEditor[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   59,    2, 0x06 /* Public */,
       3,    0,   60,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       4,    1,   61,    2, 0x08 /* Private */,
       7,    1,   64,    2, 0x08 /* Private */,
       8,    0,   67,    2, 0x08 /* Private */,
       9,    0,   68,    2, 0x08 /* Private */,
      10,    2,   69,    2, 0x08 /* Private */,
      13,    0,   74,    2, 0x08 /* Private */,
      14,    0,   75,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 5,    6,
    QMetaType::Void, 0x80000000 | 5,    6,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool, QMetaType::QString,   11,   12,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void MultiStationFlowEditor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MultiStationFlowEditor *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->flowCompiled(); break;
        case 1: _t->flowExecuted(); break;
        case 2: _t->onNodeSelected((*reinterpret_cast< FlowTreeNode*(*)>(_a[1]))); break;
        case 3: _t->onNodeDoubleClicked((*reinterpret_cast< FlowTreeNode*(*)>(_a[1]))); break;
        case 4: _t->onStructureChanged(); break;
        case 5: _t->onCompilationStarted(); break;
        case 6: _t->onCompilationFinished((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 7: _t->onExecutionStarted(); break;
        case 8: _t->onExecutionStopped(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (MultiStationFlowEditor::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MultiStationFlowEditor::flowCompiled)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (MultiStationFlowEditor::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MultiStationFlowEditor::flowExecuted)) {
                *result = 1;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject MultiStationFlowEditor::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_MultiStationFlowEditor.data,
    qt_meta_data_MultiStationFlowEditor,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MultiStationFlowEditor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MultiStationFlowEditor::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MultiStationFlowEditor.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int MultiStationFlowEditor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 9;
    }
    return _id;
}

// SIGNAL 0
void MultiStationFlowEditor::flowCompiled()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void MultiStationFlowEditor::flowExecuted()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
