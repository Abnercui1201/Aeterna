#include "VariableResolver.h"
#include "FixedParamTable.h"
#include "AtomicChannelTable.h"
#include "RecipeManager.h"
#include <QRegularExpression>
#include <cmath>

void VariableResolver::bindStation(const QString& stationName,
                                    const QJsonObject& stationDef,
                                    FixedParamTable<64>* paramTable,
                                    const QMap<QString, ChannelSlot*>& channels,
                                    RecipeManager* recipeMgr)
{
    m_stationName = stationName;
    m_stationDef  = stationDef;
    m_paramTable  = paramTable;
    m_channels    = channels;
    m_recipeMgr   = recipeMgr;
}

bool VariableResolver::hasVariable(const QString& str)
{
    return str.startsWith('$');
}

bool VariableResolver::isVariable(const QString& str)
{
    return str.startsWith('$');
}

ResolvedVar VariableResolver::parse(const QString& expr) const
{
    ResolvedVar result;
    result.rawValue = expr;
    result.name = expr;

    if (!expr.startsWith('$')) {
        result.scope = VarScope::Literal;
        result.valid = true;
        return result;
    }

    QString var = expr.mid(1);

    // $param.xxx
    if (var.startsWith("param.")) {
        result.scope = VarScope::Param;
        result.name = var.mid(6);
        if (m_paramTable) {
            int idx = m_paramTable->findIndex(result.name.toUtf8().constData());
            if (idx >= 0) {
                result.rawValue = m_paramTable->get(idx);
                result.valid = true;
            }
        }
        return result;
    }

    // $Recipe.xxx
    if (var.startsWith("Recipe.")) {
        result.scope = VarScope::Recipe;
        result.name = var.mid(7);
        if (m_recipeMgr) {
            QVariant v = m_recipeMgr->getValue(result.name);
            if (v.isValid()) {
                result.rawValue = v;
                result.valid = true;
            }
        }
        return result;
    }

    // $Channel.xxx
    if (var.startsWith("Channel.")) {
        result.scope = VarScope::Channel;
        result.name = var.mid(8);
        if (m_channels.contains(result.name)) {
            ChannelSlot* slot = m_channels.value(result.name);
            if (slot) {
                result.rawValue = slot->readDouble();
                result.valid = true;
            }
        }
        return result;
    }

    // $Global.xxx
    if (var.startsWith("Global.")) {
        result.scope = VarScope::Global;
        result.name = var.mid(7);
        result.valid = true;
        return result;
    }

    return result;
}

double VariableResolver::resolveDouble(const QString& expr, double fallback) const
{
    ResolvedVar var = parse(expr);
    if (!var.valid) return fallback;
    switch (var.scope) {
    case VarScope::Literal: return expr.toDouble();
    case VarScope::Param:
    case VarScope::Recipe:  return var.rawValue.toDouble();
    case VarScope::Channel: return var.rawValue.toDouble();
    default: return fallback;
    }
}

int VariableResolver::resolveInt(const QString& expr, int fallback) const
{
    return static_cast<int>(std::round(resolveDouble(expr, static_cast<double>(fallback))));
}

bool VariableResolver::resolveBool(const QString& expr, bool fallback) const
{
    ResolvedVar var = parse(expr);
    if (!var.valid) return fallback;
    if (var.scope == VarScope::Literal)
        return (expr.compare("true", Qt::CaseInsensitive) == 0 || expr == "1");
    return var.rawValue.toBool();
}

QString VariableResolver::resolveString(const QString& expr, const QString& fallback) const
{
    ResolvedVar var = parse(expr);
    if (!var.valid) return fallback;
    if (var.scope == VarScope::Literal)
        return expr;
    return var.rawValue.toString();
}
