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
import androidx.compose.foundation.layout.offset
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
import dev.hoshinoumi.app.data.ProfileData
import dev.hoshinoumi.app.ui.components.PageTitle
import dev.hoshinoumi.app.ui.components.rememberStagger
import dev.hoshinoumi.app.ui.theme.Nao

data class HubEntry(
    val route: String,
    val glyph: String,
    val title: String,
    val caption: String,
    val tint: Color = Nao.Primary,
    val tintBg: Color = Nao.PrimarySoft,
)

/** 对应设计稿 .hub-hero：渐变底 + 右上角装饰圆。 */
data class HubHero(
    val tag: String,
    val tagColor: Color,
    val title: String,
    val caption: String,
    val start: Color,
    val end: Color,
)

data class HubRecent(
    val title: String,
    val meta: String,
    val tag: String,
    val tagColor: Color = Nao.Primary,
    val tagBg: Color = Nao.PrimarySoft,
)

// 设计稿：dir-card min-height 108 / 通栏 76
private val CardMinHeight = 108.dp
private val WideCardMinHeight = 76.dp

@Composable
fun HubScreen(
    title: String,
    subtitle: String,
    hero: HubHero,
    entries: List<HubEntry>,
    recents: List<HubRecent>,
    recentTitle: String,
    recentTrailing: String,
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
        Box(Modifier.then(rememberStagger(0))) {
            HubHeroCard(hero)
        }
        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            entries.chunked(2).forEachIndexed { rowIndex, row ->
                Row(
                    modifier = Modifier.fillMaxWidth().then(rememberStagger(rowIndex + 1)),
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    if (row.size == 1) {
                        WideHubCard(row.first(), onOpen)
                    } else {
                        row.forEach { entry -> HubCard(entry, Modifier.weight(1f), onOpen) }
                    }
                }
            }
        }
        Column(Modifier.then(rememberStagger(entries.chunked(2).size + 1))) {
            SectionHead(recentTitle, recentTrailing)
            RecentList(recents)
        }
        Spacer(Modifier.height(16.dp))
    }
}

/** 我的：设计稿用 .profile 深色卡代替 hub-hero。 */
@Composable
fun MeScreen(
    profile: ProfileData?,
    loading: Boolean,
    error: String?,
    onRefresh: () -> Unit,
    entries: List<HubEntry>,
    recents: List<HubRecent>,
    recentTitle: String,
    recentTrailing: String,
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
        PageTitle("我的", "账号 / 设置 / 设备")
        Box(Modifier.then(rememberStagger(0))) { ProfileCard(profile, loading, error, onRefresh) }
        Spacer(Modifier.height(10.dp))
        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            entries.chunked(2).forEachIndexed { rowIndex, row ->
                Row(
                    modifier = Modifier.fillMaxWidth().then(rememberStagger(rowIndex + 1)),
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    row.forEach { entry -> HubCard(entry, Modifier.weight(1f), onOpen) }
                }
            }
        }
        Column(Modifier.then(rememberStagger(entries.chunked(2).size + 1))) {
            SectionHead(recentTitle, recentTrailing)
            RecentList(recents)
        }
        Spacer(Modifier.height(16.dp))
    }
}

@Composable
private fun HubHeroCard(hero: HubHero) {
    Box(
        Modifier
            .fillMaxWidth()
            .padding(bottom = 12.dp)
            .clip(RoundedCornerShape(24.dp))
            .background(Brush.linearGradient(listOf(hero.start, hero.end)))
            .border(1.dp, Nao.Primary.copy(alpha = 0.10f), RoundedCornerShape(24.dp)),
    ) {
        // 右上角装饰圆
        Box(
            Modifier
                .align(Alignment.TopEnd)
                .offset(x = 45.dp, y = (-55).dp)
                .size(130.dp)
                .clip(CircleShape)
                .background(Nao.Primary2.copy(alpha = 0.10f)),
        )
        Column(Modifier.padding(17.dp)) {
            Text(hero.tag, fontSize = 8.sp, fontWeight = FontWeight.Bold, letterSpacing = 0.4.sp, color = hero.tagColor)
            Spacer(Modifier.height(6.dp))
            Text(hero.title, fontSize = 15.sp, fontWeight = FontWeight.Bold, color = Nao.Text, letterSpacing = (-0.3).sp)
            Spacer(Modifier.height(4.dp))
            Text(hero.caption, fontSize = 9.sp, color = Nao.Text2, lineHeight = 15.sp, modifier = Modifier.fillMaxWidth(0.88f))
        }
    }
}

@Composable
private fun ProfileCard(profile: ProfileData?, loading: Boolean, error: String?, onRefresh: () -> Unit) {
    val name = profile?.name ?: "—"
    val initial = name.firstOrNull()?.toString()?.uppercase() ?: "J"
    val qq = profile?.qq ?: "—"
    val chips = profile?.chips ?: listOf("—")
    val stats = profile?.stats ?: listOf("记忆" to "—", "关系" to "—", "长期" to "—", "陪伴" to "—")
    Box(
        Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(26.dp))
            .background(Brush.linearGradient(listOf(Nao.HeroStart, Nao.HeroMid, Nao.HeroEnd)))
            .clickable { onRefresh() }
            .padding(18.dp),
    ) {
        Column {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(
                    Modifier
                        .size(52.dp)
                        .clip(RoundedCornerShape(18.dp))
                        .background(Color.White.copy(alpha = 0.18f))
                        .border(1.dp, Color.White.copy(alpha = 0.25f), RoundedCornerShape(18.dp)),
                    contentAlignment = Alignment.Center,
                ) {
                    Text(initial, fontSize = 20.sp, fontWeight = FontWeight.Bold, color = Color.White)
                }
                Spacer(Modifier.width(11.dp))
                Column {
                    Text(name, fontSize = 16.sp, fontWeight = FontWeight.Bold, color = Color.White)
                    Spacer(Modifier.height(2.dp))
                    Text("owner · $qq", fontSize = 9.sp, color = Color(0xFFD7E3FF))
                }
            }
            Spacer(Modifier.height(14.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
                chips.forEach { chip ->
                    Box(
                        Modifier
                            .clip(CircleShape)
                            .background(Color.White.copy(alpha = 0.16f))
                            .padding(horizontal = 8.dp, vertical = 4.dp),
                    ) {
                        Text(chip, fontSize = 7.sp, color = Color(0xFFE4ECFF))
                    }
                }
            }
            Spacer(Modifier.height(16.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(16.dp)) {
                stats.forEach { (label, value) ->
                    Column {
                        Text(value, fontSize = 17.sp, fontWeight = FontWeight.Bold, color = Color.White)
                        Text(label, fontSize = 7.sp, color = Color.White.copy(alpha = 0.7f))
                    }
                }
            }
            Spacer(Modifier.height(10.dp))
            Text(
                when {
                    loading -> "读取后端中…"
                    error != null -> "读取失败 · ${error.take(48)} · 点卡片重试"
                    profile != null -> "数据来自后端 ${profile.source}"
                    else -> "点卡片读取后端"
                },
                fontSize = 7.sp,
                color = Color.White.copy(alpha = 0.75f),
            )
        }
    }
}

@Composable
private fun HubCard(entry: HubEntry, modifier: Modifier = Modifier, onOpen: (String) -> Unit) {
    Box(
        modifier = modifier
            .heightIn(min = CardMinHeight)
            .clip(RoundedCornerShape(19.dp))
            .background(Nao.Surface)
            .border(1.dp, Nao.Line, RoundedCornerShape(19.dp))
            .clickable { onOpen(entry.route) },
    ) {
        Column(Modifier.padding(13.dp)) {
            HubGlyph(entry)
            Spacer(Modifier.height(6.dp))
            Text(entry.title, fontSize = 11.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
            Spacer(Modifier.height(1.dp))
            Text(entry.caption, fontSize = 8.sp, color = Nao.Sub, lineHeight = 12.sp)
        }
        Text(
            "›",
            fontSize = 11.sp,
            color = Color(0xFFA2B2C6),
            modifier = Modifier.align(Alignment.BottomEnd).padding(end = 12.dp, bottom = 12.dp),
        )
    }
}

/** 落单的最后一张：设计稿 .dir-grid.five last-child → 横向 + min-height 76。 */
@Composable
private fun WideHubCard(entry: HubEntry, onOpen: (String) -> Unit) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .heightIn(min = WideCardMinHeight)
            .clip(RoundedCornerShape(19.dp))
            .background(Nao.Surface)
            .border(1.dp, Nao.Line, RoundedCornerShape(19.dp))
            .clickable { onOpen(entry.route) }
            .padding(13.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        HubGlyph(entry)
        Spacer(Modifier.width(10.dp))
        Text(entry.title, fontSize = 11.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
        Spacer(Modifier.width(10.dp))
        Text(entry.caption, fontSize = 8.sp, color = Nao.Sub, modifier = Modifier.weight(1f))
        Text("›", fontSize = 11.sp, color = Color(0xFFA2B2C6))
    }
}

@Composable
private fun HubGlyph(entry: HubEntry) {
    Box(
        Modifier
            .size(31.dp)
            .clip(RoundedCornerShape(11.dp))
            .background(entry.tintBg),
        contentAlignment = Alignment.Center,
    ) {
        Text(entry.glyph, fontSize = 14.sp, fontWeight = FontWeight.Bold, color = entry.tint)
    }
}

@Composable
private fun SectionHead(title: String, trailing: String) {
    Row(
        Modifier
            .fillMaxWidth()
            .padding(top = 16.dp, bottom = 9.dp),
        horizontalArrangement = Arrangement.SpaceBetween,
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(title, fontSize = 12.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
        Text(trailing, fontSize = 9.sp, color = Nao.Sub)
    }
}

@Composable
private fun RecentList(recents: List<HubRecent>) {
    Column(
        Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(18.dp))
            .background(Nao.Surface)
            .border(1.dp, Nao.Line, RoundedCornerShape(18.dp))
            .padding(horizontal = 13.dp),
    ) {
        if (recents.isEmpty()) {
            Text(
                "还没有记录",
                fontSize = 9.sp,
                color = Nao.Sub,
                modifier = Modifier.fillMaxWidth().padding(vertical = 14.dp),
            )
        }
        recents.forEachIndexed { index, recent ->
            Row(
                Modifier.fillMaxWidth().padding(vertical = 11.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Column(Modifier.weight(1f)) {
                    Text(recent.title, fontSize = 10.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                    Spacer(Modifier.height(2.dp))
                    Text(recent.meta, fontSize = 8.sp, color = Nao.Sub)
                }
                Box(
                    Modifier
                        .clip(RoundedCornerShape(6.dp))
                        .background(recent.tagBg)
                        .padding(horizontal = 6.dp, vertical = 2.dp),
                ) {
                    Text(recent.tag, fontSize = 7.sp, color = recent.tagColor)
                }
            }
            if (index < recents.lastIndex) {
                Box(Modifier.fillMaxWidth().height(1.dp).background(Nao.Line))
            }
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
