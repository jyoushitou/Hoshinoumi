package dev.hoshinoumi.app.ui.screens

import androidx.compose.foundation.Canvas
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
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.ui.components.BrandStar
import dev.hoshinoumi.app.ui.components.NaoField
import dev.hoshinoumi.app.ui.components.NaoGhostButton
import dev.hoshinoumi.app.ui.components.NaoPrimaryButton
import dev.hoshinoumi.app.ui.components.NaoSeg
import dev.hoshinoumi.app.ui.theme.Nao
import kotlin.random.Random

private val AuthBg = Brush.verticalGradient(
    listOf(Color(0xFFEEF4FF), Color(0xFFF6F2FF), Nao.Bg),
)

@Composable
private fun AuthScaffold(content: @Composable () -> Unit) {
    Box(Modifier.fillMaxSize().background(AuthBg)) {
        Column(
            Modifier
                .fillMaxSize()
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 22.dp)
                .padding(bottom = 26.dp),
        ) { content() }
    }
}

@Composable
private fun BrandHead(title: String, subtitle: String) {
    Column(Modifier.fillMaxWidth().padding(top = 12.dp), horizontalAlignment = Alignment.CenterHorizontally) {
        Box(
            Modifier
                .size(46.dp)
                .clip(RoundedCornerShape(19.dp))
                .background(Color.White.copy(alpha = 0.8f))
                .border(1.dp, Color.White, RoundedCornerShape(19.dp)),
            contentAlignment = Alignment.Center,
        ) { BrandStar(size = 30.dp) }
        Spacer(Modifier.height(7.dp))
        Text(title, fontSize = 21.sp, fontWeight = FontWeight.Bold, color = Nao.Text, letterSpacing = (-0.5).sp)
        Spacer(Modifier.height(4.dp))
        Text(subtitle, fontSize = 8.5.sp, color = Nao.Sub, letterSpacing = 0.4.sp)
    }
}

@Composable
private fun AuthCard(content: @Composable () -> Unit) {
    Column(
        Modifier
            .fillMaxWidth()
            .padding(top = 12.dp)
            .clip(RoundedCornerShape(22.dp))
            .background(Color.White.copy(alpha = 0.82f))
            .border(1.dp, Color.White, RoundedCornerShape(22.dp))
            .padding(12.dp),
    ) { content() }
}

@Composable
fun LoginScreen(
    error: String? = null,
    onLogin: (host: String, httpPort: String, protoPort: String, qq: String, pwd: String) -> Unit,
    onRegister: () -> Unit,
    onScan: () -> Unit,
) {
    var host by remember { mutableStateOf("10.0.2.2") }
    var qq by remember { mutableStateOf("") }
    var pwd by remember { mutableStateOf("") }
    var showPwd by remember { mutableStateOf(false) }
    var transport by remember { mutableStateOf(0) }
    var protoPort by remember { mutableStateOf("27008") }
    var httpPort by remember { mutableStateOf("27005") }
    var chip by remember { mutableStateOf("未连接") }
    var chipOk by remember { mutableStateOf(false) }

    AuthScaffold {
        BrandHead("Hoshinoumi", "HYPEROS 4 · 与你在一起")
        AuthCard {
            NaoField(
                label = "服务器",
                value = host,
                onValueChange = { host = it },
                prefix = "⌁",
                trailing = {
                    Box(
                        Modifier
                            .clip(CircleShape)
                            .background(if (chipOk) Color(0xFFE9FBF3) else Color(0xFFF1F5FB))
                            .padding(horizontal = 7.dp, vertical = 3.dp),
                    ) {
                        Text(
                            chip,
                            fontSize = 7.sp,
                            color = if (chipOk) Nao.Mint else Nao.Sub,
                        )
                    }
                },
            )
            Spacer(Modifier.height(9.dp))

            Text("传输方式", fontSize = 8.sp, color = Nao.Sub, modifier = Modifier.padding(start = 2.dp, bottom = 5.dp))
            NaoSeg(listOf("自动", "仅 Proto", "仅 HTTP"), transport) { transport = it }
            Spacer(Modifier.height(7.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(7.dp)) {
                Box(Modifier.weight(1f).alphaDim(transport == 2)) {
                    NaoField("Proto", protoPort, { protoPort = it }, keyboard = androidx.compose.ui.text.input.KeyboardType.Number, prefix = "P")
                }
                Box(Modifier.weight(1f).alphaDim(transport == 1)) {
                    NaoField("HTTP", httpPort, { httpPort = it }, keyboard = androidx.compose.ui.text.input.KeyboardType.Number, prefix = "H")
                }
            }
            Text(
                "自动：默认走 Proto，1 秒内连不上才切 HTTP 兜底；端口可改。",
                fontSize = 7.5.sp,
                color = Nao.Sub,
                lineHeight = 12.sp,
                modifier = Modifier.padding(start = 2.dp, top = 6.dp, bottom = 10.dp),
            )

            NaoField("QQ 号", qq, { qq = it }, placeholder = "你的 QQ 号", prefix = "◗", keyboard = androidx.compose.ui.text.input.KeyboardType.Number)
            Spacer(Modifier.height(9.dp))
            NaoField(
                label = "密码",
                value = pwd,
                onValueChange = { pwd = it },
                placeholder = "登录密码",
                prefix = "•",
                password = !showPwd,
                trailing = {
                    Text(
                        if (showPwd) "隐藏" else "显示",
                        fontSize = 8.sp,
                        color = Nao.Sub,
                        modifier = Modifier.clickable { showPwd = !showPwd },
                    )
                },
            )

            Row(
                Modifier.fillMaxWidth().padding(top = 10.dp, bottom = 3.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Box(Modifier.size(13.dp).clip(RoundedCornerShape(4.dp)).background(Nao.Primary))
                Spacer(Modifier.width(6.dp))
                Text("记住我", fontSize = 8.5.sp, color = Nao.Text2)
                Spacer(Modifier.weight(1f))
                Text(
                    "测试连接",
                    fontSize = 8.sp,
                    color = Nao.Primary,
                    modifier = Modifier.clickable {
                        val ok = transport != 2
                        chipOk = ok
                        chip = if (ok) "Proto · $protoPort · 24ms" else "HTTP · $httpPort · 87ms"
                    },
                )
                Spacer(Modifier.width(12.dp))
                Text("忘记密码", fontSize = 8.sp, color = Nao.Primary)
            }

            Spacer(Modifier.height(8.dp))
            NaoPrimaryButton("登录") { onLogin(host, httpPort, protoPort, qq, pwd) }

            Row(
                Modifier.fillMaxWidth().padding(vertical = 7.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Box(Modifier.weight(1f).height(1.dp).background(Color(0x14121826)))
                Text("或", fontSize = 7.5.sp, color = Nao.Sub, modifier = Modifier.padding(horizontal = 8.dp))
                Box(Modifier.weight(1f).height(1.dp).background(Color(0x14121826)))
            }

            NaoGhostButton("首次使用 · 用 setup code 注册", onClick = onRegister)
            Spacer(Modifier.height(7.dp))
            NaoGhostButton("信任设备扫码登录   HyperOS 4", onClick = onScan)
        }
        Text(
            "仅个人自托管使用 · 数据不出本机\nHoshinoumi v35.14",
            fontSize = 7.sp,
            color = Nao.Sub,
            lineHeight = 12.sp,
            modifier = Modifier.fillMaxWidth().padding(top = 12.dp),
        )
    }
}

@Composable
fun RegisterScreen(onBack: () -> Unit, onDone: () -> Unit) {
    var name by remember { mutableStateOf("") }
    var qq by remember { mutableStateOf("") }
    var code by remember { mutableStateOf("") }
    var pwd by remember { mutableStateOf("") }
    var pwd2 by remember { mutableStateOf("") }

    AuthScaffold {
        Text(
            "‹ 登录",
            fontSize = 11.sp,
            color = Nao.Primary,
            modifier = Modifier.padding(top = 16.dp).clickable { onBack() },
        )
        BrandHead("首次绑定", "setup code 由主人用 !adduser 生成")
        AuthCard {
            Row(Modifier.fillMaxWidth().padding(bottom = 14.dp), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                listOf(Nao.Primary, Nao.Primary, Color(0xFFE7EDF7)).forEach { c ->
                    Box(Modifier.weight(1f).height(3.dp).clip(RoundedCornerShape(3.dp)).background(c))
                }
            }
            NaoField("昵称", name, { name = it }, placeholder = "怎么称呼你", prefix = "☺")
            Spacer(Modifier.height(9.dp))
            NaoField("QQ 号", qq, { qq = it }, placeholder = "用于接收消息的 QQ", prefix = "◗")
            Spacer(Modifier.height(9.dp))
            NaoField("setup code", code, { code = it }, placeholder = "8 位一次性码", prefix = "#")
            Text(
                "在机器人主人账号发送 !adduser 你的QQ，会返回一个一次性 setup code，24 小时内有效。",
                fontSize = 7.5.sp,
                color = Nao.Sub,
                lineHeight = 12.sp,
                modifier = Modifier.padding(start = 2.dp, top = 6.dp, bottom = 10.dp),
            )
            NaoField("设置密码", pwd, { pwd = it }, placeholder = "至少 8 位", prefix = "•", password = true)
            Spacer(Modifier.height(9.dp))
            NaoField("确认密码", pwd2, { pwd2 = it }, placeholder = "再输一次", prefix = "•", password = true)
            Row(Modifier.fillMaxWidth().padding(vertical = 12.dp), verticalAlignment = Alignment.CenterVertically) {
                Box(Modifier.size(13.dp).clip(RoundedCornerShape(4.dp)).background(Nao.Primary))
                Spacer(Modifier.width(6.dp))
                Text("同意《使用条款》", fontSize = 8.5.sp, color = Nao.Text2)
            }
            NaoPrimaryButton("完成注册", onClick = onDone)
        }
        Text(
            "注册后只有你能看到关系与记忆\n其他人只会看到普通聊天",
            fontSize = 7.sp,
            color = Nao.Sub,
            lineHeight = 12.sp,
            modifier = Modifier.fillMaxWidth().padding(top = 12.dp),
        )
    }
}

@Composable
fun ScanScreen(onBack: () -> Unit, onPassword: () -> Unit) {
    AuthScaffold {
        Text(
            "‹ 登录",
            fontSize = 11.sp,
            color = Nao.Primary,
            modifier = Modifier.padding(top = 16.dp).clickable { onBack() },
        )
        Column(Modifier.fillMaxWidth().padding(top = 14.dp)) {
            Text("扫码登录", fontSize = 19.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
            Text("用已信任设备确认，免密码", fontSize = 9.sp, color = Nao.Sub, modifier = Modifier.padding(top = 3.dp))
        }

        Column(
            Modifier.fillMaxWidth().padding(top = 18.dp),
            horizontalAlignment = Alignment.CenterHorizontally,
        ) {
            Box(
                Modifier
                    .clip(CircleShape)
                    .background(Color(0xFFF3EDFF))
                    .border(1.dp, Color(0xFFE7DDFF), CircleShape)
                    .padding(horizontal = 9.dp, vertical = 4.dp),
            ) {
                Text("HyperOS 4 · 自研平板 · 手机浏览器", fontSize = 7.sp, fontWeight = FontWeight.SemiBold, color = Nao.Primary2)
            }
            Spacer(Modifier.height(12.dp))

            Box(
                Modifier
                    .size(196.dp)
                    .clip(RoundedCornerShape(24.dp))
                    .background(Color.White)
                    .border(1.dp, Color(0xFFE7EDF7), RoundedCornerShape(24.dp)),
                contentAlignment = Alignment.Center,
            ) {
                QrPattern(150.dp)
                CornerBracket(Alignment.TopStart)
                CornerBracket(Alignment.TopEnd)
                CornerBracket(Alignment.BottomStart)
                CornerBracket(Alignment.BottomEnd)
                Box(
                    Modifier
                        .size(44.dp)
                        .clip(RoundedCornerShape(14.dp))
                        .background(Color.White),
                    contentAlignment = Alignment.Center,
                ) { BrandStar(size = 26.dp) }
            }

            Spacer(Modifier.height(16.dp))
            Text("用信任设备扫码", fontSize = 14.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
            Spacer(Modifier.height(5.dp))
            Text(
                "打开已信任设备上的「我的 → 设备与连接 → 扫码确认」，对准上方二维码；确认后本机自动登录并登记为信任设备。手机端都能扫，电脑端不行。",
                fontSize = 8.sp,
                color = Nao.Sub,
                lineHeight = 13.sp,
            )
            Spacer(Modifier.height(11.dp))
            Box(
                Modifier
                    .clip(CircleShape)
                    .background(Color(0xFFF1F5FB))
                    .padding(horizontal = 10.dp, vertical = 4.dp),
            ) { Text("有效期 60s · 剩余 52s", fontSize = 8.sp, color = Nao.Text2) }

            Spacer(Modifier.height(16.dp))
            NaoGhostButton("刷新二维码") {}
            Spacer(Modifier.height(7.dp))
            NaoGhostButton("改用账号密码登录", onClick = onPassword)
        }
    }
}

private fun Modifier.alphaDim(dim: Boolean): Modifier =
    if (dim) this.alpha(0.45f) else this

@Composable
private fun QrPattern(size: androidx.compose.ui.unit.Dp) {
    val random = remember { Random(20261208) }
    val cells = remember {
        List(12) { x -> List(12) { y -> random.nextBoolean() } }
    }
    Canvas(Modifier.size(size)) {
        val unit = this.size.minDimension / 12f
        for (x in 0 until 12) {
            for (y in 0 until 12) {
                if (cells[x][y] && !(x in 4..7 && y in 4..7)) {
                    drawRect(
                        color = Color(0xFF121826),
                        topLeft = Offset(x * unit, y * unit),
                        size = Size(unit, unit),
                    )
                }
            }
        }
    }
}

@Composable
private fun androidx.compose.foundation.layout.BoxScope.CornerBracket(alignment: Alignment) {
    Box(
        Modifier
            .align(alignment)
            .padding(10.dp)
            .size(16.dp)
            .border(
                width = 2.dp,
                color = Nao.Primary,
                shape = RoundedCornerShape(
                    topStart = if (alignment == Alignment.TopStart) 4.dp else 0.dp,
                    topEnd = if (alignment == Alignment.TopEnd) 4.dp else 0.dp,
                    bottomStart = if (alignment == Alignment.BottomStart) 4.dp else 0.dp,
                    bottomEnd = if (alignment == Alignment.BottomEnd) 4.dp else 0.dp,
                ),
            ),
    )
}
