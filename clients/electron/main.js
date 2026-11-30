const { app, BrowserWindow, shell, ipcMain, Tray, Menu, nativeImage, dialog, globalShortcut, Notification, session } = require('electron')
const fs = require('fs')
const path = require('path')
const crypto = require('crypto')

const FRONTEND = app.isPackaged
  ? path.join(process.resourcesPath, 'web-dist', 'index.html')
  : path.join(__dirname, '../../integrations/web/dist/index.html')
const ICON = path.join(__dirname, 'assets/hoshinoumi.png')

app.setAppUserModelId('com.hoshinoumi.desktop')
if (process.defaultApp) app.setAsDefaultProtocolClient('hoshinoumi', process.execPath, [path.resolve(process.argv[1])])
else app.setAsDefaultProtocolClient('hoshinoumi')
app.commandLine.appendSwitch('no-sandbox')
app.disableHardwareAcceleration()
let win = null
let quitting = false
let tray = null
let mini = null
let settingsWin = null
const SETTINGS_FILE = path.join(app.getPath('userData'), 'shell-settings.json')
const UPDATES_DIR = path.join(app.getPath('userData'), 'updates')
const UPDATE_STATE = path.join(UPDATES_DIR, 'last-installer.json')
const ALLOWED_ROUTES = new Set([
  '/chat', '/commands', '/savings', '/health', '/memory', '/relation', '/plan',
  '/settings', '/plugins', '/files', '/downloads', '/logs', '/about', '/persona'
])
function normalizeRoute(value) {
  let route = String(value || '/chat').trim()
  if (!route.startsWith('/')) route = '/' + route
  const pathOnly = route.split('?')[0].split('#')[0]
  return ALLOWED_ROUTES.has(pathOnly) ? route : '/chat'
}

let shellSettings = { miniWindow: false, apiBase: 'http://127.0.0.1:27005', apiPrefix: '', startRoute: '/chat', updateUrl: '' }
function loadSettings() { try { shellSettings = { miniWindow: false, apiBase: 'http://127.0.0.1:27005', apiPrefix: '', startRoute: '/chat', updateUrl: '', ...JSON.parse(fs.readFileSync(SETTINGS_FILE, 'utf8')) }; shellSettings.startRoute = normalizeRoute(shellSettings.startRoute) } catch {} }
function saveSettings() { try { fs.mkdirSync(path.dirname(SETTINGS_FILE), { recursive: true }); fs.writeFileSync(SETTINGS_FILE, JSON.stringify(shellSettings, null, 2)) } catch {} }
function logTray(msg) { try { fs.appendFileSync(path.join(__dirname, '.electron-data', 'shell.log'), msg + '\n') } catch {} }

function handleDeepLink(input) {
  try {
    const raw = String(input || '')
    const i = raw.indexOf('hoshinoumi://')
    if (i < 0) return
    const target = raw.slice(i + 'hoshinoumi://'.length).split(/[?#]/)[0] || 'chat'
    const route = normalizeRoute('/' + target.replace(/^\/+/, ''))
    if (win) { win.show(); win.focus(); win.webContents.executeJavaScript(`location.hash=${JSON.stringify('#' + route)}`).catch(() => {}) }
  } catch {}
}

function createWindow() {
  win = new BrowserWindow({
    icon: ICON,
    title: 'Hoshinoumi',
    width: 1440,
    height: 900,
    minWidth: 1180,
    minHeight: 760,
    center: true,
    show: false,
    backgroundColor: '#ffffff',
    autoHideMenuBar: true,
    webPreferences: {
      preload: path.join(__dirname, 'preload.js'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true,
      additionalArguments: ['--hoshinoumi-config=' + encodeURIComponent(JSON.stringify({ apiBase: shellSettings.apiBase, apiPrefix: shellSettings.apiPrefix, startRoute: shellSettings.startRoute }))],
    },
  })
  const chromeMajor = Number(String(process.versions.chrome || '0').split('.')[0])
  if (chromeMajor > 0 && chromeMajor < 110) {
    logTray('compat:low-chromium ' + process.versions.chrome)
    win.loadFile(path.join(__dirname, 'compat.html'))
  } else {
    win.loadFile(FRONTEND, { hash: normalizeRoute(shellSettings.startRoute) })
  }
  win.once('ready-to-show', () => win.show())
  win.on('close', (e) => {
    if (!quitting) { e.preventDefault(); win.hide() }
  })
  win.on('minimize', (e) => {
    e.preventDefault()
    win.hide()
  })
  win.webContents.setWindowOpenHandler(({ url }) => {
    if (/^https?:/i.test(url)) shell.openExternal(url)
    return { action: 'deny' }
  })
  win.webContents.on('did-fail-load', (_e, code, desc, url) => {
    logTray('load:fail ' + code + ' ' + desc + ' ' + url)
    if (!String(url).includes('fallback.html')) win.loadFile(path.join(__dirname, 'fallback.html'))
  })
  win.webContents.on('render-process-gone', (_e, details) => {
    logTray('renderer:gone ' + JSON.stringify(details))
    win.loadFile(path.join(__dirname, 'fallback.html'))
  })
}

function toggleMini() {
  if (!shellSettings.miniWindow) { logTray('mini:disabled'); return }
  if (mini) {
    if (mini.isVisible()) mini.hide()
    else { mini.show(); mini.focus() }
    return
  }
  mini = new BrowserWindow({
    icon: ICON,
    width: 360,
    height: 130,
    frame: false,
    resizable: false,
    alwaysOnTop: true,
    skipTaskbar: true,
    show: false,
    backgroundColor: '#f8fbff',
    webPreferences: {
      preload: path.join(__dirname, 'preload.js'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true,
    },
  })
  if (win) win.hide()
  mini.loadFile(path.join(__dirname, 'mini.html'))
  mini.webContents.on('did-fail-load', (_e, code, desc) => logTray('mini:load-fail ' + code + ' ' + desc))
  mini.once('ready-to-show', () => { logTray('mini:ready'); mini.show() })
  setTimeout(() => { try { if (mini && !mini.isVisible()) { logTray('mini:fallback-show'); mini.show() } } catch {} }, 1200)
  mini.on('closed', () => { mini = null })
}

function refreshTrayMenu() {
  if (!tray) return
  tray.setContextMenu(Menu.buildFromTemplate([
    { label: '打开主窗口', click: () => { if (win) { win.show(); win.focus() } } },
    { label: '迷你窗口', enabled: !!shellSettings.miniWindow, click: toggleMini },
    { label: '发送测试通知', click: () => showNotification('Hoshinoumi', '桌面通知已接通') },
    { label: '插件管理', click: openPlugins },
    { label: '代码模式', click: openCodeMode },
    { label: '设置', click: openSettings },
    { label: '检查更新', click: checkUpdate },
    { label: '回退上一版本', click: rollbackUpdate },
    { type: 'separator' },
    { label: '退出', click: () => { quitting = true; app.quit() } },
  ]))
}
function showNotification(title, body) {
  if (!Notification.isSupported()) return
  const notice = new Notification({ title: String(title || 'Hoshinoumi'), body: String(body || ''), icon: ICON })
  notice.show()
  if (win && !win.isFocused()) win.flashFrame(true)
}
function applyMiniState() {
  refreshTrayMenu()
  try {
    if (shellSettings.miniWindow) globalShortcut.register('CommandOrControl+Shift+M', toggleMini)
    else { globalShortcut.unregister('CommandOrControl+Shift+M'); if (mini) mini.hide() }
    globalShortcut.register('CommandOrControl+Shift+H', () => { if (win) { win.show(); win.focus() } })
    globalShortcut.register('CommandOrControl+Shift+D', () => { if (win) { win.show(); win.focus(); win.webContents.executeJavaScript("location.hash='#/downloads'").catch(() => {}) } })
  } catch {}
}
function openPlugins() {
  if (!win) return
  win.show(); win.focus()
  win.webContents.executeJavaScript("location.hash='#/plugins'").catch(() => {})
}
function openCodeMode() {
  if (!win) return
  win.show(); win.focus()
  win.webContents.executeJavaScript("if (location.hash !== '#/chat') location.hash='#/chat'; setTimeout(() => window.dispatchEvent(new CustomEvent('hoshinoumi:chat-mode', { detail: 'code' })), 260)").catch(() => {})
}
function openSettings() {
  if (settingsWin) { settingsWin.show(); settingsWin.focus(); return }
  settingsWin = new BrowserWindow({ width: 440, height: 390, resizable: false, autoHideMenuBar: true, title: 'Hoshinoumi 设置', webPreferences: { preload: path.join(__dirname, 'preload.js'), contextIsolation: true, nodeIntegration: false, sandbox: true } })
  settingsWin.loadFile(path.join(__dirname, 'settings.html'))
  settingsWin.on('closed', () => { settingsWin = null })
}
function readUpdateState() { try { return JSON.parse(fs.readFileSync(UPDATE_STATE, 'utf8')) } catch { return null } }
function writeUpdateState(next) { try { fs.mkdirSync(UPDATES_DIR, { recursive: true }); fs.writeFileSync(UPDATE_STATE, JSON.stringify(next, null, 2)) } catch {} }
function sha256(buffer) { return crypto.createHash('sha256').update(Buffer.from(buffer)).digest('hex') }
async function downloadUpdate(manifest) {
  const res = await fetch(manifest.url, { redirect: 'follow' })
  if (!res.ok) throw new Error('下载失败 HTTP ' + res.status)
  const buf = await res.arrayBuffer()
  const hash = sha256(buf)
  if (manifest.sha256 && hash.toLowerCase() !== String(manifest.sha256).toLowerCase()) throw new Error('SHA256 校验失败')
  fs.mkdirSync(UPDATES_DIR, { recursive: true })
  const file = path.join(UPDATES_DIR, 'Hoshinoumi-' + manifest.version + '.exe')
  fs.writeFileSync(file, Buffer.from(buf))
  const previous = readUpdateState()
  writeUpdateState({ current: { version: manifest.version, file }, previous: previous?.current || null })
  return file
}
async function installUpdate(file) {
  const err = await shell.openPath(file)
  if (err) await dialog.showMessageBox({ type: 'error', title: '启动安装包失败', message: err })
}
async function rollbackUpdate() {
  const state = readUpdateState()
  const file = state?.previous?.file
  if (!file || !fs.existsSync(file)) {
    await dialog.showMessageBox({ type: 'info', title: '回退', message: '没有可用的上一版本安装包' })
    return
  }
  await installUpdate(file)
}
async function checkUpdate(silent = false) {
  const base = String(shellSettings.apiBase || 'http://127.0.0.1:27005').replace(/\/$/, '')
  const url = String(shellSettings.updateUrl || '').trim() || (base + '/api/app/update?platform=windows')
  if (!url) return
  try {
    const res = await fetch(url, { headers: { accept: 'application/json' } })
    if (!res.ok) throw new Error('HTTP ' + res.status)
    const manifest = await res.json()
    const current = app.getVersion()
    if (!manifest.version) throw new Error('manifest.version 缺失')
    if (manifest.version === current) {
      if (!silent) await dialog.showMessageBox({ type: 'info', title: '检查更新', message: '已是最新版本', detail: '当前 ' + current })
      return
    }
    const answer = await dialog.showMessageBox({
      type: 'info', title: '发现新版本', buttons: ['下载并安装', '取消'], defaultId: 0, cancelId: 1,
      message: '当前 ' + current + ' → ' + manifest.version, detail: manifest.notes || '',
    })
    if (answer.response !== 0) return
    if (manifest.url && !/^https?:/i.test(manifest.url)) manifest.url = base + (String(manifest.url).startsWith('/') ? '' : '/') + manifest.url
    const file = await downloadUpdate(manifest)
    await installUpdate(file)
  } catch (e) {
    if (!silent) await dialog.showMessageBox({ type: 'error', title: '检查更新失败', message: String(e) })
  }
}

function attachDownloadLanding() {
  try {
    const targetRoot = path.join(app.getPath('downloads'), 'Hoshinoumi')
    fs.mkdirSync(targetRoot, { recursive: true })
    session.defaultSession.on('will-download', (_event, item) => {
      const name = String(item.getFilename() || 'download.bin').replace(/[\\/:*?"<>|]/g, '_')
      item.setSavePath(path.join(targetRoot, name))
      item.once('done', (_e, state) => {
        if (state === 'completed') {
          showNotification('下载完成', name)
        } else {
          logTray('download:' + state + ' ' + name)
        }
      })
    })
  } catch (e) { logTray('download:init-fail ' + String(e)) }
}

function createTray() {
  try {
    logTray('tray:create start')
    const image = nativeImage.createFromPath(ICON).resize({ width: 16, height: 16 })
    if (image.isEmpty()) throw new Error('empty tray icon')
    tray = new Tray(image)
    tray.setToolTip('Hoshinoumi')
    refreshTrayMenu()
    tray.on('click', () => { if (win) { win.isVisible() ? win.hide() : win.show(); if (win.isVisible()) win.focus() } })
    tray.on('double-click', () => { if (win) { win.show(); win.focus() } })
    logTray('tray:create ok')
  } catch (e) { logTray('tray:error ' + String(e)) }
}

if (!app.requestSingleInstanceLock()) {
  app.quit()
} else {
  app.on('will-quit', () => globalShortcut.unregisterAll())
  app.on('second-instance', (_event, argv) => {
    const link = (argv || []).find((a) => String(a).startsWith('hoshinoumi://'))
    if (link) handleDeepLink(link)
    if (win) { if (win.isMinimized()) win.restore(); win.focus() }
  })
  app.on('open-url', (event, url) => { event.preventDefault(); handleDeepLink(url) })
  app.whenReady().then(() => {
    ipcMain.on('window:minimize', () => win?.minimize())
    ipcMain.on('window:maximize', () => win?.isMaximized() ? win.unmaximize() : win?.maximize())
    ipcMain.on('window:close', () => win?.close())
    ipcMain.on('window:open-main', () => { if (win) { win.show(); win.focus() }; mini?.hide() })
    ipcMain.on('window:open-route', (_event, route) => { if (win) { win.show(); win.focus(); win.webContents.executeJavaScript(`location.hash=${JSON.stringify('#' + normalizeRoute(route))}`).catch(() => {}) } })
    ipcMain.on('window:close-mini', () => mini?.hide())
    ipcMain.on('window:toggle-mini', toggleMini)
    ipcMain.on('window:notify', (_event, payload) => showNotification(payload?.title, payload?.body))
    ipcMain.on('fallback:retry', () => { if (win) win.loadFile(FRONTEND, { hash: normalizeRoute(shellSettings.startRoute) }) })
    ipcMain.handle('settings:get', () => shellSettings)
    ipcMain.handle('settings:test', async (_e, apiBase) => {
      try {
        const base = String(apiBase || '').trim().replace(/\/$/, '')
        if (!/^https?:\/\//i.test(base)) return { ok: false, error: '地址必须是 http(s) URL' }
        const controller = new AbortController()
        const timer = setTimeout(() => controller.abort(), 5000)
        const res = await fetch(base + '/healthz', { signal: controller.signal, headers: { accept: 'application/json' } })
        clearTimeout(timer)
        return { ok: res.ok, status: res.status }
      } catch (e) { return { ok: false, error: String(e) } }
    })
    ipcMain.handle('settings:set-mini', (_e, enabled) => { shellSettings.miniWindow = Boolean(enabled); saveSettings(); applyMiniState(); return shellSettings })
    ipcMain.handle('settings:save', (_e, next) => { shellSettings = { ...shellSettings, ...next, miniWindow: !!next?.miniWindow }; saveSettings(); applyMiniState(); if (win) { win.loadFile(FRONTEND, { hash: normalizeRoute(shellSettings.startRoute) }); win.show(); win.focus() } return shellSettings })
    loadSettings()
    attachDownloadLanding()
    createWindow()
    handleDeepLink((process.argv || []).find((a) => String(a).startsWith('hoshinoumi://')))
    createTray()
    applyMiniState()
    if (process.argv.includes('--mini')) toggleMini()
    if (process.argv.includes('--settings')) openSettings()
    setTimeout(() => { void checkUpdate(true) }, 15000)
  })
  app.on('before-quit', () => { quitting = true })
  app.on('window-all-closed', () => { if (quitting && process.platform !== 'darwin') app.quit() })
  app.on('activate', () => { if (BrowserWindow.getAllWindows().length === 0) createWindow() })
}
