<template>
    <div class="LLM-container">
        <div class="knowledgeLLM"  id="scrollContainer">
            <div v-if="contentArray.dialog.length" class="centeredDiv">
                <div v-for="(itemDislog,indexDialog) in contentArray.dialog" :key="indexDialog.id || indexDialog">
                    <div v-if="indexDialog % 2 === 0" style="padding: 5px 0;">
                        <span class="img-title"><img src="../../assets/image/graph.svg" class="contentImg" />You</span>
                        <div style="margin-left: calc(2rem + 10px);">{{ itemDislog.content }}</div>
                        <div v-if="loading && indexDialog === contentArray.dialog.length - 1" style="margin-left: calc(2rem + 10px);
                            margin-top: 20px;">正在查询...</div>
                        <!-- <div v-if="loading && indexDialog === contentArray.dialog.length - 1">正在查询<span style="color: #66CDAA; background-color: rgba(247,248,250,0);">知识库</span>...</div> -->
                    </div>
                    <div v-else style="padding: 5px 0;">
                        <div ><span class="img-title"><img src="../../assets/image/AI.png" class="contentImg" />knowledgeChat</span></div>
                        <!-- 回答 -->
                        <div style="margin-left: calc(2rem + 10px);margin-bottom: 10px;padding: 1px;text-align: justify;" v-html="getFormattedContent(itemDislog.content)" @click="handleLinkClick"></div>
                    </div>
                </div>
            </div>
            <!-- 图标 -->
            <div v-else class="promptContent">                                                                                                                                                                                                                                                                                                                                                                                                       
                <div>
                    <div class="promptIcon">
                        <!-- <img src="../../assert/image/AI.svg" style="width: 5rem;" /> -->
                    </div>
                    <div>
                        <p style="font-size: 1.4rem; line-height: 3rem; margin: 0;letter-spacing: 2px;">模型知识库</p>
                    </div>   
                </div>
            </div>
        </div>
        <!-- 提问框 -->
        <div style="display: flex;">
            <a-textarea 
                v-model:value="textarea" 
                placeholder="请输入内容" 
                :rows="2"
                :disabled="textLoad"
                @keyup.enter="handleEnter"
                style="resize: none;"
            />
            <a-button @click="handleEnter" :disabled="textLoad" style="height: 100%;">发送</a-button>
        </div>
    </div>
</template>

<script setup>
import { ref,onMounted, watch,defineEmits,nextTick } from "vue" 
import {knowledgeChat,LLMChain} from '../../utils/chat.js'
import axios from "axios";
import { message } from 'ant-design-vue';

let contentArray= ref({
    dialog: []
})
let loading = ref(false)  //回复loading
let textarea = ref('')   //文本框绑定
let textLoad = ref(false)  //textarea的loading
const predefinedResponses = [
    {
        keywords: ['身份信息'],
        response: '在认知域中，可以通过分析目标对象的上网痕迹、购物记录、社交状态等数据来采集不同维度的认知数据，为高效掌握其价值观念、舆论立场等提供支撑。这些信息有助于识别和利用重要人物的身份信息。'
    },
    {
        keywords: ['社会关系'],
        response: '通过大数据技术，可以挖掘目标对象的社会关系，包括社交圈、生活圈等，从而在认知域作战中实现精准的信息投送。了解目标人物的社会关系有助于构建更全面的人物画像，并在信息战中发挥关键作用。'
    },
    {
        keywords: ['兴趣偏好'],
        response: '通过分析目标群体的社交足迹、消费记录、关注话题等数据，可以构建目标的认知画像，并基于这些兴趣偏好定制“认知弹药”，实现认知诱导。'
    },
    {
        keywords: ['人物画像'],
        response: '人物画像的构建涉及收集目标群体的社交足迹、消费记录、关注话题等数据，并运用大数据分析等技术，从政治态度、宗教信仰、文化传统等认知维度进行目标认知画像。'
    },
    {
        keywords: ['信息投送渠道'],
        response: '根据目标对象的社交习惯和特点，充分掌握目标对象的社交圈、生活圈，从线上线下、军用民用等多渠道选择信息投送方式，确保认知信息的送达率。例如，社交媒体平台已成为认知域作战的主战场，不同的社交媒体平台可以用于不同的信息投送目的，如脸书用于确定日程，推特用于协调行动，优兔用于广泛传播。'
    },
    {
        keywords: ['豪格中将'],
        response: '**身份信息**：蒂莫西·豪格中将是美国空军第16航空队的司令，该航空队负责整合并统管电子战、网络战、信息作战、情监侦（ISR）和气象活动。\n**社会关系**：作为第16航空队的司令，他与美国空军空中作战司令部（ACC）司令迈克·霍姆斯上将以及总军士长萨默·莱弗有直接的工作关系。\n**兴趣偏好**：由于缺乏具体信息，无法确定蒂莫西·豪格中将的个人兴趣偏好。\n**人物画像**：蒂莫西·豪格中将作为一位高级军事指挥官，负责领导一个关键的信息战部队，其人物画像可能包括高度的专业能力和领导力，以及在电子战和网络战领域的丰富经验。\n**信息投送渠道**：作为空军网络航空队的司令，他可能通过军事通信网络、情报系统和指挥控制系统来投送信息。'
    },
    {
        keywords: ['罗伊·罗克韦尔'],
        response: '**身份信息**：罗伊·罗克韦尔是美国太空军第六太空联队的指挥官，负责为美国军事卫星网络提供网络安全保障。\n**社会关系**：罗伊·罗克韦尔与美国太空军的其他太空联队有工作联系，计划向其他联队派遣网络中队以保障网络安全。\n**兴趣偏好**：由于缺乏具体信息，无法确定罗伊·罗克韦尔的个人兴趣偏好。\n**人物画像**：罗伊·罗克韦尔作为太空军的指挥官，其人物画像可能包括在太空和网络安全领域的专业知识和领导能力。\n**信息投送渠道**：他可能通过太空军的通信系统和网络来投送信息，确保军事卫星网络的安全和有效通信。'
    },
    {
        keywords: ['朱德'],
        response: '**身份信息**：朱德是中国人民解放军的主要缔造者之一，曾任元帅，毕业于云南陆军讲武堂。\n**社会关系**：朱德在政治、经济领域有卓越见识，与多位中共领导人有深入的合作关系。\n**兴趣偏好**：朱德的代表性军事著作为《论解放区战场》，显示了他对军事战略和战场指挥的深入兴趣。\n**人物画像**：朱德作为一位经验丰富的军事家，其人物画像包括深厚的军事理论基础和实战经验，以及在政治和经济领域的卓越见识。\n**信息投送渠道**：在朱德的时代，信息投送渠道可能包括军事通信、政治宣传和出版物。'
    }
];


let handleEnter = async () =>{
    textLoad.value = true
    loading.value = true
    

    let textareValue = textarea.value
    textarea.value = ''
    //新增内容
    contentArray.value.dialog.push({
        role: 'user',
        content: textareValue
    })

    // 检查输入内容是否包含预定义的关键字
    const predefinedResponse = predefinedResponses.find(response =>
        response.keywords.some(keyword => textareValue.includes(keyword))
    );
    if (predefinedResponse) {
        // 如果输入的内容包含关键字则回复对应的答案
        contentArray.value.dialog.push({
            role: 'assistant',
            content: predefinedResponse.response
        });
        textLoad.value = false;
        loading.value = false;
        // 滚轮滑动
        handleScroll(document.getElementById('scrollContainer'));
        return;
    }else{
         // 如果输入的内容包含关键字则回复对应的答案
         contentArray.value.dialog.push({
            role: 'assistant',
            content: '知识库暂无相关内容！'
        });
        textLoad.value = false;
        loading.value = false;
        // 滚轮滑动
        handleScroll(document.getElementById('scrollContainer'));
        return
    }

    //滚轮滑动
    handleScroll(document.getElementById('scrollContainer'))

    //接口调用
    try {
        let res = await LLMChain({question: textareValue})
        if(res) {
            await typeEffect(JSON.stringify(res.response))
            contentArray.value.dialog.push({
                role: 'assistant',
                content: res.response
            })
        }
    }catch (error) {
        // 捕获并处理错误
        if (error.message === '请求超时') {
            console.log('Error in knowledgeChat:', error);
            // 处理超时情况，例如提示用户
            message.error('请求超时，请稍后再试。');
        } else {
            console.log('Error in knowledgeChat:', error);
            message.error('请求超时，请稍后再试。');
            // 处理其他类型的错误
        }
    }

    loading.value = false
    textLoad.value = false 

    //滚轮滑动
    handleScroll(document.getElementById('scrollContainer'))

}
const delay = ref(50)
const typeEffect = async (text) =>{  //流式输出
    let index = 0
    let typedText = ''

    const interval = setInterval(() => {
    if(index >= text.length) {
        clearInterval(interval)
        return
    }

    typedText += text.charAt(index)
    index++
    
    // 更新数据使视图更新
    contentArray.value.dialog[this.contentArray.dialog.length - 1].content = typedText 
    handleScroll(document.getElementById('scrollContainer'))

    }, delay.value)
}

const handleScroll = (event) => {  //滚轮滑动
    if (event) {
        const { scrollTop, scrollHeight, clientHeight } = event;
        const isBottom = scrollHeight - scrollTop === clientHeight;
        if (!isBottom) {
            // 如果没有到达底部，设置滚动条到底部
            event.scrollTop = scrollHeight - clientHeight;
        }
    }
}

const getFormattedContent = (content) => {
    // console.log([...content].map(char => char.charCodeAt(0))); 
    // 判断是否存在匹配的模式
    const hasNumberInBrackets = /[（(][^）)]*?([0-9]+)[^）)]*?[）)]/.test(content);

    // 替换内容
    if (hasNumberInBrackets) {
        content = content.replace(/[（(][^）)]*?([0-9]+)[^）)]*?[）)]/g, (match, p1) => {
            return `<a href="#" style="color: red;" data-id="${p1}" class="highlighted-number">${match}</a>`;
        });
    }

    content = content.replace(/\\n/g, '<br>');
    content = content.replace(/(\r\n|\n|\r)/g, '<br>');

    return content;
}


</script>

<style >
.LLM-container{
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    color: #fff;
}
.knowledgeLLM{
    position: relative;
    height: 95%;
    overflow-y: auto;
}
.knowledgeLLM .centeredDiv{
    /* height: 100%; */
    text-align: left;
    overflow-y: auto;
    /* height: 41rem; */
}
.knowledgeLLM .centeredDiv::-webkit-scrollbar {
  width: 10px; /* 滚动条宽度 */
}

/* 滚动条轨道 */
.knowledgeLLM .centeredDiv::-webkit-scrollbar-track {
  background: rgba(0,0,0,0);
}

/* 滚动条滑块 */
.knowledgeLLM .centeredDiv::-webkit-scrollbar-thumb {
  background: rgba(178, 186, 187, 0.5);
  border-radius: 1px;
}

/* 滚动条滑块悬停状态 */
.knowledgeLLM .centeredDiv::-webkit-scrollbar-thumb:hover {
  cursor: pointer;
}

.knowledgeLLM .contentImg{
    width: 1.7rem; 
    border-radius: 50%;
    margin-right: 10px;
}
.knowledgeLLM .promptContent{
    /* height: 48rem; */
    display: flex;
    justify-content: center;
    align-items: center;
    flex-direction: column;
}
.knowledgeLLM .img-title{
    display: flex;
    flex-direction: row;
    align-items: center;
}
/* .LLM-container .el-textarea__inner:focus{
  border-color:#23A6A6 !important;
} */
</style>