# Aeterna Design Philosophy

Aeterna is built for industrial-grade reliability and continuous operation. All architectural decisions must adhere to the following principles:

## Core Values (核心价值观)

### 1. 稳定性优先 (Stability First)
System stability is the absolute highest priority. No feature, optimization, or convenience shall compromise stability.
- **Fail-Safe by Design**: Every component must handle failure gracefully. Unknown states must default to safe states.
- **Predictable Over Clever**: Prefer simple, predictable, and well-tested solutions over complex or "smart" ones.
- **No Silent Failures**: Errors must be detected, logged, and reported. Silent failures that mask problems are unacceptable.
- **Tested Before Deployed**: No code reaches production without thorough testing. Edge cases are not optional.

### 2. 性能需要卓越 (Excellent Performance)
Industrial equipment demands real-time responsiveness and high throughput. Performance is not an afterthought—it is a requirement.
- **Real-Time Responsiveness**: Motion control loops, I/O polling, and emergency stops must meet deterministic timing requirements.
- **Resource Efficiency**: Memory, CPU, and I/O must be used efficiently. Leaks, busy-waits, and unnecessary allocations are bugs.
- **Scalable Architecture**: The system must handle increased load (more axes, faster cycles, more data) without degradation.
- **Measure, Don't Guess**: Performance decisions must be backed by profiling and measurement, not assumptions.

### 3. 操作性是根本 (Operability is Fundamental)
The system exists to serve operators and engineers. If it cannot be operated effectively, it has failed its purpose.
- **Clear Feedback**: Operators must always know the system state, what it is doing, and why. Ambiguity causes errors.
- **Intuitive Controls**: Common operations must be simple. Complex operations must be guided, not hidden.
- **Recovery Over Restart**: Operators must be able to recover from errors without full system restarts whenever possible.
- **Documentation as Code**: Configuration, sequences, and parameters must be human-readable and version-controllable.

### 4. 物理第一性原理 (First Principles of Physics)
All software design and implementation must be grounded in the physical laws governing the real world. Arbitrary definitions and unfounded assumptions are strictly prohibited.
- **Physics Over Convenience**: Motion profiles, timing, and control logic must respect physical constraints (inertia, acceleration limits, mechanical resonance, signal propagation). Software cannot override physics.
- **First Principles Reasoning**: When designing a feature, start from the fundamental physical behavior of the system (motors, sensors, actuators, materials) and derive the software model from there. Do not copy-paste patterns without understanding the underlying physics.
- **No Arbitrary Magic Numbers**: Every constant, threshold, and timeout must have a physical or engineering justification. Magic numbers without derivation are bugs waiting to happen.
- **Respect Hardware Limits**: Software must enforce, not ignore, the physical limits of the hardware (max velocity, torque, temperature, voltage). Bypassing limits for "convenience" is a stability violation.
- **Model Reality Accurately**: State machines, data structures, and APIs must map directly to physical entities and their behaviors. Abstractions that obscure physical reality lead to incorrect implementations.

---

## Architectural Principles

## 1. Zero-Downtime Operation (Non-Stop Core)
The equipment must not stop due to software lifecycle events.
- **Hot Software Restart**: A software crash or intentional restart must not stop active motion or reset hardware states (valves, motors). When the application restarts, it must "re-attach" to the existing hardware state and continue monitoring without interference.
- **Hardware-Software Decoupling**: The low-level motion controllers (DLLs/FPGA) should maintain their state independently of the application process.

## 2. Online Modification (Live Tuning)
Configuration and logic changes must be applicable while the production line is running.
- **Hot Param Modification**: Changing PID, speed, or sequence parameters must take effect immediately without requiring a software restart or a "Stop -> Start" cycle, unless physically unsafe.
- **Hot-Pluggable Logic**: Plugins and step sequences should be swappable or re-loadable at runtime.

## 3. Graceful Degradation (Safe Failover)
If a critical component fails (e.g., a hardware plugin becomes unresponsive), the system must transition to a safe state (e.g., Simulation or Controlled Stop) rather than crashing or leaving hardware in an undefined state.

## 4. Hardware Transparency
The UI and services must always reflect the *actual* state of the hardware, ensuring the operator has a "Single Source of Truth" even during service transitions.

## 5. UI Never Freezes (界面永不卡顿)
The user interface must remain responsive at all times, regardless of system load or hardware communication delays.
- **No Blocking on UI Thread**: Any operation that may block (I/O, hardware communication, network requests, database queries) must be executed off the main thread. The UI thread is exclusively for rendering and user input handling.
- **Asynchronous by Default**: All long-running operations must use async patterns (signals/slots with queued connections, QTimer polling, or worker threads). The UI should display loading/progress states rather than freezing.
- **Fixed-Rate UI Refresh**: UI state updates must be driven by a fixed-rate timer (e.g., 10Hz polling) rather than event-driven blocking calls. This ensures consistent frame rates and prevents UI stutter.
- **Decoupled Data Flow**: Hardware data acquisition and UI rendering must be decoupled. Use a shared state buffer that the UI reads from without waiting for fresh data.

## 6. Thread Lock Management (线程锁管理)
Thread synchronization primitives must be strictly controlled to prevent deadlocks, priority inversion, and performance degradation caused by inconsistent developer practices.
- **Lock Minimization**: Minimize the use of mutexes and locks. Prefer lock-free data structures (atomic operations, ring buffers, message queues) where possible.
- **Centralized Lock Policy**: All lock usage must follow a unified pattern defined by the framework. Individual modules must not introduce ad-hoc locking strategies. Use `ThreadManager` or equivalent framework components for thread coordination.
- **No Nested Locks**: Nested locking (acquiring a lock while holding another) is strictly prohibited. If multiple resources must be protected, use a single coarse-grained lock or redesign the data flow.
- **Lock Scope Discipline**: Lock acquisition and release must be scoped (RAII pattern). Manual lock/unlock pairs are forbidden to prevent leaks on exception paths.
- **Skill-Level Safety**: The architecture must protect against issues caused by varying developer expertise. Framework-level abstractions should hide threading complexity. When direct lock usage is unavoidable, it must be reviewed and documented.
- **Timeout Enforcement**: All lock acquisitions must have a timeout. Indefinite blocking on a lock is a bug and must be detected and reported.

## 7. 化繁为简 (Keep It Simple)
Complexity is the enemy of reliability. When simple and complex approaches both achieve the goal, always choose the simple one.
- **底层逻辑正确即可 (Correct Bottom Logic)**: Focus on getting the fundamental logic right. Do not add abstraction layers, design patterns, or indirections that don't directly serve correctness.
- **Simple Syntax**: Prefer straightforward, readable code. Avoid complex template metaprogramming, excessive inheritance hierarchies, or obscure language features.
- **Simple Pointer Usage**: Use plain pointers or references where possible. Smart pointers (`unique_ptr`/`shared_ptr`) only when ownership semantics are genuinely needed. `new`/`delete` are acceptable in well-scoped contexts. The simplest pointer that works is the right choice.
- **Minimum Viable Abstraction**: One level of indirection is enough. Do not wrap a wrapper. Do not create an interface for a single implementation unless plugin architecture demands it.
- **Obvious > Clever**: Code that a junior developer can understand in one reading is better than code that impresses a senior developer.

## 8. 解耦 (Decoupling)
Loose coupling is the foundation of maintainability. Every module must be independently testable, replaceable, and understandable without reading the entire codebase.
- **模块独立测试 (Independent Testability)**: Each module must be testable in isolation. UI must run without hardware. Hardware plugin must compile and test without UI. State machine logic must be verifiable without active motion.
- **功能独立替换 (Replaceable Components)**: Any module must be swappable without cascading changes to other modules. Changing the alarm UI must not touch the FlowExecutor. Upgrading the recipe format must not affect the motion engine.
- **接口驱动 (Interface-Driven)**: Modules communicate through well-defined interfaces, not through knowledge of each other's internals. A module's implementation details are its own business.
- **单向依赖 (Unidirectional Dependency)**: High-level modules depend on low-level interfaces, never the reverse. The FlowExecutor depends on IMotionEngine; IMotionEngine must never know FlowExecutor exists.
- **数据通道解耦 (Data Channel Isolation)**: Data producers and consumers are connected through channels (Ring Buffer / SignalChannel), not through direct coupling. Producer never waits for consumer; consumer never blocks producer.

## 9. MVC 模式解耦 (Model-View-Controller Decoupling)
The MVC pattern is adopted as the primary architectural pattern for separating concerns between data, presentation, and control logic. In an industrial control system, MVC is not merely a UI pattern—it is the structural guarantee that business logic (motion control, flow execution, state machines) remains independent of how it is displayed or triggered.
- **Model = 业务真相 (Model is the Source of Truth)**: The Model represents the actual state of the industrial process—axis positions, station states, flow execution progress, alarm conditions, recipe parameters. Models own the data and the business rules. They have zero knowledge of how the data is rendered or what user actions triggered the change. A `StationStateManager` is a Model. A `FixedParamTable` is a Model. The `AtomicChannelTable` is a Model. Models must be testable without any UI or Controller present.
- **View = 状态呈现 (View is the State Projection)**: The View reads Model state and renders it for the operator. Views are passive observers—they never modify Model state directly. A `StatusManagerWidget` reads `SystemStateManager` and displays PackML states. An `OscilloscopeWidget` reads `SPSCRingBuffer` and plots trajectories. An `AlarmPanelWidget` reads `AlarmManager` and shows active alarms. Views may cache or buffer Model data for rendering performance, but they must never be the authoritative source. If the View crashes, the Model must continue operating correctly.
- **Controller = 意图翻译 (Controller is the Intent Translator)**: The Controller receives operator intent (button clicks, parameter edits, flow commands) and translates it into Model operations. A `FlowEditorWidget` (as Controller) takes a drawn graph and invokes `FlowCompiler::compile()` then `StationGroupExecutor::loadFlowForStation()`. A manual control panel (as Controller) takes a "Jog+" press and calls `IMotionEngine::moveJog()`. Controllers depend on Model interfaces; they never contain business logic themselves. If the business rule changes (e.g., jog requires servo-on check), the change belongs in the Model, not the Controller.
- **严格单向数据流 (Strict Unidirectional Data Flow)**: `Controller → Model → View`. The Controller modifies the Model. The Model emits signals (Qt signals, Ring Buffer updates, atomic state changes). The View observes and renders. The View never calls the Controller. The Controller never calls the View. This eliminates circular dependencies and makes the data flow traceable. If a View needs to trigger an action (e.g., a button in a status panel), that button's signal connects to a Controller slot, not to the Model directly.
- **ServiceBus 作为 MVC 胶水 (ServiceBus as MVC Glue)**: The ServiceBus serves as the dependency injection container that connects MVC triads. Models are registered as services. Controllers obtain Model references from ServiceBus. Views obtain Model references from ServiceBus. This eliminates direct construction dependencies between MVC components and enables hot-swapping (e.g., replacing a SimulationEngine with a LeadshineEthercat engine without touching any View or Controller code).
- **MVC 边界对齐物理边界 (MVC Boundaries Align with Physical Boundaries)**: Each physical station is one MVC triad. The "取料工位" has its own Model (`StationStateManager` + `FixedParamTable`), its own View (`StationDashboardWidget`), and its own Controller (`FlowExecutor` + manual control handlers). Cross-station communication goes through `AtomicChannelTable` (Model-to-Model), never through View or Controller. This ensures that adding or removing a station does not require changes to other stations' MVC components.
- **拒绝胖控制器 (No Fat Controllers)**: A Controller must only translate intent. If a Controller contains logic like "if axis position > limit then stop", that logic belongs in the Model. Fat Controllers are the most common MVC violation in industrial software—they turn the Controller into a second Model, creating hidden business rules that are impossible to test in isolation. Rule of thumb: if you can write a unit test for a piece of logic without a UI, it belongs in the Model.
