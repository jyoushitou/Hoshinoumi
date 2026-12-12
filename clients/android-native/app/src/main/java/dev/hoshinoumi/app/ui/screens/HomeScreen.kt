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
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.hoshinoumi.app.data.Demo
import dev.hoshinoumi.app.data.ExamItem
import dev.hoshinoumi.app.data.TodoItem
import dev.hoshinoumi.app.ui.components.HeroCard
import dev.hoshinoumi.app.ui.components.NaoAvatar
import dev.hoshinoumi.app.ui.components.NaoCard
import dev.hoshinoumi.app.ui.components.SectionTitle
import dev.hoshinoumi.app.ui.components.rememberStagger
import dev.hoshinoumi.app.ui.theme.Nao

@Composable
fun HomeScreen(todos: List<TodoItem>, todosLoading: Boolean, exam: ExamItem?, onOpen: (String) -> Unit) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 18.dp)
            .padding(bottom = 100.dp),
    ) {
        Spacer(Modifier.height(8.dp))
        Box(Modifier.then(rememberStagger(0))) { GreetingRow(onOpen) }
        Spacer(Modifier.height(10.dp))
        Box(Modifier.then(rememberStagger(1))) {
            HeroCard("今天也在一起", Demo.HERO_CAPTION) { onOpen("weekly") }
        }
        Spacer(Modifier.height(10.dp))
        Box(Modifier.then(rememberStagger(2))) { ContinueCard { onOpen("chat") } }

        Box(Modifier.then(rememberStagger(3))) {
            Column {
                SectionTitle("快捷入口", "全部") { onOpen("me") }
                QuickEntryGrid(onOpen)
            }
        }

        Box(Modifier.then(rememberStagger(4))) {
            Column {
                SectionTitle("今天", "概览")
                StatsRow(onOpen)
            }
        }

        Box(Modifier.then(rememberStagger(5))) {
            Column {
                SectionTitle("待办", "${todos.size} 项")
                TodoCard(todos, todosLoading)
            }
        }

        if (exam != null) {
            Spacer(Modifier.height(10.dp))
            Box(Modifier.then(rememberStagger(6))) {
                ExamCard(exam.title, exam.meta, exam.days) { onOpen("weekly") }
            }
        }

        Spacer(Modifier.height(18.dp))
        Text(
            "Hoshinoumi · HyperOS 4 · 首页",
            fontSize = 7.5.sp,
            color = Nao.Sub,
            modifier = Modifier.fillMaxWidth(),
            textAlign = androidx.compose.ui.text.style.TextAlign.Center,
        )
        Spacer(Modifier.height(6.dp))
    }
}

@Composable
private fun GreetingRow(onOpen: (String) -> Unit) {
    Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
        NaoAvatar(Demo.USER_INITIAL, size = 38.dp)
        Spacer(Modifier.width(10.dp))
        Column(Modifier.weight(1f)) {
            Text(Demo.GREETING, fontSize = 15.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
            Spacer(Modifier.height(2.dp))
            Text(Demo.DATE_LINE, fontSize = 9.5.sp, color = Nao.Sub)
        }
        Row(
            modifier = Modifier
                .clip(CircleShape)
                .background(Nao.Primary.copy(alpha = 0.08f))
                .border(1.dp, Nao.Primary.copy(alpha = 0.16f), CircleShape)
                .clickable { onOpen("weather") }
                .padding(horizontal = 9.dp, vertical = 6.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text("☁︎", fontSize = 10.sp, color = Nao.Primary)
            Spacer(Modifier.width(3.dp))
            Text("12°", fontSize = 9.sp, fontWeight = FontWeight.SemiBold, color = Nao.Primary)
        }
        Spacer(Modifier.width(6.dp))
        Box(
            modifier = Modifier
                .size(34.dp)
                .clip(RoundedCornerShape(13.dp))
                .background(Nao.Surface)
                .border(1.dp, Nao.Line, RoundedCornerShape(13.dp))
                .clickable { onOpen("me") },
            contentAlignment = Alignment.Center,
        ) {
            Text("☺︎", fontSize = 15.sp, color = Nao.Text2)
        }
    }
}

@Composable
private fun ContinueCard(onClick: () -> Unit) {
    NaoCard(padding = 12.dp, onClick = onClick) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            NaoAvatar("友", size = 38.dp, colors = listOf(Color(0xFFDBEAFE), Color(0xFF93C5FD)))
            Spacer(Modifier.width(10.dp))
            Column(Modifier.weight(1f)) {
                Text("友利奈绪", fontSize = 11.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                Spacer(Modifier.height(3.dp))
                Text(
                    Demo.LAST_MESSAGE,
                    fontSize = 9.sp,
                    color = Nao.Sub,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
            }
            Spacer(Modifier.width(6.dp))
            Text("继续 ›", fontSize = 9.sp, color = Nao.Primary)
        }
    }
}

@Composable
private fun QuickEntryGrid(onOpen: (String) -> Unit) {
    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Demo.quickEntries.chunked(3).forEach { row ->
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                row.forEach { entry ->
                    Column(
                        modifier = Modifier
                            .weight(1f)
                            .clip(RoundedCornerShape(14.dp))
                            .background(Nao.Surface)
                            .border(1.dp, Nao.Line, RoundedCornerShape(14.dp))
                            .clickable { onOpen(entry.route) }
                            .padding(vertical = 9.dp),
                        horizontalAlignment = Alignment.CenterHorizontally,
                    ) {
                        Text(entry.glyph, fontSize = 16.sp, color = Nao.Primary)
                        Spacer(Modifier.height(3.dp))
                        Text(entry.title, fontSize = 9.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
                        Spacer(Modifier.height(1.dp))
                        Text(entry.caption, fontSize = 7.sp, color = Nao.Sub)
                    }
                }
                repeat(3 - row.size) { Spacer(Modifier.weight(1f)) }
            }
        }
    }
}

@Composable
private fun StatsRow(onOpen: (String) -> Unit) {
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        Demo.stats.forEach { stat ->
            Column(
                modifier = Modifier
                    .weight(1f)
                    .clip(RoundedCornerShape(15.dp))
                    .background(Nao.Surface)
                    .border(1.dp, Nao.Line, RoundedCornerShape(15.dp))
                    .clickable { onOpen(stat.route) }
                    .padding(10.dp),
            ) {
                Text(stat.label, fontSize = 8.sp, color = Nao.Sub)
                Text(stat.value, fontSize = 16.sp, fontWeight = FontWeight.Bold, color = Nao.Text)
                Text(stat.caption, fontSize = 7.5.sp, color = Nao.Sub)
            }
        }
    }
}

@Composable
private fun TodoCard(todos: List<TodoItem>, loading: Boolean) {
    NaoCard(padding = 0.dp) {
        Column(Modifier.padding(horizontal = 13.dp)) {
            if (todos.isEmpty()) {
                Text(
                    if (loading) "读取中…" else "今天没有待办",
                    fontSize = 9.sp,
                    color = Nao.Sub,
                    modifier = Modifier.fillMaxWidth().padding(vertical = 16.dp),
                )
            }
            todos.forEachIndexed { index, todo ->
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .clickable { }
                        .padding(vertical = 11.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    Box(
                        modifier = Modifier
                            .size(15.dp)
                            .clip(RoundedCornerShape(5.dp))
                            .background(if (todo.done) Nao.Primary else Color.Transparent)
                            .border(1.5.dp, if (todo.done) Nao.Primary else Color(0xFFC9D6E8), RoundedCornerShape(5.dp)),
                        contentAlignment = Alignment.Center,
                    ) {
                        if (todo.done) Text("✓", fontSize = 9.sp, color = Color.White)
                    }
                    Spacer(Modifier.width(9.dp))
                    Text(
                        todo.text,
                        fontSize = 10.sp,
                        color = if (todo.done) Nao.Sub else Nao.Text,
                    )
                    Spacer(Modifier.weight(1f))
                    Text(todo.meta, fontSize = 8.sp, color = Nao.Sub)
                }
                if (index < todos.lastIndex) {
                    Box(Modifier.fillMaxWidth().height(1.dp).background(Nao.Line))
                }
            }
        }
    }
}

@Composable
private fun ExamCard(title: String, meta: String, days: String, onClick: () -> Unit) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(16.dp))
            .background(
                Brush.linearGradient(listOf(Nao.AmberSoft, Color(0xFFFFFDF7)))
            )
            .border(1.dp, Nao.AmberBorder, RoundedCornerShape(16.dp))
            .clickable { onClick() }
            .padding(horizontal = 13.dp, vertical = 11.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(26.dp)
                .clip(RoundedCornerShape(9.dp))
                .background(Color(0xFFF59E0B)),
            contentAlignment = Alignment.Center,
        ) {
            Text("考", fontSize = 11.sp, color = Color.White, fontWeight = FontWeight.Bold)
        }
        Spacer(Modifier.width(9.dp))
        Column(Modifier.weight(1f)) {
            Text(Demo.exam.text, fontSize = 9.5.sp, fontWeight = FontWeight.SemiBold, color = Nao.Text)
            Text(Demo.exam.meta, fontSize = 7.5.sp, color = Nao.Sub)
        }
        Text("5 天后", fontSize = 8.sp, color = Color(0xFFB45309))
    }
}
