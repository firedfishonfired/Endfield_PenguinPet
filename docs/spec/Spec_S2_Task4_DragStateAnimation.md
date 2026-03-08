# Spec: S2 Task4 DragStateAnimation

## 目标
在拖拽状态下播放专用 Drag 动画；拖拽结束后恢复 FSM 当前状态动画（Idle/Walk），并保持与点击反馈动画互斥。

## 范围
- Drag 开始/结束事件接入
- Drag 动画加载与循环播放
- 拖拽结束恢复状态动画
- 与 Click one-shot、FSM Walk 动画的优先级协调

## 非范围
- 新增行为状态到 FSM（仍保持 Idle/Walk）
- 音效与对话功能

## 资源约定
- 目录：`assets/testCharacterPNG/Drag`
- 前缀：`DRAG`

## 优先级规则
1. Click 动画（最高）
2. Drag 动画
3. FSM 状态动画（Idle/Walk）

说明：
- Click 播放期间，Drag 不抢占。
- Drag 进行期间，FSM 状态切换只更新状态，不立即覆盖动画。

## 设计方案
- `DragController`
  - 新增信号：
    - `drag_started()`
    - `drag_ended()`
  - 触发时机：
    - 左键按住并超过拖拽判定阈值 -> `drag_started()`（仅发一次）
    - 左键释放且当前在拖拽中 -> `drag_ended()`

- `WindowManager`
  - 新增标记：`is_drag_animation_playing_`
  - 新增方法：
    - `on_drag_started()`
    - `on_drag_ended()`
    - `play_drag_animation()`
  - 行为：
    - `drag_started` 时若未处于 Click 动画，切到 Drag 动画循环
    - `drag_ended` 时清除 Drag 标记，并恢复 `play_animation_for_state(current_state)`
    - `play_animation_for_state()` 在 Drag 播放期间忽略覆盖请求（除非 Click）

## 失败兜底
- 若 Drag 资源不存在：
  - 不中断拖拽逻辑
  - 继续显示当前状态动画

## 验收标准
- 开始拖拽后立即切换 Drag 动画。
- 拖拽中不会被 Idle/Walk 动画覆盖。
- 拖拽结束后恢复 Idle/Walk 对应动画。
- Click 与 Drag 同时发生时遵循优先级规则且无闪帧。
