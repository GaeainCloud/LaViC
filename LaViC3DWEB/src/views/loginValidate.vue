<template>
  <div class=""></div>
</template>

<script setup>
import {ref,reactive, onMounted} from "vue"
import { useRouter, useRoute } from 'vue-router';
const route = useRoute()
const router = useRouter()
onMounted(() => {
  if(route.query.token) {
      sessionStorage.setItem('token',route.query.token)
      sessionStorage.setItem('tenantId', route.query.tenantId)
      sessionStorage.setItem('userName', route.query.userName)
      router.push({
        path: '/'
      })
  }
})


</script>

<style lang="scss"></style>
