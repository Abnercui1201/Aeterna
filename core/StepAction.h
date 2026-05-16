#ifndef STEPACTION_H
#define STEPACTION_H

#include <QString>
#include <QVariant>
#include <QList>
#include <QJsonObject>
#include <QJsonArray>

enum class StepType {
    AbsoluteMove,
    RelativeMove,
    Jog,
    Wait,
    IOOutput,
    CheckInput,
    LineInterpolation,
    ArcInterpolation
};

struct StepAction {
    int id;
    QString name;
    StepType type;
    int axis;
    double target;
    double velocity;
    int delayMs;
    bool skipIfError;
    
    QList<int> multiAxis;
    QList<double> multiTarget;
    int coordSystem;
    int arcDir;
    double arcRadius;
    
    StepAction() : id(0), type(StepType::AbsoluteMove), axis(0), 
                  target(0), velocity(1000), delayMs(0), skipIfError(false),
                  coordSystem(0), arcDir(0), arcRadius(0) {}

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["id"] = id;
        obj["name"] = name;
        obj["type"] = static_cast<int>(type);
        obj["axis"] = axis;
        obj["target"] = target;
        obj["velocity"] = velocity;
        obj["delayMs"] = delayMs;
        obj["skipIfError"] = skipIfError;
        obj["coordSystem"] = coordSystem;
        obj["arcDir"] = arcDir;
        obj["arcRadius"] = arcRadius;
        
        QJsonArray axisArr, targetArr;
        for (int a : multiAxis) axisArr.append(a);
        for (double t : multiTarget) targetArr.append(t);
        obj["multiAxis"] = axisArr;
        obj["multiTarget"] = targetArr;
        
        return obj;
    }

    static StepAction fromJson(const QJsonObject& obj) {
        StepAction step;
        step.id = obj["id"].toInt();
        step.name = obj["name"].toString();
        step.type = static_cast<StepType>(obj["type"].toInt());
        step.axis = obj["axis"].toInt();
        step.target = obj["target"].toDouble();
        step.velocity = obj["velocity"].toDouble();
        step.delayMs = obj["delayMs"].toInt();
        step.skipIfError = obj["skipIfError"].toBool();
        step.coordSystem = obj["coordSystem"].toInt(0);
        step.arcDir = obj["arcDir"].toInt(0);
        step.arcRadius = obj["arcRadius"].toDouble(0);
        
        QJsonArray axisArr = obj["multiAxis"].toArray();
        QJsonArray targetArr = obj["multiTarget"].toArray();
        for (int i = 0; i < axisArr.size(); ++i) {
            step.multiAxis.append(axisArr[i].toInt());
            if (i < targetArr.size()) {
                step.multiTarget.append(targetArr[i].toDouble());
            }
        }
        
        return step;
    }
};

#endif // STEPACTION_H
