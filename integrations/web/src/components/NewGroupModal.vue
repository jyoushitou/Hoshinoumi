<script setup lang="ts">
import { computed, ref, watch } from 'vue'
import { http } from '@/api/client'
import { useSessionStore } from '@/stores/session'
const props = defineProps<{ open: boolean; initialMode?: 'private' | 'group' }>()
const emit = defineEmits<{ (e: 'close'): void; (e: 'created', id: string): void; (e: 'select', target: string): void }>()
const session = useSessionStore()
interface InstanceUser { id: string; name: string; nickname?: string; role?: string; status?: string }
const instanceUsers = ref<InstanceUser[]>([])
let usersLoaded = false
const mode = ref<'private' | 'group'>('private')
const name = ref('')
const memberList = ref<string[]>([])
const memberInput = ref('')
const memberInputEl = ref<HTMLInputElement | null>(null)
const busy = ref(false)
const error = ref('')
const MAX_MEMBERS = 50
const contacts = computed(() => {
  const conv = new Map(session.conversations.filter(c => c.type === 'private').map(c => [String(c.target_id), c]))
  const users = instanceUsers.value.filter(u => u.status !== 'banned').map(u => ({
    target_id: String(u.id),
    name: u.nickname || u.name || String(u.id),
    last_message: `QQ ${u.id} · ${conv.get(String(u.id))?.last_message || (u.role === 'owner' ? 'owner' : '实例用户')}`,
  }))
  if (users.length) return users
  return session.conversations.filter(c => c.type === 'private' && !String(c.target_id).startsWith('mode:')).map(c => ({ target_id: String(c.target_id), name: String(c.name || c.target_id), last_message: `QQ ${c.target_id} · ${String(c.last_message || '私聊 · 记忆同步')}` }))
})
const recommended = computed(() => contacts.value.filter(c => /^\d{5,12}$/.test(String(c.target_id))).slice(0, 6))
async function loadUsers() {
  if (usersLoaded) return
  usersLoaded = true
  try {
    const r = await http.get<{ data?: InstanceUser[] }>('/api/users')
    instanceUsers.value = Array.isArray(r.data) ? r.data : []
  } catch { instanceUsers.value = [] }
}
function addMember(raw = memberInput.value) {
  const parts = raw.split(/[,，\s]+/).map(x => x.trim()).filter(Boolean)
  for (const qq of parts) {
    if (!/^\d{5,12}$/.test(qq)) { error.value = '成员 QQ 必须是 5-12 位数字'; continue }
    if (memberList.value.includes(qq)) continue
    if (memberList.value.length >= MAX_MEMBERS) { error.value = `最多 ${MAX_MEMBERS} 个成员`; break }
    memberList.value.push(qq)
    error.value = ''
  }
  memberInput.value = ''
}
function removeMember(qq: string) { memberList.value = memberList.value.filter(x => x !== qq) }
function onBackspace() {
  if (memberInput.value || !memberList.value.length) return
  memberList.value.pop()
}
function onPaste(event: ClipboardEvent) {
  const text = event.clipboardData?.getData('text') || ''
  if (!text) return
  event.preventDefault()
  addMember(text)
}
function pickContact(target: string) {
  emit('select', target)
  emit('close')
}
function switchMode(next: 'private' | 'group') {
  mode.value = next
  error.value = ''
}
async function create() {
  if (!name.value.trim()) { error.value = '群名不能为空'; return }
  if (memberInput.value.trim()) addMember()
  if (error.value) return
  busy.value = true
  error.value = ''
  try {
    const r = await http.post<{ id?: string; message?: string }>('/api/groups', { name: name.value.trim(), members: memberList.value })
    if (!r.id) throw new Error(r.message || '创建失败')
    name.value = ''
    memberList.value = []
    memberInput.value = ''
    emit('created', r.id)
  } catch (e) {
    error.value = e instanceof Error ? e.message : '创建失败'
  } finally {
    busy.value = false
  }
}
watch(() => props.open, value => {
  if (!value) return
  mode.value = props.initialMode || 'private'
  void loadUsers()
  name.value = ''
  memberList.value = []
  memberInput.value = ''
  error.value = ''
})
</script>

<template>
  <div v-if="open" class="mask" @click.self="emit('close')">
    <div class="card">
      <header><b>{{ mode === 'group' ? '新建群聊' : '发起私聊' }}</b><button type="button" @click="emit('close')">×</button></header>
      <p class="sub">选择私聊联系人或创建自有客户端群聊。</p>
      <div class="mode-tabs">
        <button type="button" :class="{ on: mode === 'private' }" @click="switchMode('private')">发起私聊</button>
        <button type="button" :class="{ on: mode === 'group' }" @click="switchMode('group')">创建群聊</button>
      </div>

      <template v-if="mode === 'private'">
        <div class="section-label">选择联系人</div>
        <div v-if="contacts.length" class="contact-list">
          <button v-for="c in contacts" :key="c.target_id" type="button" class="contact" @click="pickContact(String(c.target_id))">
            <span class="contact-av">{{ String(c.name || c.target_id).slice(0, 1) }}</span>
            <span class="contact-copy"><b>{{ c.name || c.target_id }}</b><small>{{ c.last_message || '私聊 · 记忆同步' }}</small></span>
            <span class="pick">选择</span>
          </button>
        </div>
        <div v-else class="empty">暂无实例用户</div>
      </template>

      <template v-else>
        <label>群名<input v-model="name" maxlength="40" placeholder="例如：周末出游"></label>
        <label>成员 QQ</label>
        <div class="member-box" @click="memberInputEl?.focus()">
          <span v-for="qq in memberList" :key="qq" class="member-chip">{{ qq }}<button type="button" title="移除" @click.stop="removeMember(qq)">×</button></span>
          <input ref="memberInputEl" v-model="memberInput" @keydown.enter.prevent="addMember()" @keydown.backspace="onBackspace" @paste="onPaste" placeholder="输入 QQ，回车添加" maxlength="120">
          <span class="member-count">还可以添加 {{ Math.max(0, MAX_MEMBERS - memberList.length) }} 个</span>
        </div>
        <div v-if="recommended.length" class="recommend">
          <span>推荐成员：</span>
          <button v-for="c in recommended" :key="'r'+c.target_id" type="button" @click="addMember(String(c.target_id))" :title="String(c.name || c.target_id)">{{ c.name || c.target_id }}</button>
        </div>
        <div v-if="error" class="error">{{ error }}</div>
        <button class="primary" type="button" :disabled="busy" @click="create">{{ busy ? '创建中…' : '创建群聊' }}</button>
      </template>
      <button class="cancel" type="button" @click="emit('close')">取消</button>
    </div>
  </div>
</template>

<style scoped>
.mask{position:fixed;inset:0;z-index:60;background:rgba(15,23,42,.35);backdrop-filter:blur(3px);display:flex;align-items:center;justify-content:center;padding:18px}.card{width:100%;max-width:440px;background:#fff;border:1px solid #dbe8ff;border-radius:14px;padding:16px;box-shadow:0 18px 45px rgba(37,99,235,.18)}header{display:flex;align-items:center;margin-bottom:2px}header b{font-size:15px;color:#17263b}header button{margin-left:auto;border:0;background:none;color:#8a9bb0;font-size:18px;cursor:pointer}.sub{margin:3px 0 12px;font-size:9.5px;color:#7d8ca3;line-height:1.55}.mode-tabs{display:flex;gap:7px;margin-bottom:13px}.mode-tabs button{flex:1;height:34px;border:1px solid #dbe8ff;border-radius:8px;background:#fff;color:#2563eb;font:10px inherit;cursor:pointer}.mode-tabs button.on{background:#eef4ff;border-color:#93b7fa;font-weight:700}.mode-tabs button:hover{background:#f4f9ff}.section-label{font-size:9px;color:#8a9bb0;margin-bottom:5px}.contact-list{display:flex;flex-direction:column}.contact{display:flex;align-items:center;gap:9px;width:100%;border:0;border-bottom:1px solid #f1f5fb;background:#fff;padding:8px 2px;text-align:left;cursor:pointer}.contact:last-child{border-bottom:0}.contact:hover{background:#f8fbff}.contact-av{width:32px;height:32px;border-radius:9px;background:#eef4ff;display:grid;place-items:center;color:#2563eb;font-size:11px;flex:none}.contact-copy{min-width:0;flex:1}.contact-copy b{display:block;font-size:10px;color:#1e3a5f}.contact-copy small{display:block;font-size:8px;color:#9aabc0;margin-top:2px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.pick{color:#2563eb;font-size:9px;flex:none}.empty{padding:22px 0;text-align:center;font-size:9px;color:#9aabc0}
label{display:block;font-size:9px;color:#8a9bb0;margin-bottom:9px}input{display:block;width:100%;box-sizing:border-box;border:1px solid #dbe8ff;border-radius:8px;background:#f8fbff;color:#243b55;font:10.5px inherit;outline:0;padding:7px 8px;margin-top:3px}input:focus{border-color:#93b7fa;box-shadow:0 0 0 3px rgba(37,99,235,.08)}
.member-box{display:flex;flex-wrap:wrap;align-items:center;gap:5px;min-height:40px;border:1px solid #dbe8ff;border-radius:8px;background:#f8fbff;padding:5px 7px;cursor:text}.member-box:focus-within{border-color:#93b7fa;box-shadow:0 0 0 3px rgba(37,99,235,.08)}.member-box input{flex:1;min-width:130px;width:auto;border:0;outline:0;background:none;padding:4px 2px;margin:0;box-shadow:none}.member-chip{display:inline-flex;align-items:center;gap:3px;height:24px;padding:0 4px 0 7px;border-radius:6px;background:#eef4ff;border:1px solid #c7dcff;color:#1d4ed8;font:10px/1 inherit}.member-chip button{border:0;background:none;color:#5f83b5;font-size:13px;line-height:1;padding:0 2px;cursor:pointer}.member-chip button:hover{color:#b91c1c}.member-count{margin-left:auto;font-size:8px;color:#a2b2c6;white-space:nowrap}
.recommend{display:flex;align-items:center;flex-wrap:wrap;gap:5px;margin:6px 0 9px;font-size:8px;color:#9aabc0}.recommend button{border:1px solid #e3ebf7;background:#fff;color:#5f7189;border-radius:6px;font:8px inherit;padding:4px 7px;cursor:pointer}.recommend button:hover{background:#eef4ff;border-color:#c7dcff;color:#1d4ed8}
.primary{width:100%;height:32px;border:0;border-radius:8px;background:#2563eb;color:#fff;font:10px inherit;font-weight:700;cursor:pointer}.primary:disabled{opacity:.55}.error{font-size:9px;color:#b91c1c;background:#fff5f5;border:1px solid #fecaca;border-radius:6px;padding:5px 7px;margin-bottom:7px}.cancel{display:block;margin:7px auto 0;border:0;background:none;color:#8a9bb0;font:9px inherit;cursor:pointer}.cancel:hover{color:#2563eb}
</style>
