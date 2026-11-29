<template>
    <div>
      <a-layout class="header-container">
        <!-- <a-layout-header class="header">Header</a-layout-header> -->
        <a-layout >
          <a-layout-sider class="sider">侧边栏</a-layout-sider>
          <a-layout-content class="content">
            <div class="flex-container">
                <div class="flex-main">态势</div>
                <div class="flex-main">
                    <div class="flex-detail">
                        <div class="flex-main">
                            <div class="flex-details">
                                <div class="flex-main">目标动作预案</div>
                                <div class="flex-main">甘特图</div>
                            </div>
                        </div>
                        <div class="flex-main">
                            <div class="flex-details">
                                <div class="flex-main">详细信息</div>
                                <div class="flex-main">敌我识别</div>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
          </a-layout-content>
        </a-layout>
        <a-layout-footer class="footer">
            <div>
                <div>
                    <div style="display: flex; flex-wrap: nowrap; overflow-x: auto;">
                        <div class="footer-content" v-for="item in 16" :key="item">
                            <p>目标威胁块</p>
                            <p>card content</p>
                            <p>card content</p>
                            <p>card content</p>
                            <p>card content</p>
                        
                        </div>
                    </div>
                    
                </div>            
            
            </div>
        </a-layout-footer>
      </a-layout>
    </div>
</template>

<script setup>
import { ref,onMounted } from "vue" 

</script>

<style scoped>
.header-container {
    height: 100vh;
}
.header {
    text-align: center;
    color: #fff;
    height: 64px;
    padding-inline: 50px;
    line-height: 64px;
    background-color: #7dbcea;
}
.content {
    text-align: center;
    min-height: 120px;
    line-height: 120px;
    color: #fff;
    background-color: #979A9A;
}
.sider {
    text-align: center;
    line-height: 120px;
    color: #fff;
    background-color: #B3B6B7 ;
}
.footer {
    text-align: center;
    color: #fff;
    background-color: #CACFD2;
    height: 22vh; 
    overflow-x: auto; 
}
.footer-content {
    background-color: #fff; 
    border-radius: 10px; 
    width: 200px;
    color: black;
    overflow-x: auto; 
    margin-right: 10px;
}
.ant-card .ant-card-body {
  padding: 18px !important;
  border-radius: 0 0 8px 8px;
}
.flex-container {
    display: flex;
    justify-content: space-between;
  }
.flex-main{
    flex: 50%;
    height: 100%;
}
.flex-detail{
    display: flex;
    justify-content: space-between;

}
.flex-detail{
    display: flex;

}
</style>