# Aeterna V5 — 设备生命周期与所有权设计

> 核心问题：业务层持有抽象设备类（ServoAxis等）的指针/引用，
> 设备类由 DeviceList 管理。当设备销毁时，业务层如何安全感知？
> 本文分析 5 种方案，选出工业控制场景下的最优解。

---

## 一、问题本质

```
DeviceList (管理所有设备的容器)
├── ServoAxis* m_axis["PickAxis"]    ← 谁拥有这个对象？
├── ServoAxis* m_axis["BondAxis"]    ← 谁负责销毁？
├── Cylinder*  m_cyl["PickCylinder"]
└── ...

DieBonderStation (业务层)
├── ServoAxis* m_pickAxis = &DeviceList::axis("PickAxis")
├── Cylinder*  m_pickCyl  = &DeviceList::cylinder("PickCylinder")
└── 问题：如果 DeviceList 中的设备被移除/销毁，m_pickAxis 变成悬空指针
```

### 1.1 什么时候设备会销毁？

| 场景 | 频率 | 触发原因 |
|------|------|---------|
| **程序退出** | 1次 | 正常析构 |
| **配置热加载** | 偶尔 | hardware-config.json 变更，设备重建 |
| **硬件故障降级** | 偶尔 | 真实卡故障，切换到仿真 |
| **工站动态卸载** | 偶尔 | 插件化工站被卸载 |
| **运行中删除设备** | 极少 | 调试或维护时手动删除 |

### 1.2 为什么不能简单用 shared_ptr？

```
shared_ptr<ServoAxis> 的问题：

1. 性能代价：每次拷贝原子引用计数操作（~5ns），200次/秒高频访问累积
2. 线程安全幻觉：shared_ptr 只保证对象不被销毁，不保证数据安全
3. 生命周期混乱：如果业务层 hold 住 shared_ptr，设备永远不销毁
4. 违反设计哲学#11（化繁为简）：简单指针就够用

工业控制软件的现实：
  - 设备在启动时创建，运行期间几乎不变
  - 不存在 Web 后端那种"请求来了创建、请求走了销毁"的场景
  - 设备数量固定且已知（几台到几十台电机、几十个IO）
```

---

## 二、五种方案对比

### 方案一：静态所有权（推荐 ★★★★★）

```
核心思路：设备在程序启动时创建，程序退出时销毁，运行期间永不销毁

DeviceList 创建设备 → 全程存活 → 程序退出时统一销毁
业务层获取引用 → 永远有效 → 无需关心生命周期
```

| 维度 | 评价 |
|------|------|
| 性能 | 极致——原始指针/引用，零开销 |
| 安全性 | 高——运行期间设备地址不变 |
| 复杂度 | 极低——不需要智能指针 |
| 灵活性 | 低——不支持运行时删除设备 |
| 适用场景 | 生产环境（设备固定不变） |

**结论：99% 的工业控制场景适用此方案。设备就像电机一样，装上去就不再拔。**

### 方案二：Qt 对象树（推荐 ★★★★☆）

```
核心思路：利用 QObject 的 parent-child 机制自动管理生命周期

所有设备继承 QObject，parent = DeviceList
DeviceList 销毁时自动 delete 所有子对象
```

| 维度 | 评价 |
|------|------|
| 性能 | 优秀——同原始指针 |
| 安全性 | 中——Qt 自动删除，但销毁时机由 parent 控制 |
| 复杂度 | 低——Qt 内置机制 |
| 灵活性 | 中——支持动态添加/删除（parent→deleteLater） |
| 适用场景 | Qt 项目（本项目就是 Qt） |

### 方案三：ID 间接寻址（备选 ★★★☆☆）

```
核心思路：业务层不直接持有指针，持有 ID，每次使用时通过 DeviceList 查找

m_pickAxisId = "PickAxis"   ← 持有字符串ID
DeviceList::axis("PickAxis").moveTo(120)   ← 每次查表
```

| 维度 | 评价 |
|------|------|
| 性能 | 中——每次查表（QMap::find ~100ns） |
| 安全性 | 高——设备被删除后查表返回 null |
| 复杂度 | 中——需要 null 检查 |
| 灵活性 | 高——支持运行时增删设备 |
| 适用场景 | 设备频繁变化、插件架构 |

### 方案四：QWeakPointer 观察（不推荐 ★★☆☆☆）

```
DeviceList 持有 QSharedPointer<ServoAxis>
业务层持有 QWeakPointer<ServoAxis>
使用时 lock() 提升为 shared_ptr，检查是否有效
```

| 维度 | 评价 |
|------|------|
| 性能 | 差——原子引用计数 + lock 开销 |
| 安全性 | 高——自动检测销毁 |
| 复杂度 | 高——业务代码每次都要 lock + 检查 |
| 灵活性 | 高 |
| 适用场景 | 非工业场景 |

### 方案五：句柄 + 代际号（过度设计 ★☆☆☆☆）

```
struct DeviceHandle { uint32_t index; uint32_t generation; };
每次使用：DeviceList::resolve(handle) → 检查代际号
```

| 维度 | 评价 |
|------|------|
| 性能 | 中 |
| 安全性 | 极高 |
| 复杂度 | 极高 |
| 灵活性 | 极高 |
| 适用场景 | 游戏引擎（ECS架构） |

---

## 三、最终方案：静态所有权 + Qt 对象树

### 3.1 设计决策

```
选择：方案一（静态所有权）+ 方案二（Qt对象树作为兜底）

理由：
1. 工业设备在运行期间不变化——电机不会自己拔掉
2. 热加载场景通过"暂停→重建→恢复"处理，不是真"热"
3. 原始指针/引用性能最优，符合设计哲学#11
4. Qt 对象树提供安全兜底——即使忘了手动 delete 也不会泄漏
5. 代码最简单，初级工程师也能理解
```

### 3.2 完整生命周期

```
                    启动阶段                         运行阶段                    关闭阶段
                    ────────                         ────────                    ────────

    main.cpp
      │
      ├─ 1. 加载 hardware-config.json
      │
      ├─ 2. 创建 IOMap
      │     ioMap.configure(axisCount, dioCount, ...)
      │
      ├─ 3. 创建 DeviceList（parent = nullptr）
      │     DeviceList 继承 QObject
      │
      ├─ 4. DeviceList.loadConfig(device-config.json, &ioMap)
      │     │
      │     ├─ new ServoAxis("PickAxis", &ioMap, 0, parent=DeviceList)
      │     │  → Qt 对象树：DeviceList 是 parent
      │     │  → ServoAxis 内部存储 ioMap 指针 + axisId
      │     │
      │     ├─ new ServoAxis("BondAxis", &ioMap, 1, parent=DeviceList)
      │     ├─ new DigitalOutput("PickVacuum", &ioMap, 0, 0, parent=DeviceList)
      │     ├─ new Cylinder("PickCylinder", valve, sensor1, sensor2, parent=DeviceList)
      │     └─ ...（所有设备创建完毕，地址固定）
      │
      ├─ 5. 工站初始化
      │     DieBonderStation::onInitialize()
      │       m_pickAxis = &DeviceList::axis("PickAxis")  ← 获取引用
      │       m_pickCyl  = &DeviceList::cylinder("PickCylinder")
      │     ↑ 此时设备地址已经固定，运行期间不变
      │
      ├─ 6. 进入运行循环（数小时/数天）
      │     │
      │     │  m_pickAxis->moveTo(120.5);     ← 指针永远有效
      │     │  m_pickAxis->isInPosition();    ← 指针永远有效
      │     │  m_pickCyl->extend();           ← 指针永远有效
      │     │  （不需要检查 null，不需要 weak_ptr）
      │     │
      │     └─ [偶尔] 配置热加载
      │          ├─ 暂停所有工站（station.pause()）
      │          ├─ DeviceList 重建设备（先 deleteLater 旧的，再 new 新的）
      │          ├─ 工站重新 onInitialize()（获取新的指针）
      │          └─ 恢复工站（station.resume()）
      │
      └─ 7. 程序退出
            ├─ DeviceList 的析构函数被调用
            │  Qt 对象树自动 delete 所有子对象（所有 ServoAxis 等）
            └─ 释放完毕
```

### 3.3 所有权规则

```
┌──────────────────────────────────────────────────┐
│                所有权层次                          │
│                                                  │
│  main.cpp / Application                          │
│    拥有 DeviceList（栈对象或成员）                 │
│                                                  │
│  DeviceList : QObject                            │
│    拥有所有抽象设备（QObject parent-child）        │
│    ├── ServoAxis ("PickAxis")                    │
│    ├── ServoAxis ("BondAxis")                    │
│    ├── DigitalOutput ("PickVacuum")              │
│    ├── DigitalInput ("PickSensor")              │
│    └── Cylinder ("PickCylinder")                │
│                                                  │
│  StationBase / DieBonderStation                  │
│    不拥有设备——只持有引用（借用）                 │
│    ServoAxis* m_pickAxis;  ← 非拥有指针           │
│    Cylinder*  m_pickCyl;   ← 非拥有指针           │
│                                                  │
│  IOMap                                           │
│    不拥有设备——被设备引用（数据源）               │
└──────────────────────────────────────────────────┘

规则：
1. DeviceList 是设备的唯一拥有者
2. 业务层只"借用"——持有非拥有指针
3. 设备的生命周期 = DeviceList 的生命周期
4. DeviceList 的生命周期 = Application 的生命周期
5. 业务层不允许 delete 设备
6. 业务层不允许创建设备
```

### 3.4 为什么业务层不需要检查 null？

```
因为设备的创建在工站初始化之前完成：

时间线：
  T1: DeviceList.loadConfig()     ← 设备创建
  T2: Station.onInitialize()      ← 获取指针
  T3: Station 运行                ← 使用指针
  T4: Station.stop()              ← 停止使用
  T5: DeviceList 析构              ← 设备销毁

T2~T4 之间设备地址永远有效，不需要 null 检查。
T4 之后工站不再访问设备。
T5 时设备销毁，但此时已经没有代码会访问它们。
```

---

## 四、热加载场景的处理

### 4.1 问题

```
热加载时设备被销毁重建，但工站还持有旧指针——悬空！
```

### 4.2 解决方案：暂停→重建→重新初始化

```
热加载流程（安全的）：

Step 1: 暂停所有工站
  for each station:
    station->pause()
    // 工站停止执行 onExecuteScan()，不再访问设备

Step 2: 重建设备
  deviceList->reload(newConfig)
  // 内部：deleteLater 旧设备 → new 新设备
  // 此时新设备的地址和旧设备不同

Step 3: 通知工站重新获取指针
  for each station:
    station->onDevicesChanged()  // 新的回调
    // 工站内部：m_pickAxis = &DeviceList::axis("PickAxis")

Step 4: 恢复工站
  for each station:
    station->resume()
```

### 4.3 设备变更通知

```cpp
/// 设备变更信号——DeviceList 发出，工站接收
class DeviceList : public QObject {
signals:
    void devicesAboutToBeDestroyed();   // Step 2 之前
    void devicesRecreated();              // Step 3 触发
};

// 工站连接信号
connect(&deviceList, &DeviceList::devicesRecreated,
        this, [this]() {
            // 重新获取所有设备指针
            m_pickAxis = &DeviceList::axis("PickAxis");
            m_pickCyl  = &DeviceList::cylinder("PickCylinder");
        });
```

---

## 五、DeviceList 完整设计

### 5.1 类定义

```cpp
/// DeviceList — 所有抽象设备的管理容器
///
/// 所有权规则：
/// - DeviceList 是所有设备的 parent（Qt 对象树）
/// - 业务层通过 axis("name") 等方法获取非拥有引用
/// - 设备在 loadConfig 时创建，在析构或 reload 时销毁
///
/// 生命周期：
/// - 创建：Application 启动时
/// - 销毁：Application 退出时
/// - 重建：配置热加载时（发出 devicesRecreated 信号）
class DeviceList : public QObject {
    Q_OBJECT
public:
    explicit DeviceList(IOMap* ioMap, QObject* parent = nullptr);
    ~DeviceList();

    // === 加载/重建 ===
    bool loadConfig(const QString& jsonFile);
    bool reload(const QString& jsonFile);   // 热加载

    // === 设备查询（O(1) 哈希查找）===
    // 返回引用，永远不为 null（设备存在时）
    ServoAxis&      axis(const QString& name) const;
    DigitalOutput&  digitalOut(const QString& name) const;
    DigitalInput&   digitalIn(const QString& name) const;
    AnalogChannel&  analog(const QString& name) const;
    Cylinder&       cylinder(const QString& name) const;

    // === 安全查询（返回指针，可能为 null）===
    ServoAxis*      findAxis(const QString& name) const;
    bool            hasAxis(const QString& name) const;

    // === 枚举 ===
    QStringList axisNames() const;
    int totalDevices() const;

signals:
    void devicesAboutToBeDestroyed();
    void devicesRecreated();
    void deviceAdded(const QString& name, const QString& type);

private:
    IOMap* m_ioMap;   // 非拥有引用

    // 设备容器——QObject 对象树自动管理销毁
    // parent = this，析构时 Qt 自动 delete 所有子对象
    QMap<QString, ServoAxis*>      m_axes;
    QMap<QString, DigitalOutput*>  m_douts;
    QMap<QString, DigitalInput*>   m_dins;
    QMap<QString, AnalogChannel*>  m_analogs;
    QMap<QString, Cylinder*>       m_cylinders;

    void clearAll();   // deleteLater 所有设备
};
```

### 5.2 业务层使用模式

```cpp
class DieBonderStation : public StationBase {
protected:
    void onInitialize() override {
        // 获取设备引用——此时设备已创建，地址固定
        // 使用 axis() 而非 findAxis()：如果名字写错，启动时就崩溃（fast-fail）
        m_pickAxis    = &DeviceList::instance().axis("PickAxis");
        m_bondAxis    = &DeviceList::instance().axis("BondAxis");
        m_pickCylinder = &DeviceList::instance().cylinder("PickCylinder");

        // 连接热加载信号
        connect(&DeviceList::instance(), &DeviceList::devicesRecreated,
                this, &DieBonderStation::onDevicesRecreated);
    }

    void onExecuteScan() override {
        // 直接使用——不需要 null 检查
        // m_pickAxis 指针在运行期间永远有效
        m_pickAxis->moveTo(m_targetPos, m_speed);
        if (m_pickAxis->isInPosition()) {
            m_pickCylinder->extend();
        }
    }

private slots:
    void onDevicesRecreated() {
        // 热加载后重新获取指针
        m_pickAxis    = &DeviceList::instance().axis("PickAxis");
        m_bondAxis    = &DeviceList::instance().axis("BondAxis");
        m_pickCylinder = &DeviceList::instance().cylinder("PickCylinder");
    }

private:
    ServoAxis* m_pickAxis;       // 非拥有指针
    ServoAxis* m_bondAxis;       // 非拥有指针
    Cylinder*  m_pickCylinder;   // 非拥有指针
};
```

### 5.3 为什么用 `axis()` 返回引用而非指针？

```cpp
// 返回引用——明确语义："设备一定存在，不可能为 null"
ServoAxis& axis(const QString& name) const;

// 业务层用法：
m_pickAxis = &DeviceList::axis("PickAxis");

// 如果 "PickAxis" 不存在：
//   → axis() 内部调用 qFatal() 立即崩溃
//   → 比返回 null 后在运行时某个不确定时刻崩溃更好
//   → 符合设计哲学#1（稳定性优先）：Fail-Fast，启动时就暴露配置错误

// 对比 findAxis() 返回指针——用于"可选设备"场景
ServoAxis* ptr = DeviceList::findAxis("OptionalAxis");
if (ptr) { ptr->moveTo(120); }
```

---

## 六、所有权关系图

```
┌─ Application ───────────────────────────────────────────────────┐
│                                                                 │
│  ┌─ DeviceList : QObject ───────────────────────────────────┐  │
│  │  (拥有以下所有设备)                                       │  │
│  │                                                          │  │
│  │  m_axes:                                                  │  │
│  │    "PickAxis"  → ServoAxis*  ←─ parent: DeviceList       │  │
│  │    "BondAxis"  → ServoAxis*  ←─ parent: DeviceList       │  │
│  │                                                          │  │
│  │  m_cylinders:                                             │  │
│  │    "PickCylinder" → Cylinder* ←─ parent: DeviceList      │  │
│  │                                                          │  │
│  │  m_ioMap: IOMap*  ←── 非拥有引用                          │  │
│  └──────────────────────────────────────────────────────────┘  │
│         ↑                                                       │
│         │ 非拥有引用（借用）                                     │
│         │                                                       │
│  ┌─ DieBonderStation : StationBase ─────────────────────────┐  │
│  │  m_pickAxis: ServoAxis*   ←── 非拥有                      │  │
│  │  m_bondAxis: ServoAxis*   ←── 非拥有                      │  │
│  │  m_pickCyl:   Cylinder*   ←── 非拥有                      │  │
│  │                                                          │  │
│  │  // 这些指针在运行期间永远有效                              │  │
│  │  // 因为 DeviceList 的生命周期 >= Station 的生命周期       │  │
│  └──────────────────────────────────────────────────────────┘  │
│                                                                 │
│  ┌─ IOMap ──────────────────────────────────────────────────┐  │
│  │  // 被所有设备引用，但不拥有设备                           │  │
│  │  // 生命周期：与 Application 相同                          │  │
│  └──────────────────────────────────────────────────────────┘  │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘

销毁顺序（C++ 栈展开规则）：
  1. Application 析构
  2. Station 先析构（停止访问设备指针）
  3. DeviceList 析构 → Qt 自动 delete 所有子设备
  4. IOMap 析构

关键：Station 在 DeviceList 之前析构——保证 Station 不会访问已销毁的设备
```

---

## 七、与设计哲学的对齐

| 原则 | 对齐方式 |
|------|---------|
| **#1 稳定性优先** | Fail-Fast——配置错误在启动时崩溃，不在运行时崩溃 |
| **#11 化繁为简** | 原始指针 + Qt 对象树，不用智能指针 |
| **#11 简单指针** | 非拥有指针在运行期间永远有效 |
| **#12 解耦** | 工站不知道设备的创建/销毁，只借用 |
| **#5 零停机** | 热加载通过暂停→重建→恢复实现 |
| **#6 在线修改** | reload(config) + devicesRecreated 信号 |

---

## 八、总结对比

| 问题 | 答案 |
|------|------|
| 谁拥有设备？ | DeviceList（唯一拥有者） |
| 业务层持有什么？ | 非拥有指针（借用） |
| 什么时候设备销毁？ | DeviceList 析构时（=程序退出时） |
| 业务层怎么知道设备销毁了？ | 不需要知道——设备的生命周期比工站长 |
| 运行期间设备地址变吗？ | 不变——静态所有权，地址固定 |
| 热加载怎么处理？ | 暂停→重建→重新初始化→恢复 |
| 需要 shared_ptr 吗？ | 不需要——增加复杂度无实际收益 |
| 需要 null 检查吗？ | 不需要——启动时验证，运行期间永远有效 |
