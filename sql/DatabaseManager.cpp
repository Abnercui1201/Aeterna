#include "DatabaseManager.h"

// 由于这是一个纯虚接口类，实现文件很简单，主要用于注册Qt的元对象系统

// 注册DBType为Qt元类型
static int dbTypeMetaTypeId = qRegisterMetaType<DBType>("DBType");
static int columnDefMetaTypeId = qRegisterMetaType<ColumnDef>("ColumnDef"); 