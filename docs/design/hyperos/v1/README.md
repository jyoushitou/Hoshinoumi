# Hoshinoumi · HyperOS 4 设计稿 v1

## 演示

直接用浏览器打开：

```text
docs/design/hyperos/v1/preview.html
```

可选参数：

```text
preview.html?view=home
preview.html?view=chat
preview.html?view=companion
preview.html?view=life
preview.html?view=tools
preview.html?view=me
preview.html?view=memory
preview.html?view=relation
preview.html?view=persona
preview.html?view=diary
preview.html?view=savings
preview.html?view=weekly
preview.html?view=info
preview.html?view=calories
preview.html?view=commands
preview.html?view=plugins
preview.html?view=downloads
preview.html?view=tasks
preview.html?view=logs
preview.html?view=settings
preview.html?view=device
```

手机浏览器访问会自动全屏，不显示桌面说明栏。

## 底部入口

固定 5 个，第一个是首页：

```text
首页        概览 / 继续聊天 / 最近会话
陪伴        聊天 / 记忆 / 关系 / 人设 / 日记
生活        存钱 / 周计划 / 天气 / 信息 / 热量
工具        命令 / 插件 / 下载 / 定时 / 日志
我的        设置 / 设备 / 通知与隐私 / 关于
```

`首页` 保留为第一个入口；`聊天`归入 `陪伴`，从首页进入聊天后，返回会回到首页。

## 功能分类

除首页外，其余 15 个功能全部归档：

```text
首页
  首页概览
  聊天

陪伴
  聊天
  记忆
  关系
  人设
  日记

生活
  存钱
  周计划
  信息
  热量
    基础代谢 / 每日目标 / 今日摄入 / 运动消耗 / 剩余
    当前体重 → 目标体重 / 月数
    食物 + 热量记录 / 图片识别
    运动类型 + 分钟 / 记录运动

工具
  命令
  插件
  下载
  定时
  运行日志

我的
  设置
  设备与连接
  通知与隐私
  关于
```

层级：

```text
底部入口（一级）
  → 分类目录（二级）
    → 功能详情（三级）
      → 左上角返回二级
```

## 已做交互

```text
底部 Dock 五入口切页
首页 → 继续聊天 / 最近会话 → 聊天详情
二级目录卡片进入详情
详情返回上级
首页快捷入口跳转
聊天输入、发送、打字动画、逐字回复
记忆卡片展开
人设卡切换
深色模式切换
+ 打开底部功能面板
记一笔 / 记录热量 → 从屏幕底部弹出，停在屏幕中间悬浮；点遮罩或 × 收起
账户 / 类型 下拉为自绘菜单（圆角、蓝色选中、勾选态），不用系统 select
周计划：学期进度条 / 周条带（日期+课程数）/ 课表·日程双视图 / 考试倒计时 / 右侧把手拖动调行距 / 右上角节次时间自定义
命令：分组可展开、全部展开/收起、点命令填入输入框、执行结果用弹窗（复制/关闭）、本机最近 100 条历史（chips + 弹窗，可清空）、清空记录
设置：隐私开关（关系/记忆/命令仅 owner）、本地缓存分类与路径、点行复制路径、单项清理 / 清除全部、关于页署名与致谢
悬浮窗：关闭 / 悬浮球（可拖动，点开=扇环快捷入口）/ 灵动岛（折叠胶囊，展开=下一节课提醒），设置里三选一
hub-hero 动效：内部 4 个半透明气泡各自做无规则运动（15s / 21s / 27s / 33s，位移+缩放+旋转+透明度），系统「减弱动效」时全关
自动演示：轮播页面 → 悬浮球 → 灵动岛 → 标注 → 工具区（约 50 秒一轮）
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
弹出动效    cubic-bezier(.2,1.06,.3,1)（落到中间时轻微回弹）
```

## 标注

左侧「标注」按钮打开开发者标注层：关键元素画红框并贴规格（圆角/间距/字号/颜色）。
完整规格见 [SPEC.md](SPEC.md)（tokens / 组件 / 页面骨架 / 状态矩阵 / 动效 / 数据映射 / 未做项）。

## 登录 / 注册

**第一次打开直接停在登录页**（不是首页），登录成功后进首页；登录页不显示底部 dock。

```text
登录        服务器 / 传输方式 / QQ 号 / 密码 / 记住我 / 测试连接 / 忘记密码
扫码        信任设备扫码登录（二维码 60s 有效，可刷新 / 改密码登录）
            或：首次使用 · setup code 注册 / 信任设备扫码登录
注册        昵称 / QQ 号 / setup code / 密码×2 / 同意条款
            setup code 由主人在机器人账号发 !adduser <QQ> 生成，24 小时有效
```

设置页「账号与头像」里有「退出登录」，回到登录页。

## 设备与连接

- **当前设备**：名称 / 系统 / 设备号 + 「已登录」状态 + 后端、传输、登录时间
- **已信任设备**（不限数量，空态有引导）：每台两个动作
  - `下线`：结束该设备的登录会话，信任保留，下次可直接登录
  - `删除信任`：撤销设备凭证，再登录需主人重新生成 setup code
- 已下线的设备只保留「删除信任」；全部删除后显示空态，不再有「上限 5」
- **添加设备**：新设备登录页选「本机扫码登录」，用这台手机确认后登记为信任设备

传输：`自动` / `仅 Proto` / `仅 HTTP` 三选一；Proto 与 HTTP 端口都可改（默认 27008 / 27005）。自动模式默认走 Proto，1 秒内连不上才切 HTTP 兜底；「测试连接」返回协议 + 端口 + 延迟。

## 下一步实现

```text
Android 原生（本设计稿的直接落地）
  v35.14.0.x  HyperOS 4 手机        Kotlin + Compose + Rust JNI
  v35.15.0.x  HyperOS 4 平板        复用同一套 tokens，双栏/分屏

其他端重绘（v38 多端 UI 重绘）
  v38.0.0.0  token 冻结 / 组件清单 / 弹窗规范
  v38.1.x    Qt 重绘（首页 / 陪伴 / 生活 / 工具 / 我的）
  v38.2.x    Web / Electron 重绘
  v38.3.x    与 Android 原生逐页对齐
  v38.4.x    深色 / 大字体 / 无障碍 / 三端回归
```

详见 [v38 多端 UI 重绘](../../../versions/v38.md) 与手机设计计划 [HYPEROS-v35.13.md](../../v35/mobile/HYPEROS-v35.13.md)（文件名沿用旧编号，对应 v35.14 手机）。
