# Spec: S3 Task2 IdleDeviceSpawn

## 目标
实现宠物进入 Idle 状态时的装置放置触发逻辑，在不引入生命周期与点击交互复杂度的前提下，完成生成时机、概率控制、生成冷却、数量上限和基础位置策略。

## 范围
- 宠物进入 Idle 时触发一次装置生成尝试
- 增加生成概率参数，避免每次 Idle 都生成
- 增加生成冷却，避免短时间内连续生成
- 增加活跃装置数量上限
- 定义装置生成位置策略
- 通过统一信号通知后续动画/音效链路

## 非范围
- 装置生命周期倒计时
- 装置点击交互
- 装置渲染与多对象显示
- 宠物放置动作动画
- 装置生成音效实际播放

## 设计原则
- `PetStateMachine` 只负责提供行为时机，不承担装置生成策略
- `WindowManager` 负责顶层连接状态机与装置系统
- `DeviceSystem` 负责生成约束、概率判断、位置计算和装置创建

## 触发时机
- 使用现有 `PetStateMachine::state_changed(State::Idle)` 作为 Idle 进入事件
- 每次从非 Idle 进入 Idle 时，只触发一次生成尝试
- 初始启动进入 Idle 也允许触发一次生成尝试

## 生成约束
### 1. 概率控制
- 新增 Idle 生成概率参数
- 默认建议值：`0.35`
- 每次进入 Idle 时独立判定一次

### 2. 冷却控制
- 新增生成冷却参数
- 默认建议值：`5000 ms`
- 冷却未结束时跳过生成

### 3. 数量上限
- 新增最大活跃装置数参数
- 默认建议值：`30`
- 达到上限时跳过生成

## 位置策略
- 输入：
  - 宠物窗口矩形 `pet_geometry`
  - 当前屏幕可用区域 `available_area`
- 默认装置尺寸按占位值处理：`72 x 72`
- 放置优先级：
  1. 宠物右侧，保持小间距
  2. 若右侧越界，则尝试宠物左侧
  3. 若左右都不理想，则回退为可见区域内的钳制位置
- 目标：
  - 不与宠物主体明显重叠
  - 不生成到屏幕可见区域外

## 模块职责
### PetStateMachine
- 保持现有状态切换行为
- 不新增装置策略字段

### WindowManager
- 在 `state_changed(State::Idle)` 时调用 `DeviceSystem`
- 提供宠物窗口位置与屏幕可见区域
- 当前阶段无需渲染装置，仅保留事件接入点

### DeviceSystem
- 新增 Idle 生成策略配置
- 新增 `try_spawn_device_for_idle(...)`
- 内部完成：
  - 冷却判断
  - 数量上限判断
  - 概率判定
  - 位置计算
  - 默认装置创建

## 建议接口
- `void configure_idle_spawn(double probability, int cooldown_ms, int max_active_devices)`
- `QString try_spawn_device_for_idle(const QRect& pet_geometry, const QRect& available_area)`
- `QPoint compute_idle_spawn_position(const QRect& pet_geometry, const QRect& available_area) const`

## 信号约定
- 保留已有：
  - `device_added(const QString& device_id)`
- 新增：
  - `device_spawned(const QString& device_id)`

说明：
- `device_added` 表示通用对象进入系统
- `device_spawned` 表示业务语义上的“Idle 触发放置成功”，后续动画和音效优先监听这个信号

## 默认参数
- 默认装置类型：`default_device`
- 默认初始生命周期：`15000 ms`
- 默认生成概率：`0.35`
- 默认生成冷却：`5000 ms`
- 默认最大活跃数：`30`

## 失败兜底
- 没有可用屏幕信息时，使用宠物窗口附近的本地兜底位置
- 冷却或上限不满足时静默跳过，不报错
- 概率未命中时静默跳过，不报错

## 验收标准
- 宠物进入 Idle 后会触发一次装置生成尝试
- 生成结果同时受概率、冷却、数量上限控制
- 成功生成时装置位置处于屏幕可见区域内
- 生成成功后可通过统一信号观察到装置放置事件
- 当前任务不引入生命周期与点击逻辑，模块职责保持清晰
