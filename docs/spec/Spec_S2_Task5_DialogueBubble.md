# Spec: S2 Task5 DialogueBubble

## 目标
实现宠物气泡对话功能：在宠物附近显示简短文本气泡，并支持显示开关。

## 核心约束（新增）
所有对话文本必须通过单一文档统一配置：`docs/DIALOGUE_CONFIG.md`。
- 编辑/增减现有对话池：仅改该文档。
- 未来新增功能相关对话：仍只追加到该文档。
- 代码不得硬编码业务对话文案（仅允许兜底空文本）。

## 范围
- 新增气泡视图（Qt Widgets）
- 从统一文档读取对话池
- 对话文本随机池与基础触发策略
- 与右键菜单“显示/隐藏对话”状态联动
- 气泡随宠物位置更新

## 非范围
- NLP/联网对话
- 复杂多轮会话系统
- 音效系统

## 交互设计
- 触发方式（本阶段）：
  1. 左键点击触发一次对话
  2. 定时触发（随机间隔）
- 菜单“隐藏对话”时：
  - 不显示新气泡
  - 若气泡已显示则立即隐藏

## 配置文档格式
- 文件：`docs/DIALOGUE_CONFIG.md`
- 使用 `### section_name` 作为分组头
- 每行一个对话项（`- 文本`）
- 初始分组建议：`common`、`click_feedback`、`idle`、`walk`、`drag`

## 架构设计
- 在 `WindowManager` 内新增对话模块（保持单进程、低复杂度）：
  - `QLabel* dialogue_bubble_label_`
  - `QTimer dialogue_timer_`
  - `QMap<QString, QStringList> dialogue_pools_`
- 新增方法（建议）
  - `setup_dialogue_system()`
  - `load_dialogue_config(const QString& file_path)`
  - `show_dialogue_bubble(const QString& text, int duration_ms)`
  - `hide_dialogue_bubble()`
  - `trigger_random_dialogue(const QString& section)`
  - `schedule_next_dialogue()`
  - `update_dialogue_bubble_position()`

## 样式建议
- 白底半透明气泡 + 深色文字
- 圆角 + 轻边框
- 自动换行，宽度限制（例如 180px）
- 显示时长：约 1800~2500ms

## 位置策略
- 默认显示在宠物窗口上方居中。
- 若超出屏幕顶部，则回退到宠物下方。

## 与现有逻辑的协作
- 点击触发对话与点击动画可并存，不互相阻塞。
- 拖拽时更新气泡位置，保持跟随。
- 菜单 `is_dialog_visible_` 为总开关。

## 失败兜底
- 文本池为空时不显示气泡且不崩溃。
- 配置文件读取失败时仅记录并降级到空池（不崩溃）。
- 定位失败时隐藏气泡，避免悬空显示。

## 验收标准
- 左键点击后可显示一条气泡文本。
- 定时机制可周期性展示不同文本。
- 隐藏对话后不再显示，恢复后可正常显示。
- 拖拽和自动移动过程中气泡位置正确跟随。
- 修改 `docs/DIALOGUE_CONFIG.md` 后可直接影响对话内容（重启生效）。
