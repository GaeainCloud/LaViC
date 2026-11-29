<template>
    <a-tooltip>
        <template #title>{{ clockDateValue }}</template>
        <div  style="position: absolute; top: 1px; left: 0px;">
            <canvas ref="canvas" width="30" height="30" style="width: 30px;"></canvas>
        </div>
    </a-tooltip>
    
</template>

<script setup>
import { ref,onMounted,toRefs,defineProps } from "vue" 
const canvas = ref(null)
const emit = defineEmits(['clockDate'])


const props = defineProps({
    timeInt: {
        type: String
    }
})

const timeInt = toRefs(props).timeInt
let clockDateValue = ref('')
onMounted(()=>{
    update()
})

// const draw = () =>{
// Ensure canvas is initialized before calling getContext('2d')
    function drawPanel () {
     ctx = canvas.value.getContext('2d');
    // ======
        ctx.translate(15, 15);
        // ctx.translate(x, y);
        ctx.beginPath();
        ctx.arc(0, 0, 10, 0, 2 * Math.PI);
        ctx.fillStyle = "rgba(0,0,0,0)";
        ctx.fill();
    }

    function hourNum () {
        ctx.beginPath();
        ctx.arc(0, 0, 10, 0, 2 * Math.PI);
        ctx.lineWidth = 1;
        ctx.strokeStyle = 'white';
        ctx.stroke();
    }

    function centerDot () {
    ctx.beginPath();
    ctx.arc(0, 0, 2, 0, 2 * Math.PI);
    ctx.fill();
    ctx.beginPath();
    ctx.fillStyle = "white";
    ctx.arc(0, 0, 1, 0, 2 * Math.PI);
    ctx.fill();
    }
    //时针
    function hourHand (hours, minutes) {
        var hourAngle = ((2 * Math.PI) / 12) * hours - Math.PI / 2; // 减去π/2来调整起始位置
        var minuteAngle = ((2 * Math.PI) / 60) * minutes; // 分钟对时针位置的影响
        var radius = 10; // 时针长度
        ctx.save();
        ctx.lineWidth = 1.5;
        ctx.lineCap = "round";
        ctx.strokeStyle = "white";
        ctx.rotate(hourAngle + minuteAngle); // 考虑分钟对时针的影响
        ctx.moveTo(0, 0);
        ctx.lineTo(0, -radius);
        ctx.stroke();
        ctx.restore();
    }
    //分针
    function minuteHand (minutes) {
        2 * Math.PI;
        var radius = ((2 * Math.PI) / 60) * minutes;
        ctx.save();
        ctx.beginPath();
        ctx.lineWidth = 1;
        ctx.lineCap = "round";
        ctx.strokeStyle = "white";
        ctx.rotate(radius);
        ctx.moveTo(0, 0);
        ctx.lineTo(0, 7);

        ctx.stroke();
        ctx.restore();
    }
    //秒针
    function secondHand (seconds) {
        var radius = ((2 * Math.PI) / 60) * seconds;
        ctx.save();
        ctx.beginPath();
        ctx.lineWidth = 0.5;
        ctx.lineCap = "round";
        ctx.strokeStyle = "white";
        ctx.rotate(radius);
        ctx.moveTo(0, 0);
        ctx.lineTo(0, -10);
        ctx.stroke();
        ctx.restore();
    }
// }


let ctx
const  update = () => {
    ctx = canvas.value.getContext('2d')
    const date = new Date(Number(timeInt.value));
    // 获取年、月、日、时、分、秒
    const year = date.getFullYear();
    const month = (date.getMonth() + 1).toString().padStart(2, '0'); // 月份从0开始计数
    const day = date.getDate().toString().padStart(2, '0');
    const hours = date.getHours().toString().padStart(2, '0');
    const minutes = date.getMinutes().toString().padStart(2, '0');
    const seconds = date.getSeconds().toString().padStart(2, '0');
    ctx.clearRect(0, 0, canvas.value.width, canvas.value.height) // 清空画布W
    ctx.save()
    drawPanel()
    hourNum()
    secondHand(seconds)
    minuteHand(minutes)
    hourHand(hours, minutes)
    centerDot()
    ctx.restore()
    clockDateValue.value = year +'-' + month + '-' + day + ' ' + hours+':'+minutes+':'+seconds
    // console.log(time)
    // emit('clockDate', dateString)
    requestAnimationFrame(update) // 请求再次执行更新
    // setInterval(() => {
    //     update()
    // },1000)
}

</script>

<style scoped>

</style>