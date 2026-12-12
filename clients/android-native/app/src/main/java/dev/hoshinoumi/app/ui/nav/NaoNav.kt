package dev.hoshinoumi.app.ui.nav

import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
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
import androidx.compose.runtime.remember
import kotlinx.coroutines.launch
import androidx.compose.runtime.setValue
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.LaunchedEffect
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
import dev.hoshinoumi.app.data.Api
import dev.hoshinoumi.app.data.ExamItem
import dev.hoshinoumi.app.data.ProfileData
import dev.hoshinoumi.app.data.TodoItem
import dev.hoshinoumi.app.data.SavingsData
import dev.hoshinoumi.app.data.Session
import dev.hoshinoumi.app.data.ChatStore
import dev.hoshinoumi.app.ui.screens.SessionsScreen
import dev.hoshinoumi.app.ui.screens.ChatScreen
import dev.hoshinoumi.app.ui.screens.CaloriesScreen
import dev.hoshinoumi.app.ui.screens.HubScreen
import dev.hoshinoumi.app.ui.screens.DeviceScreen
import dev.hoshinoumi.app.ui.screens.AboutScreen
import dev.hoshinoumi.app.ui.screens.PrivacyScreen
import dev.hoshinoumi.app.ui.screens.SavingsScreen
import dev.hoshinoumi.app.ui.screens.SettingsScreen
import dev.hoshinoumi.app.ui.screens.ScanScreen
import dev.hoshinoumi.app.ui.screens.RegisterScreen
import dev.hoshinoumi.app.ui.screens.LoginScreen
import dev.hoshinoumi.app.ui.screens.HubRecent
import dev.hoshinoumi.app.ui.screens.HubHero
import dev.hoshinoumi.app.ui.screens.MeScreen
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
    const val SESSIONS = "sessions"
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
    const val PRIVACY = "privacy"
    const val LOGIN = "login"
    const val REGISTER = "register"
    const val SCAN = "scan"
}

private val tabRoutes = setOf(Routes.HOME, Routes.COMPANION, Routes.LIFE, Routes.TOOLS, Routes.ME)

@Composable
fun NaoApp() {
    val localNetLauncher = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestPermission(),
    ) { /* 授权结果：未授权时后端连接会失败并提示 */ }
    LaunchedEffect(Unit) {
        localNetLauncher.launch("android.permission.ACCESS_LOCAL_NETWORK")
    }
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
            startDestination = Routes.LOGIN,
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
            composable(Routes.LOGIN) {
                var loginError by remember { mutableStateOf<String?>(null) }
                var busy by remember { mutableStateOf(false) }
                var tick by remember { mutableStateOf(0) }
                var attempt by remember { mutableStateOf(listOf("", "", "", "", "")) }

                LaunchedEffect(tick) {
                    if (tick == 0) return@LaunchedEffect
                    val host = attempt.getOrElse(0) { "" }
                    val httpPort = attempt.getOrElse(1) { "" }
                    val protoPort = attempt.getOrElse(2) { "" }
                    val qq = attempt.getOrElse(3) { "" }
                    val pwd = attempt.getOrElse(4) { "" }
                    Session.host = host.ifBlank { Session.host }
                    Session.httpPort = httpPort.ifBlank { Session.httpPort }
                    Session.protoPort = protoPort.ifBlank { Session.protoPort }
                    val device = "android-demo-0001"
                    val ok = runCatching {
                        if (qq.isNotBlank() && pwd.isNotBlank())
                            Api.loginPassword(qq, pwd, "", device)
                        else
                            Api.loginSecret("dev-owner-secret", device)
                    }.getOrElse { e ->
                        loginError = e.message ?: "连接失败"
                        false
                    }
                    busy = false
                    if (ok) {
                        nav.navigate(Routes.HOME) { popUpTo(Routes.LOGIN) { inclusive = true } }
                    } else if (loginError == null) {
                        loginError = "登录失败"
                    }
                }

                LoginScreen(
                    error = if (busy) "连接后端中…" else loginError,
                    onLogin = { host, httpPort, protoPort, qq, pwd ->
                        attempt = listOf(host, httpPort, protoPort, qq, pwd)
                        loginError = null
                        busy = true
                        tick += 1
                    },
                    onRegister = { nav.navigate(Routes.REGISTER) { launchSingleTop = true } },
                    onScan = { nav.navigate(Routes.SCAN) { launchSingleTop = true } },
                )
            }
            composable(Routes.REGISTER) {
                RegisterScreen(
                    onBack = { nav.popBackStack() },
                    onDone = { nav.navigate(Routes.HOME) { popUpTo(Routes.LOGIN) { inclusive = true } } },
                )
            }
            composable(Routes.SCAN) {
                ScanScreen(
                    onBack = { nav.popBackStack() },
                    onPassword = { nav.popBackStack() },
                )
            }

            composable(Routes.HOME) {
                var todos by remember { mutableStateOf<List<TodoItem>>(emptyList()) }
                var todosLoading by remember { mutableStateOf(true) }
                var exam by remember { mutableStateOf<ExamItem?>(null) }
                LaunchedEffect(Unit) {
                    runCatching { Api.fetchTodos() }.onSuccess { todos = it }
                    runCatching { Api.fetchExam() }.onSuccess { exam = it }
                    todosLoading = false
                }
                HomeScreen(todos = todos, todosLoading = todosLoading, exam = exam, onOpen = ::go)
            }
            composable(Routes.WEATHER) { WeatherScreen(onBack = { nav.popBackStack() }) }

            composable(Routes.COMPANION) {
                var companionRecents by remember { mutableStateOf<List<HubRecent>>(emptyList()) }
                var companionEntries by remember { mutableStateOf(companionEntriesBase) }
                LaunchedEffect(Unit) {
                    runCatching { Api.fetchCompanion() }.onSuccess { data ->
                        companionRecents = data.recents.map { item ->
                            when (item.tag) {
                                "生活" -> HubRecent(item.title, item.meta, item.tag, Nao.Mint, Color(0xFFE9FBF3))
                                "学习", "工作", "人设" -> HubRecent(item.title, item.meta, item.tag, Nao.Primary2, Color(0xFFF3EDFF))
                                else -> HubRecent(item.title, item.meta, item.tag)
                            }
                        }
                        companionEntries = listOf(
                            HubEntry(Routes.SESSIONS, "◗", "聊天", "发消息 / 继续上次", Nao.Primary, Nao.PrimarySoft),
                            HubEntry(Routes.MEMORY, "▤", "记忆", "${data.total} 条 · 长期 ${data.longterm}", Nao.Primary2, Color(0xFFF3EDFF)),
                            HubEntry(Routes.RELATION, "♡", "关系", String.format(java.util.Locale.US, "%.2f", data.affinity) + if (data.tier.isNotEmpty()) " · ${data.tier}" else "", Nao.Mint, Color(0xFFE9FBF3)),
                            HubEntry(Routes.PERSONA, "☺", "人设", "角色卡 / 激活", Nao.Amber, Color(0xFFFFF7E8)),
                            HubEntry(Routes.DIARY, "✎", "日记", "今天 2 条", Nao.Primary, Nao.PrimarySoft),
                        )
                    }
                }
                HubScreen(
                    title = "陪伴",
                    subtitle = "聊天、记忆、关系、人设与日记",
                    hero = HubHero(
                        tag = "COMPANION",
                        tagColor = Nao.Primary,
                        title = "她记得你们之间的事",
                        caption = "聊天、长期记忆、关系变化、人设和日记都在这里。只对你可见。",
                        start = Color(0xFFEEF4FF),
                        end = Color(0xFFF6F0FF),
                    ),
                    entries = companionEntries,
                    recents = companionRecents,
                    recentTitle = "最近",
                    recentTrailing = "全部",
                    onOpen = ::go,
                )
            }

            composable(Routes.LIFE) {
                var lifeRecents by remember { mutableStateOf<List<HubRecent>>(emptyList()) }
                LaunchedEffect(Unit) {
                    runCatching { Api.fetchLifeRecents() }.onSuccess { items ->
                        lifeRecents = items.map { item ->
                            when (item.tag) {
                                "存钱" -> HubRecent(item.title, item.meta, item.tag, Nao.Mint, Color(0xFFE9FBF3))
                                "状态" -> HubRecent(item.title, item.meta, item.tag, Nao.Primary2, Color(0xFFF3EDFF))
                                else -> HubRecent(item.title, item.meta, item.tag)
                            }
                        }
                    }
                }
                HubScreen(
                    title = "生活",
                    subtitle = "钱、时间、天气、信息和热量",
                    hero = HubHero(
                        tag = "DAILY LIFE",
                        tagColor = Nao.Mint,
                        title = "把日子过明白",
                        caption = "存钱、课表、天气、信息摘要和今日热量。数据来自本地后端，不经过第三方。",
                        start = Color(0xFFE9FBF3),
                        end = Color(0xFFEEF4FF),
                    ),
                    entries = lifeEntries,
                    recents = lifeRecents,
                    recentTitle = "今日",
                    recentTrailing = "11/19",
                    onOpen = ::go,
                )
            }

            composable(Routes.TOOLS) {
                var toolRecents by remember { mutableStateOf<List<HubRecent>>(emptyList()) }
                LaunchedEffect(Unit) {
                    runCatching { Api.fetchToolRecents() }.onSuccess { items ->
                        toolRecents = items.map { item ->
                            when (item.tag) {
                                "定时" -> HubRecent(item.title, item.meta, item.tag, Nao.Mint, Color(0xFFE9FBF3))
                                else -> HubRecent(item.title, item.meta, item.tag)
                            }
                        }
                    }
                }
                HubScreen(
                    title = "工具",
                    subtitle = "命令 / 插件 / 下载 / 定时 / 日志",
                    hero = HubHero(
                        tag = "WORKBENCH",
                        tagColor = Nao.Primary2,
                        title = "把重复的事交出去",
                        caption = "命令面板、插件、下载、定时任务、运行日志。高级操作集中在这里。",
                        start = Color(0xFFF3EDFF),
                        end = Color(0xFFEEF4FF),
                    ),
                    entries = toolsEntries,
                    recents = toolRecents,
                    recentTitle = "最近使用",
                    recentTrailing = "清空",
                    onOpen = ::go,
                )
            }

            composable(Routes.ME) {
                var profile by remember { mutableStateOf<ProfileData?>(null) }
                var loading by remember { mutableStateOf(false) }
                var loadError by remember { mutableStateOf<String?>(null) }
                val scope = rememberCoroutineScope()
                val load: () -> Unit = {
                    scope.launch {
                        loading = true
                        loadError = null
                        runCatching { Api.fetchProfile() }
                            .onSuccess { profile = it }
                            .onFailure { loadError = it.message ?: "网络错误" }
                        loading = false
                    }
                }
                LaunchedEffect(Unit) { load() }
                MeScreen(
                    profile = profile,
                    loading = loading,
                    error = loadError,
                    onRefresh = load,
                    entries = meEntries,
                    recents = listOf(
                        HubRecent("后端", "${Session.host}:${Session.httpPort} · 已连接", "在线", Nao.Mint, Color(0xFFE9FBF3)),
                        HubRecent("传输", "Proto · ${Session.protoPort}", "Proto"),
                        HubRecent("Schema", "${profile?.chips?.getOrNull(2)?.removePrefix("schema ") ?: "—"} · ${profile?.source ?: "未同步"}", "schema", Nao.Primary2, Color(0xFFF3EDFF)),
                    ),
                    recentTitle = "同步状态",
                    recentTrailing = "正常",
                    onOpen = ::go,
                )
            }

            composable(Routes.CHAT) {
                ChatScreen(
                    conversation = ChatStore.current,
                    onBack = { nav.popBackStack() },
                    onSessions = { nav.navigate(Routes.SESSIONS) { launchSingleTop = true } },
                )
            }
            composable(Routes.SESSIONS) {
                var conversations by remember { mutableStateOf(ChatStore.conversations) }
                var loading by remember { mutableStateOf(true) }
                LaunchedEffect(Unit) {
                    runCatching { Api.fetchConversations() }.onSuccess {
                        ChatStore.conversations = it
                        conversations = it
                    }
                    loading = false
                }
                SessionsScreen(
                    conversations = conversations,
                    loading = loading,
                    onBack = { nav.popBackStack() },
                    onOpen = { c ->
                        ChatStore.current = c
                        nav.navigate(Routes.CHAT) { launchSingleTop = true }
                    },
                )
            }
            composable(Routes.WEEKLY) {
                PlaceholderScreen("周计划", "课表 / 节次 / 考试", { nav.popBackStack() },
                    "周计划骨架：学期进度、周条带、7 列课表、日程时间线。数据来自 /api/weekly。")
            }
            composable(Routes.SAVINGS) {
                var savings by remember { mutableStateOf<SavingsData?>(null) }
                var savingsLoading by remember { mutableStateOf(false) }
                var savingsError by remember { mutableStateOf<String?>(null) }
                var savingsTick by remember { mutableStateOf(0) }
                LaunchedEffect(savingsTick) {
                    savingsLoading = true
                    savingsError = null
                    runCatching { Api.fetchSavings() }
                        .onSuccess { savings = it }
                        .onFailure { savingsError = it.message ?: "网络错误" }
                    savingsLoading = false
                }
                SavingsScreen(
                    data = savings,
                    loading = savingsLoading,
                    error = savingsError,
                    onBack = { nav.popBackStack() },
                    onRetry = { savingsTick += 1 },
                )
            }
            composable(Routes.SETTINGS) {
                SettingsScreen(
                    onBack = { nav.popBackStack() },
                    onLogout = { nav.navigate(Routes.LOGIN) { popUpTo(0) } },
                )
            }
            composable(Routes.PRIVACY) {
                PrivacyScreen(
                    onBack = { nav.popBackStack() },
                    onLogout = { nav.navigate(Routes.LOGIN) { popUpTo(0) } },
                )
            }
            composable(Routes.ABOUT) { AboutScreen(onBack = { nav.popBackStack() }) }
            composable(Routes.MEMORY) { PlaceholderScreen("记忆", "记忆本 / 关键词", { nav.popBackStack() }) }
            composable(Routes.RELATION) { PlaceholderScreen("关系", "关系值 / 档位", { nav.popBackStack() }) }
            composable(Routes.PERSONA) { PlaceholderScreen("人设", "角色卡 / 激活", { nav.popBackStack() }) }
            composable(Routes.DIARY) { PlaceholderScreen("日记", "记录 / 心情", { nav.popBackStack() }) }
            composable(Routes.INFO) { PlaceholderScreen("信息", "天气 / 日程 / 状态", { nav.popBackStack() }) }
            composable(Routes.CALORIES) { CaloriesScreen(onBack = { nav.popBackStack() }) }
            composable(Routes.COMMANDS) { PlaceholderScreen("命令", "51 个 · 8 组", { nav.popBackStack() }) }
            composable(Routes.PLUGINS) { PlaceholderScreen("插件", "4 个 · 能力", { nav.popBackStack() }) }
            composable(Routes.DOWNLOADS) { PlaceholderScreen("下载", "12 个 · 84 MB", { nav.popBackStack() }) }
            composable(Routes.TASKS) { PlaceholderScreen("定时", "7 个任务", { nav.popBackStack() }) }
            composable(Routes.LOGS) { PlaceholderScreen("运行日志", "实时 / Proto", { nav.popBackStack() }) }
            composable(Routes.DEVICE) {
                DeviceScreen(
                    onBack = { nav.popBackStack() },
                    onScan = { nav.navigate(Routes.SCAN) { launchSingleTop = true } },
                )
            }
        }
    }
}

private val companionEntriesBase = listOf(
    HubEntry(Routes.SESSIONS, "◗", "聊天", "发消息 / 继续上次", Nao.Primary, Nao.PrimarySoft),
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
    HubEntry(Routes.DEVICE, "⌁", "设备与连接", "Proto 24ms · 2 台", Nao.Primary2, Color(0xFFF3EDFF)),
    HubEntry(Routes.PRIVACY, "◔", "通知与隐私", "提醒 / 仅 owner 可见", Nao.Mint, Color(0xFFE9FBF3)),
    HubEntry(Routes.ABOUT, "◐", "关于", "v35.14 · HyperOS 4", Nao.Amber, Color(0xFFFFF7E8)),
)
