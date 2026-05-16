/****************************************************************************
** Meta object code from reading C++ file 'StationTreeWidget.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "ui/StationTreeWidget.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'StationTreeWidget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_StationTreeWidget_t {
    QByteArrayData data[19];
    char stringdata0[251];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_StationTreeWidget_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_StationTreeWidget_t qt_meta_stringdata_StationTreeWidget = {
    {
QT_MOC_LITERAL(0, 0, 17), // "StationTreeWidget"
QT_MOC_LITERAL(1, 18, 12), // "nodeSelected"
QT_MOC_LITERAL(2, 31, 0), // ""
QT_MOC_LITERAL(3, 32, 13), // "FlowTreeNode*"
QT_MOC_LITERAL(4, 46, 4), // "node"
QT_MOC_LITERAL(5, 51, 17), // "nodeDoubleClicked"
QT_MOC_LITERAL(6, 69, 16), // "structureChanged"
QT_MOC_LITERAL(7, 86, 13), // "onItemClicked"
QT_MOC_LITERAL(8, 100, 16), // "QTreeWidgetItem*"
QT_MOC_LITERAL(9, 117, 4), // "item"
QT_MOC_LITERAL(10, 122, 6), // "column"
QT_MOC_LITERAL(11, 129, 19), // "onItemDoubleClicked"
QT_MOC_LITERAL(12, 149, 22), // "onContextMenuRequested"
QT_MOC_LITERAL(13, 172, 3), // "pos"
QT_MOC_LITERAL(14, 176, 17), // "onAddStationGroup"
QT_MOC_LITERAL(15, 194, 12), // "onAddStation"
QT_MOC_LITERAL(16, 207, 17), // "onAddParallelTask"
QT_MOC_LITERAL(17, 225, 12), // "onRemoveNode"
QT_MOC_LITERAL(18, 238, 12) // "onRenameNode"

    },
    "StationTreeWidget\0nodeSelected\0\0"
    "FlowTreeNode*\0node\0nodeDoubleClicked\0"
    "structureChanged\0onItemClicked\0"
    "QTreeWidgetItem*\0item\0column\0"
    "onItemDoubleClicked\0onContextMenuRequested\0"
    "pos\0onAddStationGroup\0onAddStation\0"
    "onAddParallelTask\0onRemoveNode\0"
    "onRenameNode"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_StationTreeWidget[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      11,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   69,    2, 0x06 /* Public */,
       5,    1,   72,    2, 0x06 /* Public */,
       6,    0,   75,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       7,    2,   76,    2, 0x0a /* Public */,
      11,    2,   81,    2, 0x0a /* Public */,
      12,    1,   86,    2, 0x0a /* Public */,
      14,    0,   89,    2, 0x0a /* Public */,
      15,    0,   90,    2, 0x0a /* Public */,
      16,    0,   91,    2, 0x0a /* Public */,
      17,    0,   92,    2, 0x0a /* Public */,
      18,    0,   93,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 8, QMetaType::Int,    9,   10,
    QMetaType::Void, 0x80000000 | 8, QMetaType::Int,    9,   10,
    QMetaType::Void, QMetaType::QPoint,   13,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void StationTreeWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<StationTreeWidget *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->nodeSelected((*reinterpret_cast< FlowTreeNode*(*)>(_a[1]))); break;
        case 1: _t->nodeDoubleClicked((*reinterpret_cast< FlowTreeNode*(*)>(_a[1]))); break;
        case 2: _t->structureChanged(); break;
        case 3: _t->onItemClicked((*reinterpret_cast< QTreeWidgetItem*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 4: _t->onItemDoubleClicked((*reinterpret_cast< QTreeWidgetItem*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 5: _t->onContextMenuRequested((*reinterpret_cast< const QPoint(*)>(_a[1]))); break;
        case 6: _t->onAddStationGroup(); break;
        case 7: _t->onAddStation(); break;
        case 8: _t->onAddParallelTask(); break;
        case 9: _t->onRemoveNode(); break;
        case 10: _t->onRenameNode(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (StationTreeWidget::*)(FlowTreeNode * );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationTreeWidget::nodeSelected)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (StationTreeWidget::*)(FlowTreeNode * );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationTreeWidget::nodeDoubleClicked)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (StationTreeWidget::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&StationTreeWidget::structureChanged)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject StationTreeWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_StationTreeWidget.data,
    qt_meta_data_StationTreeWidget,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *StationTreeWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StationTreeWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_StationTreeWidget.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int StationTreeWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 11;
    }
    return _id;
}

// SIGNAL 0
void StationTreeWidget::nodeSelected(FlowTreeNode * _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void StationTreeWidget::nodeDoubleClicked(FlowTreeNode * _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void StationTreeWidget::structureChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
