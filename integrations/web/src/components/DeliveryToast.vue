<script setup lang="ts">
import { useRouter } from 'vue-router'
import { dismissPush, latestPush } from '@/composables/useDelivery'
const router = useRouter()
function openChat() {
  dismissPush()
  if (router.currentRoute.value.path !== '/chat') void router.push('/chat')
}
</script>
<template>
  <Transition name="push">
    <div v-if="latestPush" class="delivery-toast" @click="openChat">
      <div class="dt-head"><span class="dt-dot"></span><b>奈绪 · 主动消息</b><button type="button" @click.stop="dismissPush">×</button></div>
      <p>{{ latestPush.text }}</p>
      <small>点击回到聊天</small>
    </div>
  </Transition>
</template>
<style scoped>
.delivery-toast{position:fixed;right:22px;bottom:22px;z-index:90;width:300px;max-width:calc(100vw - 32px);background:#fff;border:1px solid #c7dcff;border-radius:12px;box-shadow:0 16px 38px rgba(15,35,70,.2);padding:11px 12px;cursor:pointer;animation:push-in .22s ease both}
.dt-head{display:flex;align-items:center;gap:6px;color:#1d4ed8;font-size:10px}.dt-dot{width:7px;height:7px;border-radius:50%;background:#1f9d6b;box-shadow:0 0 0 3px #e9fbf3}.dt-head b{font-weight:700}.dt-head button{margin-left:auto;border:0;background:none;color:#9aabc0;font-size:16px;line-height:1;cursor:pointer}.delivery-toast p{margin:6px 0 4px;font-size:11px;line-height:1.65;color:#405872;display:-webkit-box;-webkit-line-clamp:4;-webkit-box-orient:vertical;overflow:hidden;white-space:pre-wrap}.delivery-toast small{font-size:8px;color:#9aabc0}
.push-enter-active,.push-leave-active{transition:opacity .18s,transform .18s}.push-enter-from,.push-leave-to{opacity:0;transform:translateY(6px)}
@media(max-width:820px){.delivery-toast{right:12px;bottom:78px;left:12px;width:auto}}
</style>
