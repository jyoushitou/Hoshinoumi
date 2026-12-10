package dev.hoshinoumi.app.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.ui.theme.Nao

data class DockItem(val route: String, val label: String, val glyph: String)

val DockItems = listOf(
    DockItem("home", "首页", "⌂"),
    DockItem("companion", "陪伴", "♡"),
    DockItem("life", "生活", "☀︎"),
    DockItem("tools", "工具", "⌘"),
    DockItem("me", "我的", "☺︎"),
)

/** 底部玻璃 dock，对应设计稿 .dock：圆角 23、5 列、选中项浅蓝底。 */
@Composable
fun NaoDock(current: String, onSelect: (String) -> Unit) {
    Row(
        modifier = Modifier
            .padding(horizontal = 16.dp)
            .padding(bottom = 14.dp)
            .fillMaxWidth()
            .height(64.dp)
            .shadow(18.dp, RoundedCornerShape(23.dp))
            .clip(RoundedCornerShape(23.dp))
            .background(Color.White.copy(alpha = 0.94f))
            .padding(5.dp),
        horizontalArrangement = Arrangement.SpaceEvenly,
        verticalAlignment = Alignment.CenterVertically,
    ) {
        DockItems.forEach { item ->
            val active = current == item.route
            Column(
                modifier = Modifier
                    .width(56.dp)
                    .clip(RoundedCornerShape(15.dp))
                    .background(if (active) Nao.PrimarySoft else Color.Transparent)
                    .clickable { onSelect(item.route) }
                    .padding(vertical = 7.dp),
                horizontalAlignment = Alignment.CenterHorizontally,
                verticalArrangement = Arrangement.Center,
            ) {
                Text(
                    item.glyph,
                    fontFamily = FontFamily.SansSerif,
                    fontSize = 17.sp,
                    color = if (active) Color(0xFF1D4ED8) else Color(0xFF8A94A6),
                )
                Spacer(Modifier.height(2.dp))
                Text(
                    item.label,
                    fontFamily = FontFamily.SansSerif,
                    fontSize = 8.sp,
                    fontWeight = FontWeight.SemiBold,
                    color = if (active) Color(0xFF1D4ED8) else Color(0xFF8A94A6),
                )
            }
        }
    }
}

/** 页面标题（29sp 粗体 + 一行副标题）。 */
@Composable
fun PageTitle(title: String, subtitle: String) {
    Column(Modifier.fillMaxWidth().padding(top = 6.dp, bottom = 12.dp)) {
        Text(title, fontSize = 28.sp, fontWeight = FontWeight.Bold, letterSpacing = (-0.6).sp, color = Nao.Text)
        Spacer(Modifier.height(4.dp))
        Text(subtitle, fontSize = 10.sp, color = Nao.Sub)
    }
}
