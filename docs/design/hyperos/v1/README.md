# Hoshinoumi · HyperOS 4 设计稿 v1

## 演示

直接用浏览器打开：

```text
docs/design/hyperos/v1/preview.html
```

可选参数：

```text
preview.html?view=chat
preview.html?view=memory
preview.html?view=relation
preview.html?view=savings
preview.html?view=weekly
preview.html?view=persona
preview.html?view=me
```

手机浏览器访问会自动全屏，不显示桌面说明栏。

## 已做交互

```text
底部 Dock 切页
最近会话 / 菜单 / 快捷入口跳转
聊天输入、发送、打字动画、逐字回复
记忆卡片展开
人设卡切换
深色模式切换
+ 打开底部功能面板
自动演示：每 2.2 秒轮播一页
```

## 设计 tokens

```text
背景        #f4f6fa
表面        #ffffff
主色        #2563eb
辅助色      #7c3aed
成功        #0f9f76
正文        #121826
次级文字    #4b5565
分割线      rgba(18,24,38,.08)
圆角        26 / 18 px
Dock        64 px 高，23 px 圆角，玻璃模糊
动效        cubic-bezier(.22,1,.36,1)
```

## 页面

```text
Chat       会话 / 记忆关联 / 输入
记忆       统计 / 记忆卡 / 标签
关系       亲密度环 / 维度条 / 时间线
存钱       总资产 / 账户 / 流水图 / 目标
周计划     周统计 / 课表
人设       人设卡 / 激活 / 详情
我的       连接状态 / 主题 / 快捷入口
```

## 下一步实现

```text
v35.14.0.0  HyperOS tokens / 组件冻结
v35.14.0.2  Compose 工程 / 导航 / 主题
v35.14.1.x  聊天 / 会话 / 流式
v35.14.2.x  记忆 / 关系 / 存钱 / 周计划 / 人设
v35.14.3.x  通知 / 小组件 / 小窗
```
