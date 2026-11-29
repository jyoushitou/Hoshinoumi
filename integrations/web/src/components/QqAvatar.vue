<script setup lang="ts">
import { computed, onBeforeUnmount, ref, watch } from 'vue'
import { http } from '@/api/client'
import { useAuthStore } from '@/stores/auth'
const props = defineProps<{ qq?: string | number; group?: string | number; name?: string; size?: number }>()
const auth = useAuthStore()
const failed = ref(false)
const blobUrl = ref('')
let objectUrl = ''
let retryTimer: ReturnType<typeof setTimeout> | null = null
const endpoint = computed(() => {
  const group = String(props.group || '').trim()
  const qq = String(props.qq || '').trim()
  if (group) return `/api/avatar?type=group&id=${encodeURIComponent(group)}`
  if (qq && qq !== '0') return `/api/avatar?type=qq&id=${encodeURIComponent(qq)}`
  return ''
})
const initial = computed(() => String(props.name || props.qq || '?').trim().slice(0, 1) || '?')
const altText = computed(() => String(props.name || props.qq || 'avatar'))
function scheduleRetry() {
  if (retryTimer || !endpoint.value || !auth.token) return
  retryTimer = setTimeout(() => {
    retryTimer = null
    if (auth.token) void load()
  }, 60000)
}
async function load() {
  if (retryTimer) { clearTimeout(retryTimer); retryTimer = null }
  if (objectUrl) { URL.revokeObjectURL(objectUrl); objectUrl = '' }
  blobUrl.value = ''
  failed.value = false
  if (!endpoint.value || !auth.token) { failed.value = true; return }
  try {
    const blob = await http.blob(endpoint.value)
    objectUrl = URL.createObjectURL(blob)
    blobUrl.value = objectUrl
  } catch {
    failed.value = true
    scheduleRetry()
  }
}
watch([endpoint, () => auth.token], () => { void load() }, { immediate: true })
onBeforeUnmount(() => {
  if (retryTimer) { clearTimeout(retryTimer); retryTimer = null }
  if (objectUrl) URL.revokeObjectURL(objectUrl)
})
</script>
<template>
  <span class="qq-avatar"><img v-if="blobUrl && !failed" :src="blobUrl" :alt="altText" referrerpolicy="no-referrer" @error="failed = true; scheduleRetry()"><b v-else>{{ initial }}</b></span>
</template>
<style scoped>
.qq-avatar{display:grid;place-items:center;overflow:hidden;background:#dbeafe;color:#1d4ed8;flex:none;border-radius:inherit}.qq-avatar img{width:100%;height:100%;object-fit:cover;display:block}.qq-avatar b{font-size:inherit;font-weight:700}
</style>
