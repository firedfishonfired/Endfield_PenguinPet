# Spec: S2 Task5 DialogueConfig Defensive Parsing

## 目标
修复对话配置解析误吸收问题，确保说明区（如 `## Notes`）中的 `- ` 项不会进入对话池。

## 方案
- 对 `docs/DIALOGUE_CONFIG.md` 仍保持 `### section` 作为有效分组头。
- 解析时若遇到任意标题行 `#...` 且不是 `### `：
  - 立即清空当前分组上下文。
  - 后续 `- ` 行不再被写入上一分组。

## 预期效果
- `## Notes`、`## Rule` 下的说明项不会出现在对话中。
- 仅 `###` 分组下的条目会被解析为对话文本。

## 验收
- 运行后不再出现 Notes 文本气泡。
- 现有 `common/click_feedback/idle/walk/drag` 分组行为不变。
