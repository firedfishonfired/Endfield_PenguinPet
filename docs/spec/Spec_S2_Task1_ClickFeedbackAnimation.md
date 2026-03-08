# Spec: S2 Task1 点击反馈动画

## 目标
在左键点击交互触发时播放一次点击反馈动画（One-shot），播放结束后恢复到 FSM 当前状态对应动画。

## 资源约定
- 目录：`assets/testCharacterPNG/Click`
- 前缀：`CLICK`

## 设计要点
- 点击反馈动画优先级高于 Idle/Walk 动画。
- 点击反馈动画为一次性播放，不循环。
- 播放期间屏蔽 FSM 的状态切换动画请求，避免中途被覆盖。
- 播放结束后自动恢复到 FSM 当前状态动画。

## 模块改动
- `AnimationPlayer`
  - 增加一次性播放能力（one-shot）
  - 增加 `animation_finished()` 信号
- `WindowManager`
  - 在 `trigger_interaction_action()` 中触发 Click 动画
  - 增加点击动画播放状态标记
  - 监听 `animation_finished()` 完成后恢复 Idle/Walk

## 验收标准
- 左键点击后立即播放 Click 序列帧。
- Click 播放期间不被 Idle/Walk 切换打断。
- Click 播放结束后自动回到当前 FSM 状态动画。
- Click 资源缺失时不崩溃，回退到原行为。
