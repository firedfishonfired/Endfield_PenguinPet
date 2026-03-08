# Spec: S2 Task5 StateDialoguePriority

## 目标
优化自动对话调度优先级：
- Walk 状态时，优先触发 `walk` 分组对话。
- Idle 状态时，优先触发 `idle` 分组对话。

## 优先级
1. 拖拽中：`drag`
2. 非拖拽且 Walk：`walk`
3. 非拖拽且 Idle：`idle`
4. 若目标分组为空：回退 `common`

## 设计
- `DialogueBubbleManager` 增加行为状态字段与接口：`set_behavior_state("idle"|"walk")`。
- 自动定时触发时按上述优先级选择分组。
- `WindowManager` 在 FSM `state_changed` 回调中同步行为状态给对话系统。

## 验收标准
- Walk 期间自动对话来自 `walk` 分组（为空则回退 common）。
- Idle 期间自动对话来自 `idle` 分组（为空则回退 common）。
- 拖拽期间仍仅来自 `drag` 分组。
