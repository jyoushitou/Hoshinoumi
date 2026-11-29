<script setup lang="ts">
import { computed, ref, watch } from 'vue'
import { http } from '@/api/client'
import { useSessionStore } from '@/stores/session'
const props = defineProps<{ open: boolean }>()
const emit = defineEmits<{ (e: 'close'): void; (e: 'created', id: string): void }>()
const session = useSessionStore()
const name = ref('')
const memberList = ref<string[]>([])
const memberInput = ref('')
const memberInputEl = ref<HTMLInputElement | null>(null)
const busy = ref(false)
const error = ref('')
const MAX_MEMBERS = 50
const recommended = computed(() => session.conversations
  .filter(c => c.type === 'private' && /^\d{5,12}$/.test(String(c.target_id)))
  .slice(0, 6))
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
  name.value = ''
  memberList.value = []
  memberInput.value = ''
  error.value = ''
})
</script>

<template>
  <div v-if="open" class="mask" @click.self="emit('close')">
    <div class="card">
      <header><b>新建群聊</b><button type="button" @click="emit('close')">×</button></header>
      <label>群名<input v-model="name" maxlength="40" placeholder="例如：周末出游"></label>
      <label>成员 QQ</label>
      <div class="member-box" @click="memberInputEl?.focus()">
        <span v-for="qq in memberList" :key="qq" class="member-chip">{{ qq }}<button type="button" title="移除" @click.stop="removeMember(qq)">×</button></span>
        <input ref="memberInputEl" v-model="memberInput" @keydown.enter.prevent="addMember()" @keydown.backspace="onBackspace" @paste="onPaste" placeholder="输入 QQ，回车添加" maxlength="120">
        <span class="member-count">还可以添加 {{ Math.max(0, MAX_MEMBERS - memberList.length) }} 个</span>
      </div>
      <div v-if="recommended.length" class="recommend">
        <span>推荐成员：</span>
        <button v-for="c in recommended" :key="c.target_id" type="button" @click="addMember(String(c.target_id))" :title="String(c.name || c.target_id)">{{ c.name || c.target_id }}</button>
      </div>
      <div v-if="error" class="error">{{ error }}</div>
      <button class="primary" type="button" :disabled="busy" @click="create">{{ busy ? '创建中…' : '创建群聊' }}</button>
    </div>
  </div>
</template>

<style scoped>
.mask{position:fixed;inset:0;z-index:60;background:rgba(15,23,42,.35);backdrop-filter:blur(3px);display:flex;align-items:center;justify-content:center;padding:18px}.card{width:100%;max-width:440px;background:#fff;border:1px solid #dbe8ff;border-radius:14px;padding:16px;box-shadow:0 18px 45px rgba(37,99,235,.18)}header{display:flex;align-items:center;margin-bottom:10px}header b{font-size:14px;color:#17263b}header button{margin-left:auto;border:0;background:none;color:#8a9bb0;font-size:18px;cursor:pointer}label{display:block;font-size:9px;color:#8a9bb0;margin-bottom:9px}input{display:block;width:100%;box-sizing:border-box;border:1px solid #dbe8ff;border-radius:8px;background:#f8fbff;color:#243b55;font:10.5px inherit;outline:0;padding:7px 8px;margin-top:3px}input:focus{border-color:#93b7fa;box-shadow:0 0 0 3px rgba(37,99,235,.08)}
.member-box{display:flex;flex-wrap:wrap;align-items:center;gap:5px;min-height:40px;border:1px solid #dbe8ff;border-radius:8px;background:#f8fbff;padding:5px 7px;cursor:text}.member-box:focus-within{border-color:#93b7fa;box-shadow:0 0 0 3px rgba(37,99,235,.08)}.member-box input{flex:1;min-width:130px;width:auto;border:0;background:none;padding:4px 2px;margin:0;box-shadow:none}.member-chip{display:inline-flex;align-items:center;gap:3px;height:24px;padding:0 4px 0 7px;border-radius:6px;background:#eef4ff;border:1px solid #c7dcff;color:#1d4ed8;font:10px/1 inherit}.member-chip button{border:0;background:none;color:#5f83b5;font-size:13px;line-height:1;padding:0 2px;cursor:pointer}.member-chip button:hover{color:#b91c1c}.member-count{margin-left:auto;font-size:8px;color:#a2b2c6;white-space:nowrap}
.recommend{display:flex;align-items:center;flex-wrap:wrap;gap:5px;margin:6px 0 9px;font-size:8px;color:#9aabc0}.recommend button{border:1px solid #e3ebf7;background:#fff;color:#5f7189;border-radius:6px;font:8px inherit;padding:4px 7px;cursor:pointer}.recommend button:hover{background:#eef4ff;border-color:#c7dcff;color:#1d4ed8}
.primary{width:100%;height:32px;border:0;border-radius:8px;background:#2563eb;color:#fff;font:10px inherit;font-weight:700;cursor:pointer}.primary:disabled{opacity:.55}.error{font-size:9px;color:#b91c1c;background:#fff5f5;border:1px solid #fecaca;border-radius:6px;padding:5px 7px;margin-bottom:7px}
</style>
