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
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.data.Conversation
import dev.hoshinoumi.app.ui.components.Tag
import dev.hoshinoumi.app.ui.theme.Nao

private data class Msg(val mine: Boolean, val text: String, val meta: String)

/** 聊天页：头部随会话切换，右上角可回会话列表。 */
@Composable
fun ChatScreen(conversation: Conversation, onBack: () -> Unit, onSessions: () -> Unit) {
    val messages = listOf(
        Msg(false, "你回来啦。今天外面有点冷，先喝点热的吧。", "20:58 已读"),
        Msg(true, "嗯，今天那个方案终于过了。", "20:59 已读"),
        Msg(false, "那很好啊。你上次说怕过不了，我还记着呢。要不要把这件事记进「今天值得高兴的事」？", "21:01 已读"),
        Msg(true, "好，顺便帮我看下这个月还剩多少。", "21:03 已读"),
        Msg(false, "本月收入 ¥8,000，支出 ¥3,200，存钱 ¥1,500，结余 ¥3,300。旅行目标已经 60% 了。", "21:03 财务摘要 · 仅主人私聊"),
    )

    Column(Modifier.fillMaxSize()) {
        // 顶部
        Column(Modifier.fillMaxWidth().padding(horizontal = 18.dp).padding(top = 12.dp)) {
            Text("‹ 返回", fontSize = 10.sp, color = Nao.Primary, modifier = Modifier.clickable { onBack() })
            Spacer(Modifier.height(8.dp))
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(
                    Modifier.size(40.dp).clip(RoundedCornerShape(14.dp)).background(Nao.PrimarySoft),
                    contentAlignment = Alignment.Center,
                ) { Text(conversation.short, fontSize = 15.sp, fontWeight = FontWeight.Bold, color = Nao.Primary) }
                Spacer(Modifier.width(10.dp))
                Column(Modifier.weight(1f)) {
                    Text(conversation.name, fontSize = 14.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
                    Text(conversation.meta, fontSize = 8.sp, color = Nao.Sub)
                }
                IconBtn("☰") { onSessions() }
                Spacer(Modifier.width(6.dp))
                IconBtn("⌕") {}
                Spacer(Modifier.width(6.dp))
                IconBtn("⋯") {}
            }
            Spacer(Modifier.height(9.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                Tag("● 本地后端 · 24ms", Nao.Mint, Color(0xFFE9FBF3))
                Tag("Proto", Nao.Text2, Nao.Surface2)
                Tag("记忆 62", Nao.Text2, Nao.Surface2)
            }
            Spacer(Modifier.height(10.dp))
            Text("今天 · 记忆同步", fontSize = 8.sp, color = Nao.Sub, modifier = Modifier.fillMaxWidth(), textAlign = androidx.compose.ui.text.style.TextAlign.Center)
            Spacer(Modifier.height(8.dp))
        }

        // 消息列表
        Column(
            Modifier
                .weight(1f)
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 18.dp),
        ) {
            messages.forEach { m ->
                Row(
                    Modifier.fillMaxWidth().padding(vertical = 5.dp),
                    horizontalArrangement = if (m.mine) Arrangement.End else Arrangement.Start,
                ) {
                    if (!m.mine) {
                        Box(
                            Modifier.size(26.dp).clip(CircleShape).background(Nao.PrimarySoft),
                            contentAlignment = Alignment.Center,
                        ) { Text(conversation.short, fontSize = 10.sp, color = Nao.Primary) }
                        Spacer(Modifier.width(7.dp))
                    }
                    Column(horizontalAlignment = if (m.mine) Alignment.End else Alignment.Start) {
                        Box(
                            Modifier
                                .clip(
                                    RoundedCornerShape(
                                        topStart = 16.dp,
                                        topEnd = 16.dp,
                                        bottomStart = if (m.mine) 16.dp else 5.dp,
                                        bottomEnd = if (m.mine) 5.dp else 16.dp,
                                    )
                                )
                                .background(
                                    if (m.mine) Brush.linearGradient(listOf(Nao.Primary, Nao.Primary))
                                    else Brush.linearGradient(listOf(Nao.Surface, Nao.Surface))
                                )
                                .border(1.dp, if (m.mine) Color.Transparent else Nao.Line, RoundedCornerShape(16.dp))
                                .padding(horizontal = 12.dp, vertical = 9.dp),
                        ) {
                            Text(
                                m.text,
                                fontSize = 10.sp,
                                color = if (m.mine) Color.White else Nao.Text,
                                lineHeight = 16.sp,
                            )
                        }
                        Text(m.meta, fontSize = 7.sp, color = Nao.Sub, modifier = Modifier.padding(top = 3.dp))
                    }
                    if (m.mine) {
                        Spacer(Modifier.width(7.dp))
                        Box(
                            Modifier.size(26.dp).clip(CircleShape).background(Nao.PrimarySoft),
                            contentAlignment = Alignment.Center,
                        ) { Text("你", fontSize = 9.sp, color = Nao.Primary) }
                    }
                }
            }
            Spacer(Modifier.height(12.dp))
        }

        // 输入条
        Row(
            Modifier
                .fillMaxWidth()
                .padding(horizontal = 18.dp)
                .padding(bottom = 12.dp)
                .clip(RoundedCornerShape(22.dp))
                .background(Nao.Surface)
                .border(1.dp, Nao.Line, RoundedCornerShape(22.dp))
                .padding(horizontal = 8.dp, vertical = 6.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Box(
                Modifier.size(28.dp).clip(CircleShape).border(1.dp, Nao.Line, CircleShape),
                contentAlignment = Alignment.Center,
            ) { Text("+", fontSize = 14.sp, color = Nao.Text2) }
            Spacer(Modifier.width(8.dp))
            Text("和${conversation.name.take(2)}说点什么…", fontSize = 9.5.sp, color = Nao.Sub, modifier = Modifier.weight(1f))
            Box(
                Modifier.size(34.dp).clip(CircleShape)
                    .background(Brush.linearGradient(listOf(Nao.Primary, Nao.Primary2))),
                contentAlignment = Alignment.Center,
            ) { Text("➤", fontSize = 13.sp, color = Color.White) }
        }
    }
}

@Composable
private fun IconBtn(glyph: String, onClick: () -> Unit) {
    Box(
        Modifier.size(34.dp).clip(CircleShape).background(Color.White).border(1.dp, Nao.Line, CircleShape)
            .clickable { onClick() },
        contentAlignment = Alignment.Center,
    ) { Text(glyph, fontSize = 13.sp, color = Nao.Text2) }
}
