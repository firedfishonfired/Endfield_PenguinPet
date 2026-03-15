# Spec: S3 Task1 DeviceSystemFoundation

## 目标
为 S3 装置系统建立可扩展的基础模型，完成装置数据结构、装置管理模块、状态定义，以及与现有 `WindowManager`、`PetStateMachine`、`AnimationPlayer` 的协作边界设计，为后续装置生成、生命周期、点击交互和动画音效联动提供稳定底座。

## 范围
- 新增装置领域对象 `Device`
- 新增装置管理模块 `DeviceSystem`
- 定义装置状态枚举与基础状态流转约定
- 约定装置资源目录与命名规则
- 约定装置系统与现有模块的职责边界

## 非范围
- Idle 概率触发生成逻辑
- 装置生命周期倒计时实现
- 点击装置延长寿命的交互实现
- 装置多实例渲染优化
- 装置动画资源制作

## 现状约束
- 当前项目已有核心类：`WindowManager`、`PetStateMachine`、`AnimationPlayer`、`DragController`、`AudioManager`、`DialogueBubbleManager`
- 当前项目尚无装置对象与装置管理模块
- 项目规则要求单一职责，避免将装置业务继续堆入 `WindowManager`

## 核心设计
### 1. Device 数据模型
- 新增 `Device` 类，表示单个装置实例
- 建议字段：
  - `device_id`
  - `device_type`
  - `position`
  - `state`
  - `remaining_lifetime_ms`
- `Device` 仅负责表达装置自身状态，不直接处理计时、点击、渲染和资源加载

### 2. Device 状态定义
- 新增 `DeviceState` 枚举，最小集合如下：
  - `Spawn`
  - `Idle`
  - `Interact`
  - `Disappear`
- 本任务只定义状态与合法流转方向，不实现完整状态机逻辑
- 建议流转约束：
  - `Spawn -> Idle`
  - `Idle -> Interact`
  - `Interact -> Idle`
  - `Idle -> Disappear`
  - `Interact -> Disappear`

### 3. DeviceSystem 管理职责
- 新增 `DeviceSystem` 类，负责：
  - 创建装置实例
  - 保存当前活跃装置列表
  - 提供按 id 查询与移除接口
  - 对外暴露装置新增、更新、移除事件
- `DeviceSystem` 不负责：
  - 直接处理鼠标命中检测
  - 直接播放动画或音效
  - 直接控制宠物行为状态

### 4. 与现有模块的职责边界
- `WindowManager`
  - 负责顶层组装与生命周期托管
  - 持有 `DeviceSystem`
  - 接收 `DeviceSystem` 事件并协调 UI / 动画 / 音效接入
- `PetStateMachine`
  - 暂不直接持有装置实例
  - 后续仅负责在合适状态下发出“允许尝试放置装置”的行为信号
- `AnimationPlayer`
  - 继续专注于单组序列帧播放
  - 不在本任务中改造成多对象统一播放器
- `AudioManager`
  - 后续基于装置事件播放音效
  - 本任务中无需接入

## 推荐代码落点
- `src/device/Device.h`
- `src/device/Device.cpp`
- `src/device/DeviceSystem.h`
- `src/device/DeviceSystem.cpp`

说明：
- 新目录 `src/device` 仍属于现有 `src` 结构，不改变项目根目录组织
- 每个类保持单一职责，避免单文件过大

## 对外接口建议
### Device
- `QString device_id() const`
- `QString device_type() const`
- `QPoint position() const`
- `DeviceState state() const`
- `int remaining_lifetime_ms() const`
- `void set_position(const QPoint& position)`
- `void set_state(DeviceState state)`
- `void set_remaining_lifetime_ms(int lifetime_ms)`

### DeviceSystem
- `QString create_device(const QString& device_type, const QPoint& position, int initial_lifetime_ms)`
- `bool remove_device(const QString& device_id)`
- `Device* find_device(const QString& device_id)`
- `QList<Device*> devices() const`
- `void clear()`

## 信号建议
### DeviceSystem signals
- `device_added(const QString& device_id)`
- `device_updated(const QString& device_id)`
- `device_removed(const QString& device_id)`

说明：
- 当前阶段优先保持事件简单，避免过早暴露过多渲染细节
- 如果后续需要减少查找，可再扩展为直接传递只读对象信息

## 资源命名约定
- 根目录：`assets/devices/<device_type>/`
- 子目录：
  - `Spawn`
  - `Idle`
  - `Interact`
  - `Disappear`
- 当前阶段创建默认目录：
  - `assets/devices/default_device/Spawn`
  - `assets/devices/default_device/Idle`
  - `assets/devices/default_device/Interact`
  - `assets/devices/default_device/Disappear`
- 状态前缀约定：
  - `Spawn` -> `SPAWN`
  - `Idle` -> `IDLE`
  - `Interact` -> `INTERACT`
  - `Disappear` -> `DISAPPEAR`
- 帧命名示例：
  - `SPAWN_001.png`
  - `IDLE_001.png`
  - `INTERACT_001.png`
  - `DISAPPEAR_001.png`
- 后续新增装置类型时，沿用相同目录结构和前缀规则

## 实施步骤
1. 创建 `Device` 与 `DeviceState`
2. 创建 `DeviceSystem`，实现装置实例的增删查与列表管理
3. 在 `WindowManager` 中预留 `DeviceSystem` 成员与初始化位置
4. 更新 `CMakeLists.txt`，纳入新模块源码
5. 添加最小测试或验证入口，确认装置对象可创建与销毁

## 失败兜底
- 查找不存在的装置时返回空指针，不崩溃
- 重复移除不存在的装置时返回失败状态，不抛异常
- 后续若资源目录缺失，本阶段不阻塞基础模型构建

## 验收标准
- 能创建并保存至少一个装置实例
- 能按 id 查询并移除装置
- 装置实例可表达类型、位置、状态、生命周期四类基础信息
- `WindowManager` 与 `DeviceSystem` 的职责边界清晰，不把装置业务逻辑塞回窗口类
- 新增文件遵守单一职责，且单文件规模可控

## 后续衔接
- S3 Task2 在本模型上增加 Idle 触发生成策略
- S3 Task3 在本模型上增加生命周期倒计时与消失流转
- S3 Task4 在本模型上增加点击命中检测与交互续时
