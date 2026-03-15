# Spec: S3 Task4 DeviceVisualFeedback

## 目标
增强装置点击交互的视觉反馈，使用户能够直观看到装置剩余生命周期，并在点击装置成功时获得明确的点击确认表现。

## 范围
- 为每个装置增加生命周期计数器显示
- 生命周期计数器按“5 秒 = 1 生命周期值”换算
- 点击装置成功时，在鼠标点击位置触发一次粒子效果
- 粒子效果仅作为点击确认表现，不影响装置业务状态

## 非范围
- 装置音效
- 粒子物理模拟优化
- 不同装置类型的差异化 UI 样式
- 复杂数字动画或飘字系统

## 生命周期计数器规则
- 数据来源：`Device::remaining_lifetime_ms()`
- 换算公式：
  - `life_value = ceil(remaining_lifetime_ms / 5000.0)`
- 显示下限：
  - 当装置仍存活且寿命大于 `0` 时，最小显示值为 `1`
- 隐藏时机：
  - `Disappear` 状态可继续显示，也可隐藏；本阶段建议隐藏，避免和消失动画冲突

## 计数器表现
- 显示位置：
  - 装置窗口上方居中，略微上浮
- 显示内容：
  - 纯数字即可，例如 `3`
- 样式建议：
  - 浅色描边或半透明深色底
  - 小尺寸、可读性优先
- 刷新时机：
  - `device_updated`
  - `device_state_changed`

## 点击粒子效果规则
- 触发条件：
  - 仅在装置点击成功时触发
  - 点击被冷却拒绝、状态不允许时不触发
- 触发位置：
  - 使用鼠标点击的全局位置
- 生命周期：
  - 总时长建议约 `1000 ms`
- 粒子数量：
  - 点击成功瞬间先爆发 `8` 个粒子
  - 随后持续 `1` 秒，以每 `0.1` 秒生成 `2` 个粒子的频率继续生成
  - 总体保持轻量，不做无限持续效果

## 粒子表现建议
- 形式：
  - 使用“点赞图标”粒子，而不是简单圆点
- 运动：
  - 初始阶段先从点击点随机扩散
  - 扩散后进入轻微左右摇晃
  - 整个生命周期持续叠加向上的速度
  - 生命周期结束前逐步淡出消失
- 颜色：
  - 优先使用点赞图标本身贴图颜色
- 技术实现：
  - 使用独立透明顶层窗口或轻量自绘 overlay

## 模块职责
### DeviceSystem
- 保持寿命数据为唯一事实来源
- 点击成功后，需提供一个“点击成功”事件，供表现层触发粒子

建议新增信号：
- `device_interaction_triggered(const QString& device_id, const QPoint& global_click_pos)`

### DeviceVisualManager
- 负责：
  - 为每个装置窗口增加生命周期数字标签
  - 根据剩余寿命更新数字显示
  - 在点击成功后创建一次性粒子效果
- 不负责：
  - 续时计算
  - 点击合法性判定

### WindowManager
- 负责连接装置点击成功事件与表现层反馈事件

## 输入与事件流
1. 用户点击装置窗口
2. `DeviceVisualManager` 上报 `device_clicked(device_id, global_click_pos)`
3. `WindowManager` 转发给 `DeviceSystem`
4. `DeviceSystem` 若点击成功：
   - 延长寿命
   - 切换状态
   - 发出 `device_interaction_triggered(device_id, global_click_pos)`
5. `DeviceVisualManager` 收到该事件后：
   - 更新寿命计数器
   - 在点击位置播放粒子效果

## 建议接口
### DeviceVisualManager
- `void show_device_click_effect(const QString& device_id, const QPoint& global_click_pos)`
- `void update_device_life_counter(const QString& device_id)`

### DeviceSystem
- `device_interaction_triggered(const QString& device_id, const QPoint& global_click_pos)`

## 失败兜底
- 若计数器更新失败，不影响装置主动画播放
- 若粒子效果创建失败，不影响点击交互生效
- 若点击位置缺失，可退回装置窗口中心点

## 验收标准
- 装置上方可稳定显示剩余生命周期值
- 生命周期值按照每 `5` 秒递减 `1`
- 点击装置增加生命值后，计数器会同步变化
- 点击成功时，鼠标位置会出现明显的点赞图标粒子效果
- 粒子会先扩散，再带有轻微左右摇晃，并在全程持续向上漂浮
- 粒子会在生命周期尾段自然淡出
- 点击失败或被冷却拦截时，不出现误导性的粒子确认效果
