package dev.hoshinoumi.app.ui.nav

import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.scaleIn
import androidx.compose.animation.slideInVertically
import androidx.compose.animation.core.CubicBezierEasing
import androidx.compose.animation.core.tween
import androidx.compose.ui.unit.dp
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Scaffold
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalDensity
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.currentBackStackEntryAsState
import androidx.navigation.compose.rememberNavController
import androidx.compose.ui.graphics.Color
import dev.hoshinoumi.app.ui.components.NaoDock
import dev.hoshinoumi.app.ui.screens.HubEntry
import dev.hoshinoumi.app.ui.screens.HubScreen
import dev.hoshinoumi.app.ui.screens.HomeScreen
import dev.hoshinoumi.app.ui.screens.PlaceholderScreen
import dev.hoshinoumi.app.ui.screens.WeatherScreen
import dev.hoshinoumi.app.ui.theme.Nao

/** 设计稿 --ease = cubic-bezier(.22, 1, .36, 1) */
private val NaoEase = CubicBezierEasing(0.22f, 1f, 0.36f, 1f)

// 切页时长：设计稿 480ms，实机看着偏快，统一放慢
private const val PAGE_MS = 680
private const val POP_MS = 520
private const val EXIT_MS = 260

object Routes {
    const val HOME = "home"
    const val COMPANION = "companion"
    const val LIFE = "life"
    const val TOOLS = "tools"
    const val ME = "me"

    const val CHAT = "chat"
    const val WEATHER = "weather"
    const val WEEKLY = "weekly"
    const val SAVINGS = "savings"
    const val SETTINGS = "settings"
    const val MEMORY = "memory"
    const val RELATION = "relation"
    const val PERSONA = "persona"
    const val DIARY = "diary"
    const val INFO = "info"
    const val CALORIES = "calories"
    const val COMMANDS = "commands"
    const val PLUGINS = "plugins"
    const val DOWNLOADS = "downloads"
    const val TASKS = "tasks"
    const val LOGS = "logs"
    const val DEVICE = "device"
    const val CACHE = "cache"
    const val ABOUT = "about"
}

private val tabRoutes = setOf(Routes.HOME, Routes.COMPANION, Routes.LIFE, Routes.TOOLS, Routes.ME)

@Composable
fun NaoApp() {
    val nav = rememberNavController()
    val backStack by nav.currentBackStackEntryAsState()
    val current = backStack?.destination?.route ?: Routes.HOME

    fun go(route: String) {
        if (route in tabRoutes) {
            nav.navigate(route) {
                popUpTo(Routes.HOME) { saveState = true }
                launchSingleTop = true
                restoreState = true
            }
        } else {
            nav.navigate(route) { launchSingleTop = true }
        }
    }

    val density = LocalDensity.current
    val enterOffsetY = with(density) { 14.dp.roundToPx() }
    val popOffsetY = with(density) { 10.dp.roundToPx() }

    Scaffold(
        containerColor = Nao.Bg,
        bottomBar = {
            if (current in tabRoutes) {
                NaoDock(current) { go(it) }
            }
        },
    ) { padding ->
        NavHost(
            navController = nav,
            startDestination = Routes.HOME,
            modifier = Modifier.padding(padding),
            enterTransition = {
                // 设计稿 viewIn：translateY(14px) scale(.985) → 0 / 1
                // 设计稿 480ms，实机上偏快，这里放慢到 PAGE_MS
                fadeIn(tween(PAGE_MS, easing = NaoEase)) +
                    slideInVertically(tween(PAGE_MS, easing = NaoEase)) { enterOffsetY } +
                    scaleIn(tween(PAGE_MS, easing = NaoEase), initialScale = 0.985f)
            },
            exitTransition = { fadeOut(tween(EXIT_MS)) },
            popEnterTransition = {
                fadeIn(tween(POP_MS, easing = NaoEase)) +
                    slideInVertically(tween(POP_MS, easing = NaoEase)) { -popOffsetY } +
                    scaleIn(tween(POP_MS, easing = NaoEase), initialScale = 0.99f)
            },
            popExitTransition = { fadeOut(tween(EXIT_MS)) },
        ) {
            composable(Routes.HOME) { HomeScreen(onOpen = ::go) }
            composable(Routes.WEATHER) { WeatherScreen(onBack = { nav.popBackStack() }) }

            composable(Routes.COMPANION) {
                HubScreen(
                    title = "陪伴",
                    subtitle = "聊天 / 记忆 / 关系 / 人设 / 日记",
                    heroTag = "COMPANION",
                    heroTitle = "她还记得你说过的话",
                    heroCaption = "记忆 62 条，长期 8 条，关系 0.82（熟）。聊天走 Proto，记忆落在本机数据库。",
                    entries = companionEntries,
                    recentTitle = "最近对话",
                    recents = listOf(
                        "友利奈绪" to "那很好啊。你上次说怕过不了，我还记着呢。",
                        "记忆更新" to "方案通过 · 11 月 19 日",
                    ),
                    onOpen = ::go,
                )
            }

            composable(Routes.LIFE) {
                HubScreen(
                    title = "生活",
                    subtitle = "存钱 / 周计划 / 天气 / 信息 / 热量",
                    heroTag = "DAILY LIFE",
                    heroTitle = "把日子过明白",
                    heroCaption = "存钱、课表、天气、信息摘要和今日热量。数据来自本地后端，不经过第三方。",
                    entries = lifeEntries,
                    recentTitle = "今日",
                    recents = listOf(
                        "本月结余" to "收入 - 支出 · +¥2,770",
                        "下一节课" to "形势与政策 · 5-620 · 19:00",
                        "天气" to "多云 12° · 适合喝热的",
                    ),
                    onOpen = ::go,
                )
            }

            composable(Routes.TOOLS) {
                HubScreen(
                    title = "工具",
                    subtitle = "命令 / 插件 / 下载 / 定时 / 日志",
                    heroTag = "WORKBENCH",
                    heroTitle = "把重复的事交出去",
                    heroCaption = "命令面板、插件、下载、定时任务、运行日志。高级操作集中在这里。",
                    entries = toolsEntries,
                    recentTitle = "最近使用",
                    recents = listOf(
                        "!status" to "运行状态 · 今天 20:41",
                        "催睡觉" to "每天 23:00 · 已启用",
                    ),
                    onOpen = ::go,
                )
            }

            composable(Routes.ME) {
                HubScreen(
                    title = "我的",
                    subtitle = "设置 / 设备 / 缓存 / 关于",
                    heroTag = "ACCOUNT",
                    heroTitle = "jyoushitou",
                    heroCaption = "Hoshinoumi v35.14 · HyperOS 4 · 本机缓存 84 MB · Proto 24ms。",
                    entries = meEntries,
                    recentTitle = "设备",
                    recents = listOf(
                        "后端" to "127.0.0.1:27005 · 已连接",
                        "传输" to "Proto · 27008 · 24ms",
                    ),
                    onOpen = ::go,
                )
            }

            composable(Routes.CHAT) {
                PlaceholderScreen("聊天", "友利奈绪 · Proto 24ms", { nav.popBackStack() },
                    "聊天骨架：气泡列表、输入框、发送/重试、正在输入态。接 Proto 后替换假数据。")
            }
            composable(Routes.WEEKLY) {
                PlaceholderScreen("周计划", "课表 / 节次 / 考试", { nav.popBackStack() },
                    "周计划骨架：学期进度、周条带、7 列课表、日程时间线。数据来自 /api/weekly。")
            }
            composable(Routes.SAVINGS) {
                PlaceholderScreen("存钱", "资产 / 流水 / 目标", { nav.popBackStack() })
            }
            composable(Routes.SETTINGS) {
                PlaceholderScreen("设置", "外观 / 通知 / 悬浮窗 / 隐私", { nav.popBackStack() },
                    "设置骨架：深色、通知、悬浮窗三选一、隐私开关、本地缓存明细与单项清理。")
            }
            composable(Routes.MEMORY) { PlaceholderScreen("记忆", "记忆本 / 关键词", { nav.popBackStack() }) }
            composable(Routes.RELATION) { PlaceholderScreen("关系", "关系值 / 档位", { nav.popBackStack() }) }
            composable(Routes.PERSONA) { PlaceholderScreen("人设", "角色卡 / 激活", { nav.popBackStack() }) }
            composable(Routes.DIARY) { PlaceholderScreen("日记", "记录 / 心情", { nav.popBackStack() }) }
            composable(Routes.INFO) { PlaceholderScreen("信息", "天气 / 日程 / 状态", { nav.popBackStack() }) }
            composable(Routes.CALORIES) { PlaceholderScreen("热量", "摄入 / 消耗 / 三餐", { nav.popBackStack() }) }
            composable(Routes.COMMANDS) { PlaceholderScreen("命令", "51 个 · 8 组", { nav.popBackStack() }) }
            composable(Routes.PLUGINS) { PlaceholderScreen("插件", "4 个 · 能力", { nav.popBackStack() }) }
            composable(Routes.DOWNLOADS) { PlaceholderScreen("下载", "12 个 · 84 MB", { nav.popBackStack() }) }
            composable(Routes.TASKS) { PlaceholderScreen("定时", "7 个任务", { nav.popBackStack() }) }
            composable(Routes.LOGS) { PlaceholderScreen("运行日志", "实时 / Proto", { nav.popBackStack() }) }
            composable(Routes.DEVICE) { PlaceholderScreen("设备与连接", "Proto / 会话", { nav.popBackStack() }) }
            composable(Routes.CACHE) { PlaceholderScreen("本地缓存", "84 MB · 可单项清理", { nav.popBackStack() }) }
            composable(Routes.ABOUT) { PlaceholderScreen("关于", "v35.14 · HyperOS 4", { nav.popBackStack() }) }
        }
    }
}

private val companionEntries = listOf(
    HubEntry(Routes.CHAT, "◗", "聊天", "发消息 / 继续上次", Nao.Primary, Nao.PrimarySoft),
    HubEntry(Routes.MEMORY, "▤", "记忆", "62 条 · 长期 8", Nao.Primary2, Color(0xFFF3EDFF)),
    HubEntry(Routes.RELATION, "♡", "关系", "0.82 · 熟", Nao.Mint, Color(0xFFE9FBF3)),
    HubEntry(Routes.PERSONA, "☺︎", "人设", "角色卡 / 激活", Nao.Amber, Color(0xFFFFF7E8)),
    HubEntry(Routes.DIARY, "✎︎", "日记", "今天 2 条", Nao.Primary, Nao.PrimarySoft),
)

private val lifeEntries = listOf(
    HubEntry(Routes.SAVINGS, "¥", "存钱", "总资产 ¥12,100", Nao.Primary, Nao.PrimarySoft),
    HubEntry(Routes.WEEKLY, "▦", "周计划", "第 15 周 · 6 节", Nao.Primary2, Color(0xFFF3EDFF)),
    HubEntry(Routes.WEATHER, "☁︎", "天气", "多云 12° · 8°~15°", Nao.Mint, Color(0xFFE9FBF3)),
    HubEntry(Routes.INFO, "◔", "信息", "日程 / 今日摘要", Nao.Primary2, Color(0xFFF3EDFF)),
    HubEntry(Routes.CALORIES, "♨", "热量", "1,420 / 1,800 kcal", Nao.Amber, Color(0xFFFFF7E8)),
)

private val toolsEntries = listOf(
    HubEntry(Routes.COMMANDS, "⌘", "命令", "51 个 · 8 组", Nao.Primary2, Color(0xFFF3EDFF)),
    HubEntry(Routes.PLUGINS, "▣", "插件", "4 个 · 已启用", Nao.Primary, Nao.PrimarySoft),
    HubEntry(Routes.DOWNLOADS, "⇩", "下载", "12 个 · 84 MB", Nao.Mint, Color(0xFFE9FBF3)),
    HubEntry(Routes.TASKS, "◷", "定时", "7 个 · 全部启用", Nao.Amber, Color(0xFFFFF7E8)),
    HubEntry(Routes.LOGS, "≡", "日志", "实时 · Proto 24ms", Nao.Primary2, Color(0xFFF3EDFF)),
)

private val meEntries = listOf(
    HubEntry(Routes.SETTINGS, "⚙", "设置", "外观 / 通知 / 隐私", Nao.Primary, Nao.PrimarySoft),
    HubEntry(Routes.DEVICE, "▤", "设备", "Proto 24ms", Nao.Primary2, Color(0xFFF3EDFF)),
    HubEntry(Routes.CACHE, "⇩", "缓存", "84 MB · 可清理", Nao.Mint, Color(0xFFE9FBF3)),
    HubEntry(Routes.ABOUT, "ℹ", "关于", "v35.14", Nao.Amber, Color(0xFFFFF7E8)),
)
