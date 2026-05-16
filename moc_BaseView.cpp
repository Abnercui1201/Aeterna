/****************************************************************************
** Meta object code from reading C++ file 'BaseView.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "framework/MVC/BaseView.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'BaseView.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_BaseView_t {
    QByteArrayData data[14];
    char stringdata0[141];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_BaseView_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_BaseView_t qt_meta_stringdata_BaseView = {
    {
QT_MOC_LITERAL(0, 0, 8), // "BaseView"
QT_MOC_LITERAL(1, 9, 10), // "userAction"
QT_MOC_LITERAL(2, 20, 0), // ""
QT_MOC_LITERAL(3, 21, 6), // "action"
QT_MOC_LITERAL(4, 28, 4), // "data"
QT_MOC_LITERAL(5, 33, 9), // "viewEvent"
QT_MOC_LITERAL(6, 43, 5), // "event"
QT_MOC_LITERAL(7, 49, 16), // "handleUserAction"
QT_MOC_LITERAL(8, 66, 15), // "handleViewEvent"
QT_MOC_LITERAL(9, 82, 18), // "onModelDataChanged"
QT_MOC_LITERAL(10, 101, 3), // "key"
QT_MOC_LITERAL(11, 105, 8), // "oldValue"
QT_MOC_LITERAL(12, 114, 8), // "newValue"
QT_MOC_LITERAL(13, 123, 17) // "onAutoUpdateTimer"

    },
    "BaseView\0userAction\0\0action\0data\0"
    "viewEvent\0event\0handleUserAction\0"
    "handleViewEvent\0onModelDataChanged\0"
    "key\0oldValue\0newValue\0onAutoUpdateTimer"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_BaseView[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   64,    2, 0x06 /* Public */,
       1,    1,   69,    2, 0x26 /* Public | MethodCloned */,
       5,    2,   72,    2, 0x06 /* Public */,
       5,    1,   77,    2, 0x26 /* Public | MethodCloned */,

 // slots: name, argc, parameters, tag, flags
       7,    2,   80,    2, 0x09 /* Protected */,
       7,    1,   85,    2, 0x29 /* Protected | MethodCloned */,
       8,    2,   88,    2, 0x09 /* Protected */,
       8,    1,   93,    2, 0x29 /* Protected | MethodCloned */,
       9,    3,   96,    2, 0x08 /* Private */,
      13,    0,  103,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,    3,    4,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,    6,    4,
    QMetaType::Void, QMetaType::QString,    6,

 // slots: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,    3,    4,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,    6,    4,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant, QMetaType::QVariant,   10,   11,   12,
    QMetaType::Void,

       0        // eod
};

void BaseView::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<BaseView *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->userAction((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        case 1: _t->userAction((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->viewEvent((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        case 3: _t->viewEvent((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: _t->handleUserAction((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        case 5: _t->handleUserAction((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 6: _t->handleViewEvent((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        case 7: _t->handleViewEvent((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 8: _t->onModelDataChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2])),(*reinterpret_cast< const QVariant(*)>(_a[3]))); break;
        case 9: _t->onAutoUpdateTimer(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (BaseView::*)(const QString & , const QVariant & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseView::userAction)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (BaseView::*)(const QString & , const QVariant & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BaseView::viewEvent)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject BaseView::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_BaseView.data,
    qt_meta_data_BaseView,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *BaseView::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BaseView::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_BaseView.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int BaseView::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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

// SIGNAL 0
void BaseView::userAction(const QString & _t1, const QVariant & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 2
void BaseView::viewEvent(const QString & _t1, const QVariant & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
