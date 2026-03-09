# Spec: S2 Task6 AudioSystem

## 目标
实现桌宠的基础音效系统，为关键交互和行为提供短音效播放能力，并与现有右键菜单中的静音状态联动。

## 范围
- 新增统一音效管理模块
- 支持短音效播放
- 接入静音开关
- 为核心事件建立音效映射

## 非范围
- 背景音乐
- 音量滑杆 UI
- 复杂混音/并发策略
- 网络音频或运行时下载

## 事件映射
- `click_feedback`：左键点击反馈
- `walk`：Walk 状态进入或步行动作
- `drag_start`：开始拖拽
- `menu_action`：右键菜单项触发

## 资源约定
- 建议目录：`assets/audio`
- 建议文件：
  - `click_feedback.wav`
  - `walk.wav`
  - `drag_start.wav`
  - `menu_action.wav`
- 优先使用 `wav`

## 架构设计
- 新增 `AudioManager`
- 责任：
  - 加载本地音效资源
  - 按事件名播放音效
  - 维护静音状态
- `WindowManager` 负责调用，不直接处理音频细节

## 集成方式
- `WindowManager::trigger_interaction_action()` -> 播放 `click_feedback`
- Walk 行为触发点 -> 播放 `walk`
- `on_drag_started()` -> 播放 `drag_start`
- 菜单项动作触发后 -> 播放 `menu_action`
- 右键菜单中的“静音/取消静音”与 `AudioManager` 状态保持一致

## 失败兜底
- 音频文件缺失时不崩溃，只跳过播放
- Qt 多媒体模块不可用时，系统仍可正常运行

## 验收标准
- 左键点击、开始拖拽、菜单动作都可触发对应音效
- 静音开启后不再播放任何音效
- 音频资源缺失时程序不崩溃
