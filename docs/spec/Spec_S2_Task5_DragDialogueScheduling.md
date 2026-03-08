# Spec: S2 Task5 DragDialogueScheduling

## 目标
优化拖拽时的对话触发策略：
- 拖拽开始时，立即触发一条 `drag` 分组对话。
- 拖拽过程中，继续按随机间隔触发 `drag` 分组对话。
- 拖拽过程中，不触发 `common`/`idle`/`walk` 分组对话。

## 设计
- 在 `DialogueBubbleManager` 使用 `set_dragging(bool)` 切换拖拽状态。
- 当 `set_dragging(true)` 被调用时：
  - 立刻触发一次 `drag` 分组对话
  - 重排下一次随机计时（拖拽间隔）
- 自动对话定时器触发时：
  - `is_dragging == true` -> 触发 `drag`
  - `is_dragging == false` -> 按行为状态优先级触发（walk/idle）

## 随机间隔策略
- 拖拽中：`2000~4500ms`
- 非拖拽：沿用当前状态对话策略

## 接线
- `WindowManager::on_drag_started()` 调用 `dialogue_bubble_manager_->set_dragging(true)`
- `WindowManager::on_drag_ended()` 调用 `dialogue_bubble_manager_->set_dragging(false)`

## 验收标准
- 开始拖拽后立即出现一条 `drag` 对话。
- 持续拖拽时后续仍会随机出现 `drag` 对话。
- 拖拽期间不出现 `common`/`idle`/`walk` 自动对话。
- 开关对话后，仍遵守菜单显示状态。
