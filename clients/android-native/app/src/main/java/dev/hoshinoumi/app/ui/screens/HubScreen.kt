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
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width

import androidx.compose.foundation.rememberScrollState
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
import dev.hoshinoumi.app.ui.components.PageTitle
import dev.hoshinoumi.app.ui.components.SectionTitle
import dev.hoshinoumi.app.ui.components.rememberStagger
import dev.hoshinoumi.app.ui.theme.Nao

private val HubCardHeight = 108.dp

data class HubEntry(
    val route: String,
    val glyph: String,
    val title: String,
    val caption: String,
    val tint: Color = Nao.Primary,
    val tintBg: Color = Nao.PrimarySoft,
)

/** 陪伴 / 生活 / 工具 / 我的 四个一级页共用的骨架。 */
@Composable
fun HubScreen(
    title: String,
    subtitle: String,
    heroTag: String,
    heroTitle: String,
    heroCaption: String,
    entries: List<HubEntry>,
    recentTitle: String,
    recents: List<Pair<String, String>>,
    onOpen: (String) -> Unit,
) {
    Column(
        Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 18.dp)
            .padding(bottom = 100.dp),
    ) {
        Spacer(Modifier.height(8.dp))
        PageTitle(title, subtitle)
        Box(Modifier.then(rememberStagger(0))) { HeroBanner(heroTag, heroTitle, heroCaption) }
        Spacer(Modifier.height(10.dp))
        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            entries.chunked(2).forEachIndexed { rowIndex, row ->
                Row(
                    modifier = Modifier.fillMaxWidth().then(rememberStagger(rowIndex + 1)),
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    if (row.size == 1) {
                        // 落单的最后一张横向铺满，不留半格空白
                        WideHubCard(row.first(), onOpen)
                    } else {
                        row.forEach { entry -> HubCard(entry, Modifier.weight(1f), onOpen) }
                    }
                }
            }
        }
        Column(Modifier.then(rememberStagger(entries.chunked(2).size + 1))) {
        SectionTitle(recentTitle, "清空")
        Column(
            Modifier
                .fillMaxWidth()
                .clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface)
                .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
                .padding(horizontal = 13.dp),
        ) {
            recents.forEach { (a, b) ->
                Row(Modifier.fillMaxWidth().padding(vertical = 11.dp), verticalAlignment = Alignment.CenterVertically) {
                    Column(Modifier.weight(1f)) {
                        Text(a, fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                        Text(b, fontSize = 8.sp, color = Nao.Sub)
                    }
                    Text("›", fontSize = 12.sp, color = Nao.Sub)
                }
            }
        }
        }
        Spacer(Modifier.height(16.dp))
    }
}

@Composable
private fun HubCard(entry: HubEntry, modifier: Modifier = Modifier, onOpen: (String) -> Unit) {
    Column(
        modifier = modifier
            .clip(RoundedCornerShape(18.dp))
            .background(Nao.Surface)
            .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
            .clickable { onOpen(entry.route) }
            .heightIn(min = HubCardHeight)
            .padding(13.dp),
        verticalArrangement = Arrangement.Center,
    ) {
        HubGlyph(entry)
        Spacer(Modifier.height(8.dp))
        Text(entry.title, fontSize = 11.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
        Text(entry.caption, fontSize = 8.sp, color = Nao.Sub)
    }
}

/** 单数行最后一张：横向铺满整行（图标 + 文案 + 箭头）。 */
@Composable
private fun WideHubCard(entry: HubEntry, onOpen: (String) -> Unit) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(18.dp))
            .background(Nao.Surface)
            .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
            .clickable { onOpen(entry.route) }
            .heightIn(min = HubCardHeight)
            .padding(horizontal = 14.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        HubGlyph(entry)
        Spacer(Modifier.width(11.dp))
        Column(Modifier.weight(1f)) {
            Text(entry.title, fontSize = 11.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
            Spacer(Modifier.height(2.dp))
            Text(entry.caption, fontSize = 8.sp, color = Nao.Sub)
        }
        Text("›", fontSize = 13.sp, color = Nao.Sub)
    }
}

@Composable
private fun HubGlyph(entry: HubEntry) {
    Box(
        Modifier
            .size(30.dp)
            .clip(RoundedCornerShape(11.dp))
            .background(entry.tintBg),
        contentAlignment = Alignment.Center,
    ) {
        Text(entry.glyph, fontSize = 14.sp, color = entry.tint)
    }
}

@Composable
private fun HeroBanner(tag: String, title: String, caption: String) {
    Box(
        Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(24.dp))
            .background(
                Brush.linearGradient(listOf(Color(0xFFEAF7F1), Color(0xFFEEF4FF)))
            )
            .border(1.dp, Color(0xFFE4F0FA), RoundedCornerShape(24.dp))
            .padding(16.dp),
    ) {
        Column(Modifier.fillMaxWidth(0.82f)) {
            Text(tag, fontSize = 7.5.sp, letterSpacing = 1.2.sp, color = Nao.Mint)
            Spacer(Modifier.height(6.dp))
            Text(title, fontSize = 19.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
            Spacer(Modifier.height(4.dp))
            Text(caption, fontSize = 9.sp, color = Nao.Text2, lineHeight = 14.sp)
        }
    }
}

@Composable
fun PlaceholderScreen(
    title: String,
    subtitle: String,
    onBack: () -> Unit,
    note: String = "骨架已就位，业务逻辑待接后端（Proto / HTTP）。",
) {
    Column(
        Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 18.dp)
            .padding(bottom = 100.dp),
    ) {
        Spacer(Modifier.height(8.dp))
        Text("‹ 返回", fontSize = 11.sp, color = Nao.Primary, modifier = Modifier.clickable { onBack() })
        Spacer(Modifier.height(8.dp))
        PageTitle(title, subtitle)
        Box(
            Modifier
                .fillMaxWidth()
                .clip(RoundedCornerShape(18.dp))
                .background(Nao.Surface)
                .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
                .padding(16.dp),
        ) {
            Column {
                Text("待实现", fontSize = 11.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
                Spacer(Modifier.height(6.dp))
                Text(note, fontSize = 9.5.sp, color = Nao.Text2, lineHeight = 15.sp)
            }
        }
        Spacer(Modifier.height(14.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            listOf("加载态", "空态", "错误态").forEach { state ->
                Box(
                    Modifier
                        .clip(RoundedCornerShape(10.dp))
                        .background(Nao.Surface2)
                        .padding(horizontal = 10.dp, vertical = 6.dp),
                ) { Text(state, fontSize = 8.sp, color = Nao.Sub) }
            }
        }
    }
}
