#ifndef NODEREGISTRY_H
#define NODEREGISTRY_H

#include <memory>

namespace QtNodes {
class DataModelRegistry;
}

/// 创建所有 Node 模型的注册表。
/// 模板实例化被隔离在此文件中，不污染调用方。
std::shared_ptr<QtNodes::DataModelRegistry> createNodeRegistry();

#endif // NODEREGISTRY_H
