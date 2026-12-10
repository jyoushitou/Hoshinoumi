package dev.hoshinoumi.app.ui.screens

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.data.Demo
import dev.hoshinoumi.app.ui.components.NaoField
import dev.hoshinoumi.app.ui.components.NaoFootnote
import dev.hoshinoumi.app.ui.components.NaoGroup
import dev.hoshinoumi.app.ui.components.NaoPrimaryButton
import dev.hoshinoumi.app.ui.components.NaoSeg
import dev.hoshinoumi.app.ui.components.NaoSettingRow
import dev.hoshinoumi.app.ui.components.NaoSwitchRow
import dev.hoshinoumi.app.ui.components.PageTitle
import dev.hoshinoumi.app.ui.theme.Nao

@Composable
private fun Modifier.detailPage(): Modifier {
    val scroll = rememberScrollState()
    return this
        .fillMaxSize()
        .verticalScroll(scroll)
        .padding(horizontal = 18.dp)
        .padding(bottom = 100.dp)
}

@Composable
private fun BackRow(label: String, onBack: () -> Unit) {
    Text(
        "‹ $label",
        fontSize = 11.sp,
        color = Nao.Primary,
        modifier = Modifier.padding(top = 14.dp, bottom = 8.dp).clickable { onBack() },
    )
}

@Composable
fun SettingsScreen(onBack: () -> Unit, onLogout: () -> Unit) {
    Column(Modifier.detailPage()) {
        BackRow("我的", onBack)
        PageTitle("设置", "外观 / 悬浮窗 / 账号 / 缓存")

        NaoGroup("外观") {
            NaoSwitchRow("深色模式", "跟随系统时以系统为准", checked = false) {}
            NaoSwitchRow("跟随系统", null, checked = true) {}
            NaoSwitchRow("大字体", null, checked = false) {}
            NaoSettingRow("动效") {
                Text("完整", fontSize = 8.sp, color = Nao.Sub)
            }
        }

        NaoGroup("悬浮窗") {
            NaoSettingRow("显示方式", "关闭 / 悬浮球 / 灵动岛（只在手机端）") {}
            var overlay by remember { mutableStateOf(0) }
            NaoSeg(listOf("关闭", "悬浮球", "灵动岛"), overlay, Modifier.padding(bottom = 10.dp)) { overlay = it }
            NaoSwitchRow("悬浮在其他应用上层", "需要系统「显示在其他应用上层」权限", checked = true) {}
            NaoSwitchRow("未读提醒", "悬浮球显示数字，灵动岛显示小圆点", checked = true) {}
        }

        NaoGroup("账号与头像") {
            NaoSwitchRow("QQ 头像", "从 q1.qlogo.cn 拉取，失败时显示首字", checked = true) {}
            NaoSettingRow("当前身份", "${Demo.USER_NAME} · QQ 已绑定") {
                Text("同步", fontSize = 8.sp, color = Nao.Primary)
            }
            NaoSettingRow("退出登录", "清除本机会话，不影响服务端数据", onClick = onLogout) {
                Text("退出", fontSize = 8.sp, color = Nao.Rose)
            }
        }

        NaoGroup("本地缓存") {
            NaoSettingRow("已用 84.0 MB", "图片 51.2 · 语音 18.4 · 表情 9.8 · 其他 4.6") {
                Text("详情", fontSize = 8.sp, color = Nao.Primary)
            }
            Row(Modifier.fillMaxWidth().height(6.dp).clip(RoundedCornerShape(3.dp)).background(Nao.Surface2)) {
                Box(Modifier.weight(61f).fillMaxWidth().height(6.dp).background(Nao.Primary))
                Box(Modifier.weight(22f).fillMaxWidth().height(6.dp).background(Nao.Primary2))
                Box(Modifier.weight(12f).fillMaxWidth().height(6.dp).background(Nao.Mint))
                Box(Modifier.weight(5f).fillMaxWidth().height(6.dp).background(Nao.Amber))
            }
            NaoSettingRow("缓存路径", "/data/user/0/dev.hoshinoumi.app/files/media/") {
                Text("全部", fontSize = 8.sp, color = Nao.Primary)
            }
            NaoSwitchRow("自动清理", "表情 / 语音 30 天后删除，图片保留", checked = true) {}
            NaoSettingRow("清除聊天缓存", "只删本机媒体，不动服务端记忆") {
                Text("清除", fontSize = 8.sp, color = Nao.Rose)
            }
        }
        Spacer(Modifier.height(14.dp))
    }
}

@Composable
fun PrivacyScreen(onBack: () -> Unit, onLogout: () -> Unit) {
    Column(Modifier.detailPage()) {
        BackRow("我的", onBack)
        PageTitle("通知与隐私", "提醒 / 可见范围 / 数据")

        NaoGroup("通知") {
            NaoSwitchRow("定时提醒", null, checked = true) {}
            NaoSwitchRow("QQ 离线时推送客户端", null, checked = true) {}
            NaoSwitchRow("声音", null, checked = false) {}
        }
        NaoGroup("隐私") {
            NaoSwitchRow("关系 / 记忆仅 owner", "普通用户看不到关系与记忆，命令也仅主人可用", checked = true) {}
            NaoSwitchRow("命令仅主人可用", "非 owner 发送命令会被直接拒绝", checked = true) {}
        }
        NaoGroup("数据") {
            NaoSettingRow("导出我的数据", "记忆 / 关系 / 日记，JSON + 媒体，导出到本机") {
                Text("导出", fontSize = 8.sp, color = Nao.Primary)
            }
            NaoSettingRow("清空本机会话", "只清这台设备的登录状态，不动服务端", onClick = onLogout) {
                Text("清空", fontSize = 8.sp, color = Nao.Rose)
            }
        }
        Spacer(Modifier.height(14.dp))
    }
}

@Composable
fun AboutScreen(onBack: () -> Unit) {
    var showLicense by remember { mutableStateOf(false) }
    Column(Modifier.detailPage()) {
        BackRow("我的", onBack)
        PageTitle("关于", "版本 / 构建 / 开源")

        NaoGroup("关于") {
            NaoSettingRow("Hoshinoumi（REC）", "友利奈绪 · 星之海学园学生会室") {
                Text("v35.14", fontSize = 8.sp, color = Nao.Sub)
            }
            NaoSettingRow("设计与开发", Demo.USER_NAME) {
                Text("主页", fontSize = 8.sp, color = Nao.Primary)
            }
            NaoSettingRow("设计稿", "HyperOS 4 · Design Preview v1") {
                Text("DESIGN", fontSize = 8.sp, color = Nao.Sub)
            }
            NaoSettingRow("构建", "2026-12-08 · 36a1c9f · arm64-v8a") {}
            NaoSettingRow("开源协议", "MIT · 仅个人自托管使用", onClick = { showLicense = true }) {
                Text("查看", fontSize = 8.sp, color = Nao.Primary)
            }
        }

        Box(
            Modifier
                .fillMaxWidth()
                .padding(top = 10.dp)
                .clip(RoundedCornerShape(14.dp))
                .background(Nao.Surface2)
                .padding(horizontal = 12.dp, vertical = 10.dp),
        ) {
            Text(
                "致谢　NapCat · DeepSeek · 豆包 / 火山方舟 · Jetpack Compose · MiSans",
                fontSize = 7.sp,
                color = Nao.Sub,
                lineHeight = 12.sp,
            )
        }
        Text(
            "由 ${Demo.USER_NAME} 设计与开发 · 用爱发电\nHoshinoumi（REC）· 2026",
            fontSize = 7.sp,
            color = Nao.Sub,
            lineHeight = 12.sp,
            modifier = Modifier.fillMaxWidth().padding(top = 12.dp),
        )
    }

    if (showLicense) {
        AlertDialog(
            onDismissRequest = { showLicense = false },
            title = { Text("开源协议", fontSize = 15.sp, fontWeight = FontWeight.Bold) },
            text = {
                Column {
                    Text("MIT License", fontSize = 11.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
                    Spacer(Modifier.height(6.dp))
                    Text("Copyright (c) 2026 jyoushitou · Hoshinoumi (REC)", fontSize = 9.sp, color = Nao.Text2)
                    Spacer(Modifier.height(8.dp))
                    Text(
                        "Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files, to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies.",
                        fontSize = 8.5.sp,
                        color = Nao.Sub,
                        lineHeight = 13.sp,
                    )
                    Spacer(Modifier.height(8.dp))
                    Text("第三方：NapCat (MIT) · Jetpack Compose (Apache-2.0) · MiSans", fontSize = 8.sp, color = Nao.Sub)
                }
            },
            confirmButton = {
                TextButton(onClick = { showLicense = false }) { Text("关闭", fontSize = 11.sp) }
            },
        )
    }
}

private data class TrustedDevice(val name: String, val meta: String, val online: Boolean)

@Composable
fun DeviceScreen(onBack: () -> Unit, onScan: () -> Unit) {
    val devices = remember {
        mutableStateListOf(
            TrustedDevice("Qt 桌面端", "Windows · 35.13.4.1 · 在线", true),
            TrustedDevice("Web", "Chrome · 35.5 · 2 天前", false),
        )
    }
    Column(Modifier.detailPage()) {
        BackRow("我的", onBack)
        PageTitle("设备与连接", "登录状态 / 信任设备 / 传输")

        Column(
            Modifier
                .fillMaxWidth()
                .clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface)
                .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
                .padding(14.dp),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(
                    Modifier.size(44.dp).clip(RoundedCornerShape(15.dp))
                        .background(Brush.linearGradient(listOf(Color(0xFFDBEAFE), Color(0xFFC4B5FD)))),
                    contentAlignment = Alignment.Center,
                ) { Text("▣", fontSize = 17.sp, color = Color(0xFF1D4ED8)) }
                Spacer(Modifier.width(11.dp))
                Column(Modifier.weight(1f)) {
                    Text("Redmi K80 Pro", fontSize = 11.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
                    Text("HyperOS 4 · 778e2d99", fontSize = 8.sp, color = Nao.Sub)
                }
                Box(
                    Modifier.clip(CircleShape).background(Color(0xFFE9FBF3)).padding(horizontal = 8.dp, vertical = 4.dp),
                ) { Text("已登录", fontSize = 7.sp, color = Nao.Mint) }
            }
            Row(
                Modifier.fillMaxWidth().padding(top = 9.dp),
                horizontalArrangement = Arrangement.spacedBy(16.dp),
            ) {
                listOf("后端" to "127.0.0.1:27005", "传输" to "Proto · 27008 · 24ms", "登录于" to "今天 09:12").forEach { (k, v) ->
                    Column {
                        Text(k, fontSize = 7.sp, color = Nao.Sub)
                        Text(v, fontSize = 9.sp, color = Nao.Text2, modifier = Modifier.padding(top = 2.dp))
                    }
                }
            }
        }

        Row(
            Modifier.fillMaxWidth().padding(top = 16.dp, bottom = 9.dp),
            horizontalArrangement = Arrangement.SpaceBetween,
        ) {
            Text("已信任设备", fontSize = 12.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
            Text("${devices.size} 台", fontSize = 9.sp, color = Nao.Sub)
        }
        Column(
            Modifier
                .fillMaxWidth()
                .clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface)
                .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
                .padding(horizontal = 13.dp),
        ) {
            if (devices.isEmpty()) {
                Column(
                    Modifier.fillMaxWidth().padding(vertical = 18.dp),
                    horizontalAlignment = Alignment.CenterHorizontally,
                ) {
                    Box(
                        Modifier.size(46.dp).clip(RoundedCornerShape(16.dp)).background(Nao.PrimarySoft),
                        contentAlignment = Alignment.Center,
                    ) { Text("⌁", fontSize = 19.sp, color = Nao.Primary) }
                    Text("还没有信任设备", fontSize = 10.sp, fontWeight = FontWeight.Bold, color = Nao.Text, modifier = Modifier.padding(top = 9.dp))
                    Text("用这台手机扫新设备的码即可加入", fontSize = 7.5.sp, color = Nao.Sub, modifier = Modifier.padding(top = 4.dp))
                }
            }
            devices.forEachIndexed { index, device ->
                Row(Modifier.fillMaxWidth().padding(vertical = 11.dp), verticalAlignment = Alignment.CenterVertically) {
                    Box(
                        Modifier.size(34.dp).clip(RoundedCornerShape(12.dp)).background(Nao.PrimarySoft),
                        contentAlignment = Alignment.Center,
                    ) { Text(if (device.name.startsWith("Qt")) "▤" else "◫", fontSize = 13.sp, color = Nao.Primary) }
                    Spacer(Modifier.width(9.dp))
                    Column(Modifier.weight(1f)) {
                        Text(device.name, fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                        Text(device.meta, fontSize = 8.sp, color = Nao.Sub)
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        Box(
                            Modifier
                                .clip(RoundedCornerShape(9.dp))
                                .border(1.dp, Nao.Line, RoundedCornerShape(9.dp))
                                .background(Color.White)
                                .clickable {
                                    if (device.online) devices[index] = device.copy(meta = device.meta.replace("在线", "已下线"), online = false)
                                }
                                .padding(horizontal = 8.dp, vertical = 5.dp),
                        ) {
                            Text(if (device.online) "下线" else "已下线", fontSize = 7.5.sp, color = Nao.Text2)
                        }
                        Box(
                            Modifier
                                .clip(RoundedCornerShape(9.dp))
                                .border(1.dp, Color(0xFFF4D4D4), RoundedCornerShape(9.dp))
                                .background(Color(0xFFFFF8F8))
                                .clickable { devices.removeAt(index) }
                                .padding(horizontal = 8.dp, vertical = 5.dp),
                        ) { Text("删除信任", fontSize = 7.5.sp, color = Color(0xFFB91C1C)) }
                    }
                }
                if (index < devices.lastIndex) {
                    Box(Modifier.fillMaxWidth().height(1.dp).background(Nao.Line))
                }
            }
        }
        NaoFootnote(
            listOf(
                "下线 = 结束该设备的登录会话，信任关系保留，下次可直接登录。",
                "删除信任 = 撤销设备凭证，再次登录需要主人重新生成 setup code。",
            ),
        )

        Text("添加设备", fontSize = 12.sp, fontWeight = FontWeight.Bold, color = Nao.Text, modifier = Modifier.padding(top = 16.dp, bottom = 9.dp))
        Column(
            Modifier
                .fillMaxWidth()
                .clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface)
                .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
                .padding(15.dp),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(
                    Modifier.size(46.dp).clip(RoundedCornerShape(15.dp))
                        .background(Brush.linearGradient(listOf(Color(0xFFE8F0FF), Color(0xFFF1E9FF)))),
                    contentAlignment = Alignment.Center,
                ) { Text("▣", fontSize = 19.sp, color = Nao.Primary) }
                Spacer(Modifier.width(11.dp))
                Column {
                    Text("扫码添加新设备", fontSize = 10.5.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
                    Text(
                        "用这台手机扫新设备登录页的二维码，确认后自动登记为信任设备",
                        fontSize = 8.sp,
                        color = Nao.Sub,
                        lineHeight = 12.sp,
                        modifier = Modifier.padding(top = 3.dp),
                    )
                }
            }
            Spacer(Modifier.height(13.dp))
            NaoPrimaryButton("开始扫码", onClick = onScan)
        }
        Spacer(Modifier.height(14.dp))
    }
}

@Composable
fun ScanConfirmScreen(onBack: () -> Unit, onConfirm: () -> Unit) {
    Column(Modifier.detailPage()) {
        BackRow("设备与连接", onBack)
        PageTitle("扫码确认", "确认新设备登录")
        NaoField("设备名", "Redmi Note 15", {}, prefix = "▣")
        Spacer(Modifier.height(10.dp))
        Text(
            "扫码后在这里确认新设备的登录请求；确认后它会被登记为一台信任设备。",
            fontSize = 8.sp,
            color = Nao.Sub,
            lineHeight = 12.sp,
        )
        Spacer(Modifier.height(14.dp))
        NaoPrimaryButton("确认登录", onClick = onConfirm)
    }
}