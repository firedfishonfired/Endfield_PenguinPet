# Spec: S2 Task1 点击反馈状态约束优化

## 目标
优化点击反馈与 FSM 的协同行为，满足以下约束：
1. Walk 中触发点击时，立即停止移动并播放点击动画。
2. 点击动画结束前，不允许进入 Walk 移动。
3. 点击动画结束后必须先回到 Idle，不可直接衔接 Walk。

## 设计方案
- 在 `PetStateMachine` 增加交互中断接口：`force_idle_after_interaction(idle_duration_ms)`。
- 点击触发时：
  - 先将 `is_click_animation_playing_ = true`
  - 调用 `force_idle_after_interaction(...)`，立刻停止 Walk 计时器并切回 Idle
  - 播放 Click one-shot 动画
- 动画播放期间：
  - `play_animation_for_state()` 忽略 FSM 状态动画请求
  - `apply_walk_step()` 直接返回（双重保险）
- 动画结束：
  - 清除 `is_click_animation_playing_`
  - 根据 FSM 当前状态恢复动画（应为 Idle）
  - FSM 在最小 Idle 时长后再允许进入 Walk

## 验收标准
- Walk 中点击后，角色立刻停止位移并进入点击反馈动画。
- 点击反馈播放期间无任何 Walk 位移。
- 点击反馈结束时先播放 Idle，且一段时间后才再次进入 Walk。
