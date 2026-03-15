# Spec: S3 Task4 DeviceClickInteraction

## 目标
为桌面装置增加点击交互能力，使用户点击装置时能够稳定命中对应实例，触发装置交互状态，并延长该装置的生命周期。

## 范围
- 为装置窗口增加左键点击命中处理
- 区分“点击装置”和“点击桌宠”的事件路由
- 点击装置后延长其生命周期
- 为装置点击增加交互冷却
- 在多装置同时存在时明确命中优先级

## 非范围
- 右键菜单与装置交互
- 装置拖拽
- 宠物放置动作联动
- 装置音效接入
- 复杂像素级透明区域命中

## 现状约束
- 宠物输入当前由 `DragController` 处理，仅绑定主桌宠窗口
- 装置当前通过 `DeviceVisualManager` 创建独立透明窗口
- 装置生命周期已由 `DeviceSystem` 管理
- 装置动画已具备 `Spawn / Idle / Interact / Disappear` 资源目录

## 设计原则
- 宠物窗口和装置窗口分别处理各自输入，不共享同一套点击分发逻辑
- 装置点击事件以 `device_id` 为唯一业务标识上传
- 生命周期延长与交互冷却由 `DeviceSystem` 统一管理，避免分散在渲染层

## 交互流程
1. 用户左键点击某个装置窗口
2. 装置窗口将该点击上报为 `device_clicked(device_id)`
3. `WindowManager` 接收点击事件并转发给 `DeviceSystem`
4. `DeviceSystem` 校验：
   - 装置存在
   - 当前状态允许交互
   - 未处于点击冷却
5. 校验通过后：
   - 延长生命周期
   - 切换到 `Interact`
   - 发出状态变化事件
6. `Interact` 动画结束后回到 `Idle`

## 状态约束
- 允许点击的状态：
  - `Idle`
- 暂不允许点击的状态：
  - `Spawn`
  - `Disappear`
  - 已处于 `Interact` 的装置

理由：
- `Spawn` 和 `Disappear` 为过渡状态，不应被打断
- `Interact` 动画期间重复点击容易造成状态抖动

## 生命周期延长规则
- 点击成功后增加固定寿命
- 默认建议值：`5000 ms`
- 延长后可超过初始生命周期
- 如后续需要上限，可再增加 `max_lifetime_ms`，本阶段先不加

## 点击冷却规则
- 每个装置独立维护点击冷却
- 默认建议值：`250 ms`
- 冷却期间重复点击直接忽略，不报错

## 多装置命中优先级
- 当前每个装置是独立窗口，操作系统窗口命中结果即为点击结果
- 若多个装置窗口重叠，则以最上层装置窗口为准
- 本阶段不额外实现手动排序策略

## 模块职责
### Device
- 增加每个装置的最近交互时间戳或等价冷却状态

### DeviceSystem
- 新增接口：
  - `bool handle_device_click(const QString& device_id)`
  - `void configure_device_interaction(int lifetime_bonus_ms, int click_cooldown_ms)`
- 负责：
  - 校验状态是否合法
  - 校验交互冷却
  - 延长寿命
  - 切换到 `Interact`
  - 在 `Interact` 动画完成后切回 `Idle`

### DeviceVisualManager
- 为每个装置窗口增加左键点击上报
- 新增信号：
  - `device_clicked(const QString& device_id)`
- 保持只负责输入采集与动画播放，不处理业务状态

### WindowManager
- 连接 `DeviceVisualManager::device_clicked`
- 将点击事件转发给 `DeviceSystem`

## 动画衔接约定
- 点击成功后切换到 `Interact`
- `Interact` 使用 one-shot 动画
- `Interact` 动画结束后调用 `handle_device_animation_finished(device_id)`
- `DeviceSystem` 在检测到当前状态为 `Interact` 时，切回 `Idle`

## 建议接口
### Device
- `qint64 last_interaction_timestamp_ms() const`
- `void set_last_interaction_timestamp_ms(qint64 timestamp_ms)`

### DeviceSystem
- `void configure_device_interaction(int lifetime_bonus_ms, int click_cooldown_ms)`
- `bool handle_device_click(const QString& device_id)`

### DeviceVisualManager
- `device_clicked(const QString& device_id)`

## 失败兜底
- 点击不存在的装置时返回失败，不崩溃
- 点击处于 `Spawn / Interact / Disappear` 的装置时直接忽略
- 缺失 `Interact` 资源时，可直接回退到 `Idle`

## 验收标准
- 点击装置可稳定命中对应实例
- 点击装置不会误触发桌宠本体点击逻辑
- 点击成功后装置生命周期会增加
- 快速连点不会引发状态抖动
- `Interact` 动画结束后装置能回到 `Idle`

