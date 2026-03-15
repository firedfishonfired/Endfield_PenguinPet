# Spec: S3 Task3 MinimalDeviceVisualization

## 目标
补一个最小装置可视化层，用于验证当前 S3 装置生成与生命周期逻辑的实际视觉效果。

## 范围
- 为每个装置实例创建独立可视化窗口
- 根据装置状态播放 `Spawn`、`Idle`、`Disappear` 动画
- 动画完成后将结束事件回传给 `DeviceSystem`
- 装置移除时同步销毁对应可视化对象

## 非范围
- 装置点击命中
- 装置音效
- 多装置层级排序优化
- 宠物放置动作联动
- 复杂渲染优化

## 设计
- 新增 `DeviceVisualManager`
- `WindowManager` 持有 `DeviceVisualManager`
- `DeviceVisualManager` 监听：
  - `device_added`
  - `device_state_changed`
  - `device_removed`
- `DeviceVisualManager` 发出：
  - `device_animation_finished(device_id)`

## 视觉策略
- 每个装置使用独立透明无边框窗口
- 使用现有 `AnimationPlayer` 播放序列帧
- 状态映射：
  - `Spawn` -> one-shot
  - `Idle` -> loop
  - `Interact` -> one-shot 或回退到 `Idle`
  - `Disappear` -> one-shot

## 资源约定
- 根目录：`assets/devices/<device_type>/`
- 状态目录与前缀：
  - `Spawn` / `SPAWN`
  - `Idle` / `IDLE`
  - `Interact` / `INTERACT`
  - `Disappear` / `DISAPPEAR`

## 失败兜底
- 某状态资源缺失时优先回退到 `Idle`
- 若 `Spawn` 或 `Disappear` 资源缺失，则直接回传动画完成事件，避免装置卡死

## 验收标准
- Idle 生成的装置可实际显示在桌面上
- `Spawn` 播放后进入 `Idle`
- 生命周期结束后可播放 `Disappear`
- `Disappear` 播放完成后装置从视觉上消失并从系统中移除

