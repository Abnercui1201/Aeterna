#pragma once

#include <QString>
#include <QByteArray>
#include <QDateTime>
#include <QVector>

/**
 * @brief 气缸命令构建器
 * 
 * 命令格式：
 * 单个命令：Cmd_,类型描述_,命令地址_,命令参数1_,命令参数2\r\n
 * 多个命令：MULTICmd_,类型1_,地址1_,参数1_,参数2\r\nCmd_,类型2_,地址2_,参数1_,参数2\r\n
 */
class CylinderCommandBuilder
{
public:
    // 命令分隔符常量
    static constexpr const char* CMD_SEPARATOR = "_,";      // 字段分隔符
    static constexpr const char* CMD_TERMINATOR = "\r\n";   // 命令结束符
    static constexpr const char* CMD_PREFIX = "Cmd";        // 命令前缀
    static constexpr const char* MULTI_PREFIX = "MULTI";    // 批量命令前缀
    
    // 命令类型
    enum CmdType {
        CYLINDER_FORWARD,   // 气缸前进
        CYLINDER_BACKWARD,  // 气缸后退
        CYLINDER_STOP,      // 气缸停止
        SENSOR_QUERY,       // 传感器查询
        STATUS_QUERY        // 状态查询
    };
    
    /**
     * @brief 单个命令结构（支持可变参数）
     */
    struct Command {
        QString typeDescr;          // 类型描述，如 "CYL_FWD", "CYL_BACK"
        QString address;            // 命令地址，如 "1", "2"
        QStringList params;         // 命令参数列表（可变数量）
        
        Command() = default;
        
        // 主构造函数：支持参数列表（使用默认参数）
        explicit Command(const QString &type, const QString &addr = QString(), const QStringList &paramList = QStringList())
            : typeDescr(type), address(addr), params(paramList) {}
        
        // 添加参数
        void addParam(const QString &param) {
            params.append(param);
        }
        
        // 获取参数数量
        int paramCount() const {
            return params.size();
        }
        
        // 静态工厂方法：创建带多个参数的命令
        static Command create(const QString &type, const QString &addr, 
                            const QString &p1, const QString &p2 = QString(), 
                            const QString &p3 = QString(), const QString &p4 = QString()) {
            Command cmd(type, addr);
            if (!p1.isEmpty()) cmd.addParam(p1);
            if (!p2.isEmpty()) cmd.addParam(p2);
            if (!p3.isEmpty()) cmd.addParam(p3);
            if (!p4.isEmpty()) cmd.addParam(p4);
            return cmd;
        }
    };
    
    CylinderCommandBuilder() = default;
    
    /**
     * @brief 构建单个气缸前进命令（无参数）
     * @param cylinderId 气缸ID（1-based）
     * @return 命令字节数组
     */
    static QByteArray buildCylinderForward(int cylinderId)
    {
        Command cmd("CYL_FWD", QString::number(cylinderId));
        return buildSingleCommand(cmd);
    }
    
    /**
     * @brief 构建单个气缸前进命令（带参数列表）
     * @param cylinderId 气缸ID（1-based）
     * @param params 参数列表（可变数量）
     * @return 命令字节数组
     */
    static QByteArray buildCylinderForward(int cylinderId, const QStringList &params)
    {
        Command cmd("CYL_FWD", QString::number(cylinderId), params);
        return buildSingleCommand(cmd);
    }
    
    /**
     * @brief 构建单个气缸后退命令（无参数）
     * @param cylinderId 气缸ID（1-based）
     * @return 命令字节数组
     */
    static QByteArray buildCylinderBackward(int cylinderId)
    {
        Command cmd("CYL_BACK", QString::number(cylinderId));
        return buildSingleCommand(cmd);
    }
    
    /**
     * @brief 构建单个气缸后退命令（带参数列表）
     * @param cylinderId 气缸ID（1-based）
     * @param params 参数列表（可变数量）
     * @return 命令字节数组
     */
    static QByteArray buildCylinderBackward(int cylinderId, const QStringList &params)
    {
        Command cmd("CYL_BACK", QString::number(cylinderId), params);
        return buildSingleCommand(cmd);
    }
    
    /**
     * @brief 构建单个命令
     * @param cmd 命令结构
     * @return 命令字节数组
     * 
     * 格式：Cmd_,类型描述_,命令地址_,命令参数1_,命令参数2\r\n
     */
    static QByteArray buildSingleCommand(const Command &cmd)
    {
        // 格式：Cmd_,类型描述_,命令地址_,参数1_,参数2_,..._,参数N\r\n
        QString cmdStr = QString("Cmd%1%2%1%3")
            .arg(CMD_SEPARATOR)            // _,
            .arg(cmd.typeDescr)            // 类型描述
            .arg(cmd.address);             // 命令地址
        
        // 追加所有参数（支持可变数量）
        for (const QString &param : cmd.params) {
            cmdStr += CMD_SEPARATOR;
            cmdStr += param;
        }
        
        // 如果没有参数，至少保留一个分隔符（保持格式一致）
        if (cmd.params.isEmpty()) {
            cmdStr += CMD_SEPARATOR;
        }
        
        // 添加命令结束符
        cmdStr += CMD_TERMINATOR;
        
        return cmdStr.toUtf8();
    }
    
    /**
     * @brief 构建批量命令
     * @param commands 命令列表
     * @return 命令字节数组
     * 
     * 格式：MULTICmd_,类型1_,地址1_,参数1_,参数2\r\nCmd_,类型2_,地址2_,参数1_,参数2\r\n
     */
    static QByteArray buildMultiCommand(const QVector<Command> &commands)
    {
        if (commands.isEmpty()) {
            return QByteArray();
        }
        
        QByteArray result;
        
        // 第一个命令前加 MULTI 前缀
        // 格式：MULTICmd_,类型1_,地址1_,参数1_,..._,参数N\r\n
        if (!commands.isEmpty()) {
            const Command &firstCmd = commands[0];
            QString firstCmdStr = QString("MULTICmd%1%2%1%3")
                .arg(CMD_SEPARATOR)            // _,
                .arg(firstCmd.typeDescr)       // 类型描述
                .arg(firstCmd.address);        // 命令地址
            
            // 追加所有参数
            for (const QString &param : firstCmd.params) {
                firstCmdStr += CMD_SEPARATOR;
                firstCmdStr += param;
            }
            
            // 如果没有参数，至少保留一个分隔符
            if (firstCmd.params.isEmpty()) {
                firstCmdStr += CMD_SEPARATOR;
            }
            
            firstCmdStr += CMD_TERMINATOR;
            result.append(firstCmdStr.toUtf8());
        }
        
        // 后续命令正常拼接
        for (int i = 1; i < commands.size(); ++i) {
            result.append(buildSingleCommand(commands[i]));
        }
        
        return result;
    }
    
    /**
     * @brief 构建批量气缸命令（便捷方法）
     * @param cylinderActions 气缸动作列表 {气缸ID, 动作类型}
     * @return 命令字节数组
     * 
     * 示例：
     * QVector<QPair<int, CmdType>> actions = {
     *     {1, CYLINDER_FORWARD},
     *     {2, CYLINDER_BACKWARD},
     *     {3, CYLINDER_FORWARD}
     * };
     */
    static QByteArray buildBatchCylinderCommands(
        const QVector<QPair<int, CmdType>> &cylinderActions)
    {
        QVector<Command> commands;
        
        for (const auto &action : cylinderActions) {
            int cylinderId = action.first;
            CmdType cmdType = action.second;
            
            QString typeDescr;
            switch (cmdType) {
                case CYLINDER_FORWARD:
                    typeDescr = "CYL_FWD";
                    break;
                case CYLINDER_BACKWARD:
                    typeDescr = "CYL_BACK";
                    break;
                case CYLINDER_STOP:
                    typeDescr = "CYL_STOP";
                    break;
                case SENSOR_QUERY:
                    typeDescr = "SENSOR_QRY";
                    break;
                case STATUS_QUERY:
                    typeDescr = "STATUS_QRY";
                    break;
            }
            
            commands.append(Command(typeDescr, QString::number(cylinderId)));
        }
        
        return buildMultiCommand(commands);
    }
    
    /**
     * @brief 解析单个命令字符串（用于测试和调试）
     * @param cmdStr 命令字符串
     * @return 解析后的命令结构
     */
    static Command parseCommand(const QString &cmdStr)
    {
        Command cmd;
        QString cleanStr = cmdStr;
        
        // 移除 MULTI 前缀
        if (cleanStr.startsWith(MULTI_PREFIX)) {
            cleanStr.remove(0, QString(MULTI_PREFIX).length());
        }
        
        // 移除 Cmd 前缀
        if (cleanStr.startsWith(CMD_PREFIX)) {
            cleanStr.remove(0, QString(CMD_PREFIX).length());
        }
        
        // 移除结束符
        cleanStr.replace(CMD_TERMINATOR, "");
        
        // 按分隔符分割
        QStringList parts = cleanStr.split(CMD_SEPARATOR, Qt::SkipEmptyParts);
        
        if (parts.size() >= 1) cmd.typeDescr = parts[0];
        if (parts.size() >= 2) cmd.address = parts[1];
        
        // 所有后续部分都作为参数（支持可变数量）
        for (int i = 2; i < parts.size(); ++i) {
            cmd.params.append(parts[i]);
        }
        
        return cmd;
    }
    
    /**
     * @brief 获取命令分隔符（供外部使用）
     */
    static QString getSeparator() { return CMD_SEPARATOR; }
    
    /**
     * @brief 获取命令结束符（供外部使用）
     */
    static QString getTerminator() { return CMD_TERMINATOR; }
};

