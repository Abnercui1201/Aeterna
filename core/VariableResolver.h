#ifndef VARIABLERESOLVER_H
#define VARIABLERESOLVER_H

#include <QString>
#include <QVariant>
#include <QMap>
#include <QJsonObject>
#include <functional>

// 变量解析引擎：将 $param、$Recipe.xxx、$Channel.xxx 等引用解析为运行时值
//
// 变量语法:
//   $param             → StationDef.parameters.currentValue
//   $Recipe.xxx        → RecipeManager.activeRecipe[xxx]
//   $Channel.xxx       → AtomicChannelTable[xxx].read()
//   $Global.xxx        → SystemStateManager.global[xxx]
//   literal_value      → 原样返回
//
// 使用方式：
//   VariableResolver resolver;
//   resolver.bindStation("Weld_N", stationDef, fixParamTable, channelTable);
//   double pos = resolver.resolveDouble("$param.weldPos");
//   bool ready = resolver.resolveBool("$Channel.tractionReady");

// forward declarations
struct ChannelSlot;
class RecipeManager;

template <size_t MaxParams>
class FixedParamTable;

enum class VarScope {
    Literal,    // 字面量
    Param,      // $param.xxx
    Recipe,     // $Recipe.xxx
    Channel,    // $Channel.xxx
    Global      // $Global.xxx
};

struct ResolvedVar {
    VarScope scope;
    QString   name;          // 变量名（xxx 部分）
    QVariant  rawValue;      // 原始值（Literal 时直接用）
    bool      valid = false;
};

class VariableResolver
{
public:
    VariableResolver() = default;
    ~VariableResolver() = default;

    // 绑定数据源（执行前调用）
    void bindStation(const QString& stationName,
                     const QJsonObject& stationDef,
                     FixedParamTable<64>* paramTable,
                     const QMap<QString, ChannelSlot*>& channels,
                     RecipeManager* recipeMgr = nullptr);

    // 解析单个变量字符串 → 返回解析结果
    ResolvedVar parse(const QString& expr) const;

    // 快捷解析到具体类型
    double   resolveDouble(const QString& expr, double fallback = 0.0) const;
    int      resolveInt(const QString& expr, int fallback = 0) const;
    bool     resolveBool(const QString& expr, bool fallback = false) const;
    QString  resolveString(const QString& expr, const QString& fallback = "") const;

    // // 批量替换字符串中所有 $var 引用
    // QString substitute(const QString& template_str) const;

    // 检查字符串是否包含 $ 变量
    static bool hasVariable(const QString& str);
    // 检查是否是 $ 变量表达式
    static bool isVariable(const QString& str);

private:
    QString    m_stationName;
    QJsonObject m_stationDef;
    FixedParamTable<64>*    m_paramTable = nullptr;
    QMap<QString, ChannelSlot*> m_channels;
    RecipeManager*      m_recipeMgr = nullptr;
};

#endif // VARIABLERESOLVER_H
