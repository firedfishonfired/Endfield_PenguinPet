# Spec: S2 Task3 DirectionalWalkAnimation

## 目标
在 Walk 状态下按实际移动方向播放对应动画：向左播放 Left 动画，向右播放 Right 动画。

## 范围
- FSM 输出行走方向（left/right）。
- 动画系统按状态+方向选择资源目录与前缀。
- 保证窗口移动方向与动画方向一致。

## 非范围
- 新增行为状态（仅 Idle/Walk）。
- 音效与对话逻辑。

## 资源约定
建议采用以下目录（任选一种后保持一致）：
1. 目录分离方案
- `assets/testCharacterPNG/WalkLeft`，前缀 `WALK_LEFT`
- `assets/testCharacterPNG/WalkRight`，前缀 `WALK_RIGHT`

2. 单目录前缀方案
- `assets/testCharacterPNG/Walk` 下同时放
  - 前缀 `WALK_LEFT`
  - 前缀 `WALK_RIGHT`

本任务默认优先采用目录分离方案。

## 设计方案
- `PetStateMachine`
  - 新增方向枚举：`WalkDirection { Left, Right }`
  - Walk 开始时确定方向并保存
  - `move_step` 继续按方向输出正/负 x 位移
  - 新增信号：`walk_direction_changed(WalkDirection direction)`（仅方向变化时发）

- `WindowManager`
  - 保存当前行走方向 `current_walk_direction_`
  - 收到 `walk_direction_changed` 后更新方向缓存
  - `play_animation_for_state(Walk)` 时根据方向选择 Left/Right 动画资源

- 点击反馈兼容
  - 点击反馈结束后恢复动画时，如当前状态为 Walk，应恢复到当前方向对应 Walk 动画。

## 验收标准
- 向左移动时，稳定播放 Left 动画。
- 向右移动时，稳定播放 Right 动画。
- 方向切换后动画能及时切换，无明显闪帧。
- 点击反馈/拖拽结束后恢复逻辑不破坏方向动画。

## 风险与兜底
- 若 Left/Right 资源缺失，回退到现有 `Walk` 目录前缀 `WALK`。
- 若方向信号未触发，保持上一次方向，默认 Right。
