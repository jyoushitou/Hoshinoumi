import { ref } from 'vue'
import { getDeviceId, http } from '@/api/client'
import { useAuthStore } from '@/stores/auth'
import { useSessionStore } from '@/stores/session'

export interface DeliveryPush {
  id: string
  text: string
  target: string
  createdAt: string
}

const KEY = 'hsh_web_delivery'
export const latestPush = ref<DeliveryPush | null>(null)
let timer: ReturnType<typeof setTimeout> | null = null
let running = false
let afterId = 0
let endpoint: { id: number; token: string } | null = null
let clearTimer: ReturnType<typeof setTimeout> | null = null
let registering: Promise<void> | null = null

function loadSaved(): { id: number; token: string; after?: number } | null {
  try {
    const raw = JSON.parse(localStorage.getItem(KEY) || 'null') as { id?: number; token?: string; after?: number } | null
    if (raw && Number(raw.id) > 0 && raw.token) return { id: Number(raw.id), token: String(raw.token), after: Number(raw.after || 0) }
  } catch { /* ignore */ }
  return null
}

function saveSaved() {
  if (!endpoint) { localStorage.removeItem(KEY); return }
  try { localStorage.setItem(KEY, JSON.stringify({ ...endpoint, after: afterId })) } catch { /* ignore */ }
}

function showPush(text: string, target: string, id: string) {
  const session = useSessionStore()
  const messageId = 'push-' + id
  if (!session.messages.some(m => String(m.id) === messageId)) {
    session.messages.push({
      id: messageId,
      role: 'assistant',
      content: text,
      created_at: new Date().toISOString().slice(0, 19).replace('T', ' '),
    })
  }
  latestPush.value = { id, text, target, createdAt: new Date().toISOString() }
  window.dispatchEvent(new CustomEvent('hoshinoumi:push', { detail: latestPush.value }))
  if (clearTimer) clearTimeout(clearTimer)
  clearTimer = setTimeout(() => { latestPush.value = null }, 8000)
}

async function ensureEndpoint(): Promise<boolean> {
  const auth = useAuthStore()
  if (!auth.token) return false
  const saved = loadSaved()
  if (saved) {
    endpoint = { id: saved.id, token: saved.token }
    afterId = saved.after || 0
    return true
  }
  if (registering) { await registering; return Boolean(endpoint) }
  registering = (async () => {
    const device = getDeviceId().slice(0, 8)
    for (let attempt = 0; attempt < 2; attempt += 1) {
      try {
        const name = attempt === 0 ? `web-${device}` : `web-${device}-${Date.now().toString(36)}`
        const result = await http.post<{ endpoint?: { id?: number }; token?: string }>('/api/endpoints', { name, kind: 'web' })
        if (result.endpoint?.id && result.token) {
          endpoint = { id: Number(result.endpoint.id), token: result.token }
          afterId = 0
          saveSaved()
          return
        }
      } catch { /* retry with a unique name */ }
    }
  })()
  try { await registering } finally { registering = null }
  return Boolean(endpoint)
}

async function poll() {
  if (!running) return
  const auth = useAuthStore()
  if (!auth.loggedIn || !auth.token) return
  if (!(await ensureEndpoint()) || !endpoint) return schedule()
  try {
    const url = `/api/endpoints/${endpoint.id}/messages?after_id=${afterId}&limit=50&endpoint_token=${encodeURIComponent(endpoint.token)}`
    const res = await fetch(url, {
      headers: { authorization: `Bearer ${auth.token}`, 'x-device-id': getDeviceId() },
    })
    if (res.status === 401 || res.status === 403) {
      endpoint = null; afterId = 0; localStorage.removeItem(KEY)
      return schedule()
    }
    if (!res.ok) return schedule()
    const body = await res.json() as { messages?: Array<Record<string, unknown>> }
    for (const row of body.messages || []) {
      const rowId = Number(row.id || 0)
      if (rowId > afterId) afterId = rowId
      let payload: { text?: string; target_id?: string; message_id?: string } = {}
      try { payload = JSON.parse(String(row.payload_json || '{}')) } catch { /* ignore */ }
      if (!payload.text) continue
      showPush(payload.text, String(payload.target_id || ''), String(payload.message_id || rowId))
      try {
        await fetch(`/api/endpoints/${endpoint.id}/ack?endpoint_token=${encodeURIComponent(endpoint.token)}`, {
          method: 'POST',
          headers: { 'content-type': 'application/json', authorization: `Bearer ${auth.token}`, 'x-device-id': getDeviceId() },
          body: JSON.stringify({ message_id: row.message_id, endpoint_token: endpoint.token }),
        })
      } catch { /* keep for next poll */ }
    }
    saveSaved()
  } catch { /* offline / retry */ }
  schedule()
}

function schedule() {
  if (!running) return
  if (timer) clearTimeout(timer)
  timer = setTimeout(() => { void poll() }, 3000)
}

export function startDelivery() {
  if (running) return
  const auth = useAuthStore()
  if (!auth.loggedIn) return
  running = true
  void poll()
}

export function stopDelivery() {
  running = false
  if (timer) { clearTimeout(timer); timer = null }
  if (clearTimer) { clearTimeout(clearTimer); clearTimer = null }
  latestPush.value = null
}

export function dismissPush() { latestPush.value = null }
