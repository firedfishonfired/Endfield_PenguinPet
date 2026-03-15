# Spec: S3 Task6 DeviceAnimationAudioSync

## 目标
完成 `docs/TODO_S3.md` 中的 “6) 装置动画与音效联动” 任务，使装置在 `Spawn / Idle / Interact / Disappear` 四个阶段具备稳定的动画切换与对应音效反馈。

## 当前现状
已完成部分：
- 装置状态流转已存在：`Spawn -> Idle -> Interact -> Idle -> Disappear -> Remove`
- `DeviceVisualManager` 已按状态切换装置动画目录
- `Spawn / Interact / Disappear` 已按 one-shot 动画处理
- 资源缺失时，`Spawn / Disappear` 已有基础兜底，不会卡死

未完成部分：
- 装置状态切换尚未触发专用音效
- `Idle` 阶段没有进入音效约定
- 装置动画与音效之间没有统一映射规则
- 音效资源目录和命名尚未正式纳入实现 spec

## 范围
本任务覆盖：
- 装置四个状态的动画与音效映射
- 状态切换时机与音效触发时机
- 音效缺失时的静默回退

本任务不覆盖：
- 宠物放置动作音效
- 点击粒子、生命周期 UI 等表现层优化
- 新的装置业务状态
- 多装置混音、音量衰减、空间音频

## 设计原则
- 动画状态仍以 `DeviceSystem` 的状态机为唯一来源
- 音效只在“进入状态”时触发，不按每帧或每次刷新重复触发
- 音效缺失时保持静默，不影响状态流转和动画播放
- `Idle` 为循环状态，其音效只在进入 `Idle` 时触发一次，不循环播放

## 状态映射
### Spawn
- 动画目录：`assets/devices/<device_type>/Spawn`
- 动画前缀：`SPAWN`
- 音效事件：`device_spawn`
- 触发时机：装置进入 `Spawn` 状态时

### Idle
- 动画目录：`assets/devices/<device_type>/Idle`
- 动画前缀：`IDLE`
- 音效事件：`device_idle`
- 触发时机：装置进入 `Idle` 状态时

说明：
- `device_idle` 只在状态切入时触发一次
- 不随循环动画反复触发

### Interact
- 动画目录：`assets/devices/<device_type>/Interact`
- 动画前缀：`INTERACT`
- 音效事件：`device_interact`
- 触发时机：装置进入 `Interact` 状态时

### Disappear
- 动画目录：`assets/devices/<device_type>/Disappear`
- 动画前缀：`DISAPPEAR`
- 音效事件：`device_disappear`
- 触发时机：装置进入 `Disappear` 状态时

## 资源约定
音效目录建议：
- `assets/audio/device_spawn/device_spawn.wav`
- `assets/audio/device_idle/device_idle.wav`
- `assets/audio/device_interact/device_interact.wav`
- `assets/audio/device_disappear/device_disappear.wav`

要求：
- 使用事件目录 + 同名 wav 文件
- 缺文件时静默回退

## 模块职责
### DeviceSystem
职责不变：
- 管理装置状态流转
- 不直接播放音效

### DeviceVisualManager
当前职责继续保留：
- 根据装置状态选择动画资源
- 管理动画完成回调

新增要求：
- 需要对“状态真正发生变化”提供可用于音效联动的单次触发点

### WindowManager
负责：
- 接收装置状态变化
- 调用 `AudioManager` 播放对应事件音效

原因：
- 当前项目中音效统一由 `WindowManager -> AudioManager` 路由
- 保持装置视觉层不直接依赖音频模块，符合现有结构

### AudioManager
负责：
- 新增四类装置事件音效入口
- 按事件名映射到对应 wav 文件
- 资源缺失时静默返回

## 时序约定
### Spawn
1. `DeviceSystem` 创建装置，初始状态为 `Spawn`
2. 视觉层开始播放 `Spawn` 动画
3. 同步触发 `device_spawn` 音效
4. 动画结束后进入 `Idle`

### Idle
1. 装置进入 `Idle`
2. 视觉层开始循环 `Idle` 动画
3. 同步触发一次 `device_idle` 音效

### Interact
1. 点击成功后进入 `Interact`
2. 视觉层开始播放 `Interact` one-shot
3. 同步触发 `device_interact` 音效
4. 动画结束后回到 `Idle`

### Disappear
1. 生命周期结束后进入 `Disappear`
2. 视觉层开始播放 `Disappear` one-shot
3. 同步触发 `device_disappear` 音效
4. 动画结束后移除装置

## 回退策略
- 动画资源缺失：
  - `Spawn / Disappear` 继续沿用当前逻辑兜底完成状态推进
  - `Interact` 缺失时回退到 `Idle`
- 音效资源缺失：
  - 不报错
  - 不阻塞动画或状态流转
- 多装置同时触发同类状态：
  - 允许同类音效多次播放
  - 本阶段不做去重和限流

## 验收标准
- 装置在 `Spawn / Idle / Interact / Disappear` 四个阶段均有正确动画切换
- 装置进入各阶段时会触发对应音效
- `Idle` 音效不会因循环动画持续重复触发
- 动画或音效资源缺失时，程序不会崩溃或卡死
- 多装置并行存在时，动画与音效链路仍可正常工作

## 本次 spec 决策
Task6 以“状态进入时触发音效”作为第一版实现范围。

后续可继续拆分的增强项：
- 不同装置类型使用不同音效资源
- 装置音效节流
- 更复杂的音量与并发控制
