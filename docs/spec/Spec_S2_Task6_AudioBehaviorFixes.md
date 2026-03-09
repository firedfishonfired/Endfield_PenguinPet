# Spec: S2 Task6 AudioBehaviorFixes

## 目标
修复当前音效系统中的两个行为问题：
- 拖拽过程中不应触发 `walk.wav`
- 菜单点击应稳定触发 `menu_action.wav`

## 设计
- `walk` 音效只在非拖拽状态下播放
- `menu_action` 在菜单动作触发时按状态决定播放时机：
  - 从未静音切到静音：先播 `menu_action`，再静音
  - 从静音切到未静音：先取消静音，再播 `menu_action`
- 其他菜单动作继续复用 `menu_action`

## 验收
- 开始拖拽后，只会播放 `drag_start.wav`，不会混入 `walk.wav`
- 点击“静音/取消静音”时都能听到 `menu_action.wav`
- 点击“显示/隐藏对话”时能听到 `menu_action.wav`
