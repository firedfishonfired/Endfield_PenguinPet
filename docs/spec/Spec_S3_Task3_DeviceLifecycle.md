# Spec: S3 Task3 DeviceLifecycle

## 目标
为装置系统增加独立生命周期管理能力，使装置在生成后能够进入稳定待机，生命周期结束后切换到消失状态，并在消失动画完成后被安全清理。

## 范围
- 为装置增加生命周期倒计时更新
- 明确 `Spawn -> Idle -> Disappear -> Remove` 的主流程
- 生命周期结束时进入 `Disappear`，而不是直接删除
- 消失动画完成后再移除装置实例
- 增加生命周期配置入口，便于后续调参
- 基于已导入资源约定四个状态的动画衔接点

## 非范围
- 点击装置延长生命周期
- 装置交互状态 `Interact` 的业务逻辑
- 宠物放置动作动画
- 装置音效实际播放
- 多装置渲染优化

## 已确认资源
- `assets/devices/default_device/Spawn`
- `assets/devices/default_device/Idle`
- `assets/devices/default_device/Interact`
- `assets/devices/default_device/Disappear`

状态前缀保持既有约定：
- `Spawn` -> `SPAWN`
- `Idle` -> `IDLE`
- `Interact` -> `INTERACT`
- `Disappear` -> `DISAPPEAR`

## 生命周期模型
### 状态流转
- 创建装置时初始状态为 `Spawn`
- `Spawn` 动画播放完成后切换为 `Idle`
- `Idle` 状态下持续扣减 `remaining_lifetime_ms`
- 当 `remaining_lifetime_ms <= 0` 时，切换为 `Disappear`
- `Disappear` 动画播放完成后移除装置

### 生命周期规则
- 只有 `Idle` 和后续 `Interact` 状态参与寿命倒计时
- `Spawn` 和 `Disappear` 不扣减寿命
- 生命周期耗尽后只能进入一次 `Disappear`
- 已进入 `Disappear` 的装置不可再次回到 `Idle`

## 模块职责
### Device
- 继续作为单个装置的数据容器
- 增加最小必要能力：
  - 是否可扣减寿命
  - 是否已进入终结流程

### DeviceSystem
- 新增统一更新入口，例如 `update_devices(int delta_ms)`
- 负责：
  - 扣减活跃装置寿命
  - 在寿命耗尽时切换状态
  - 接收动画完成事件并驱动状态迁移
  - 在消失动画结束后移除装置

### WindowManager
- 提供统一定时驱动入口，周期性调用 `DeviceSystem::update_devices(...)`
- 后续装置可视化接入时，负责把动画完成事件回传给 `DeviceSystem`

## 建议接口
### Device
- `bool is_lifetime_active() const`
- `bool is_terminal_state() const`

### DeviceSystem
- `void update_devices(int delta_ms)`
- `void set_default_device_lifetime_ms(int lifetime_ms)`
- `bool transition_device_to_idle(const QString& device_id)`
- `bool transition_device_to_disappear(const QString& device_id)`
- `bool handle_device_animation_finished(const QString& device_id)`

说明：
- `handle_device_animation_finished(...)` 用于统一处理 `Spawn` 和 `Disappear` 的结束事件
- 当前阶段先把接口定好，后续视觉联动直接复用

## 信号约定
- 保留已有：
  - `device_added(const QString& device_id)`
  - `device_updated(const QString& device_id)`
  - `device_removed(const QString& device_id)`
  - `device_spawned(const QString& device_id)`
- 新增：
  - `device_state_changed(const QString& device_id)`
  - `device_expired(const QString& device_id)`

说明：
- `device_state_changed` 供后续渲染层切换装置动画
- `device_expired` 表示寿命耗尽并进入 `Disappear`，便于后续音效和调试观察

## 更新机制
- 推荐在 `WindowManager` 中新增一个装置更新定时器
- 建议刷新间隔：`100 ms`
- `delta_ms` 采用固定步长即可，当前阶段无需高精度时间积分

理由：
- 生命周期逻辑不需要逐帧精度
- `100 ms` 足以支撑寿命扣减与状态切换，同时降低 30 个活跃装置下的更新开销

## 资源联动约定
- `Spawn` 和 `Disappear` 视为一次性动画
- `Idle` 视为循环动画
- 当前阶段生命周期模块不直接加载图片资源，但必须按以下事件契约设计：
  - 装置创建后，渲染层应先播放 `Spawn`
  - `Spawn` 动画结束后调用 `handle_device_animation_finished(device_id)`
  - 装置过期后，渲染层应播放 `Disappear`
  - `Disappear` 动画结束后再次调用 `handle_device_animation_finished(device_id)`

## 配置默认值
- 默认生命周期：`15000 ms`
- 更新步长建议：`100 ms`

## 失败兜底
- 若装置不存在，状态迁移与动画完成处理返回失败，不崩溃
- 若没有渲染层回传动画完成事件，可临时保留在 `Spawn` / `Disappear`，但不得重复触发删除
- 若后续资源缺失，渲染层可直接回传“动画已完成”，生命周期逻辑仍可继续推进

## 验收标准
- 新生成装置初始状态为 `Spawn`
- `Spawn` 完成后可进入 `Idle`
- `Idle` 状态下寿命会逐步减少
- 寿命耗尽后装置进入 `Disappear`，而不是立即删除
- `Disappear` 完成后装置被移除，不残留无效实例
- 生命周期逻辑在最多 30 个活跃装置下仍保持行为正确

