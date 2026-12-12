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
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.data.Conversation
import dev.hoshinoumi.app.ui.components.PageTitle
import dev.hoshinoumi.app.ui.components.rememberStagger
import dev.hoshinoumi.app.ui.theme.Nao

private fun toneColor(tone: String): Pair<Color, Color> = when (tone) {
    "mint" -> Nao.Mint to Color(0xFFE9FBF3)
    "amber" -> Nao.Amber to Color(0xFFFFF7E8)
    "violet" -> Nao.Primary2 to Color(0xFFF3EDFF)
    else -> Nao.Primary to Nao.PrimarySoft
}

/** 会话列表：模式会话 + QQ 会话 + 后端连接。 */
@Composable
fun SessionsScreen(
    conversations: List<Conversation>,
    loading: Boolean,
    onBack: () -> Unit,
    onOpen: (Conversation) -> Unit,
) {
    Column(
        Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 18.dp)
            .padding(bottom = 100.dp),
    ) {
        Text(
            "‹ 陪伴",
            fontSize = 11.sp,
            color = Nao.Primary,
            modifier = Modifier.padding(top = 14.dp, bottom = 8.dp).clip(RoundedCornerShape(8.dp))
                .clickable { onBack() },
        )
        PageTitle("会话", "模式会话 / QQ 会话 / 群聊")

        // 搜索条（占位）
        Row(
            Modifier
                .fillMaxWidth()
                .height(40.dp)
                .clip(RoundedCornerShape(14.dp))
                .background(Color.White)
                .border(1.dp, Nao.Line, RoundedCornerShape(14.dp))
                .padding(horizontal = 12.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text("⌕", fontSize = 12.sp, color = Nao.Sub)
            Spacer(Modifier.width(8.dp))
            Text("搜索会话 / 记忆 / 命令", fontSize = 9.sp, color = Nao.Sub, modifier = Modifier.weight(1f))
            Text("⌘K", fontSize = 8.sp, color = Nao.Sub)
        }

        SectionTitle("模式会话", "CODE", 1)
        Column(
            Modifier.fillMaxWidth().then(rememberStagger(1)).clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface).border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(horizontal = 13.dp),
        ) {
            Row(Modifier.fillMaxWidth().padding(vertical = 11.dp), verticalAlignment = Alignment.CenterVertically) {
                Ico("⌘", Nao.Primary2 to Color(0xFFF3EDFF))
                Spacer(Modifier.width(10.dp))
                Column(Modifier.weight(1f)) {
                    Text("代码模式", fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                    Text("独立会话 · 记忆共享", fontSize = 8.sp, color = Nao.Sub)
                }
                Text("CODE", fontSize = 7.sp, color = Nao.Sub)
            }
        }

        SectionTitle("QQ 会话", if (loading) "同步中…" else "同步中", 2)
        Column(
            Modifier.fillMaxWidth().then(rememberStagger(2)).clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface).border(1.dp, Nao.Line, RoundedCornerShape(18.dp)).padding(horizontal = 13.dp),
        ) {
            conversations.forEachIndexed { index, c ->
                val (fg, bg) = toneColor(
                    when (index % 4) { 1 -> "mint"; 2 -> "amber"; 3 -> "violet"; else -> "" }
                )
                Row(
                    Modifier.fillMaxWidth().clickable { onOpen(c) }.padding(vertical = 11.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    Ico(c.short, fg to bg)
                    Spacer(Modifier.width(10.dp))
                    Column(Modifier.weight(1f)) {
                        Text(c.name, fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                        Text(c.last, fontSize = 8.sp, color = Nao.Sub, maxLines = 1)
                    }
                    Column(horizontalAlignment = Alignment.End) {
                        Text(c.time, fontSize = 8.sp, color = Nao.Sub)
                        if (c.unread > 0) {
                            Spacer(Modifier.height(3.dp))
                            Box(
                                Modifier.clip(CircleShape).background(Nao.Primary)
                                    .padding(horizontal = 5.dp, vertical = 1.dp),
                            ) { Text("${c.unread}", fontSize = 7.sp, color = Color.White) }
                        }
                    }
                }
                if (index < conversations.lastIndex) Box(Modifier.fillMaxWidth().height(1.dp).background(Nao.Line))
            }
        }

        Column(
            Modifier
                .fillMaxWidth()
                .padding(top = 14.dp)
                .clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface)
                .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
                .padding(13.dp),
        ) {
            Text("后端连接", fontSize = 7.5.sp, color = Nao.Sub)
            Row(Modifier.padding(vertical = 6.dp), verticalAlignment = Alignment.CenterVertically) {
                Box(Modifier.size(6.dp).clip(CircleShape).background(Nao.Mint))
                Spacer(Modifier.width(5.dp))
                Text("已连接 · schema 35", fontSize = 9.5.sp, color = Nao.Mint)
            }
            Text("127.0.0.1:27004 · 42ms · owner", fontSize = 7.5.sp, color = Nao.Sub)
        }
        Spacer(Modifier.height(16.dp))
    }
}

@Composable
private fun Ico(text: String, colors: Pair<Color, Color>) {
    Box(
        Modifier.size(34.dp).clip(RoundedCornerShape(12.dp)).background(colors.second),
        contentAlignment = Alignment.Center,
    ) { Text(text, fontSize = 13.sp, fontWeight = FontWeight.Bold, color = colors.first) }
}

@Composable
private fun SectionTitle(title: String, trailing: String, index: Int) {
    Row(
        Modifier.fillMaxWidth().then(rememberStagger(index)).padding(top = 16.dp, bottom = 9.dp),
        horizontalArrangement = Arrangement.SpaceBetween,
    ) {
        Text(title, fontSize = 12.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
        Text(trailing, fontSize = 9.sp, color = Nao.Sub)
    }
}
