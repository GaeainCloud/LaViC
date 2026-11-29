// websocket实例
let wsObj = null;
// ws连接地址
let wsUrl = null;
// let userId = null;
// 是否执行重连 true/不执行 ； false/执行
let lockReconnect = false;
// 重连定时器
let wsCreateHandler = null;
// 连接成功，执行回调函数
let messageCallback = null;
// 连接失败，执行回调函数
let errorCallback = null;
// 发送给后台的数据
let sendDatas = {};
let wsToken = null;
let wsProtocols = null;
let wsPreferProtocols = true;
let wsActiveProtocols = null;
let wsProtocolMode = 'pair';
let reconnectAttempts = 0;
const maxReconnectAttempts = 10;

const disposeSocket = () => {
    const socket = wsObj;
    wsObj = null;
    if (!socket) return;
    socket.onopen = null;
    socket.onmessage = null;
    socket.onerror = null;
    socket.onclose = null;
    try {
        if (socket.readyState === socket.CONNECTING || socket.readyState === socket.OPEN) {
            socket.close(1000, 'replace connection');
        }
    } catch {
    }
};

const resolveWsToken = (agentData) => {
    let token = null;
    try {
        token = sessionStorage.getItem('token');
    } catch {
        token = null;
    }
    if (token) {
        return token;
    }
    if (agentData && typeof agentData === 'object') {
        const auth = agentData.Authorization ?? agentData.authorization;
        if (typeof auth === 'string' && auth.trim()) {
            const v = auth.trim();
            if (v.startsWith('admin-Token=')) return v.slice('admin-Token='.length);
            return v;
        }
        const rawToken = agentData.token ?? agentData.Token;
        if (typeof rawToken === 'string' && rawToken.trim()) {
            return rawToken.trim();
        }
    }
    return null;
};

const buildWsProtocols = () => {
    if (!wsToken || !wsPreferProtocols) {
        wsProtocols = null;
        return;
    }
    wsProtocols = wsProtocolMode === 'tokenOnly' ? [wsToken] : ['admin-token', wsToken];
};

const createSocket = (url, protocols = null) => {
    const socket = protocols && protocols.length > 0
        ? new WebSocket(url, protocols)
        : new WebSocket(url);
    // 位置流本身就是二进制；直接使用 ArrayBuffer，避免每包 Blob + FileReader。
    socket.binaryType = 'arraybuffer';
    return socket;
};


/**
 * 发起websocket请求函数
 * @param {string} url ws连接地址
 * @param {Object} agentData 传给后台的参数
 * @param {function} successCallback 接收到ws数据，对数据进行处理的回调函数
 * @param {function} errCallback ws连接错误的回调函数
 */
export const connectWebsocket = (url, agentData, successCallback, errCallback) => {
    lockReconnect = false;
    reconnectAttempts = 0;
    wsPreferProtocols = true;
    wsProtocolMode = 'pair';
    wsCreateHandler && clearTimeout(wsCreateHandler);
    heartCheck.stop();
    disposeSocket();
    wsUrl = url;
    messageCallback = successCallback;
    errorCallback = errCallback;
    wsToken = resolveWsToken(agentData);
    sendDatas = agentData && typeof agentData === 'object' ? { ...agentData } : {};
    
    // 如果是回放连接，清除 Authorization 等认证信息，避免在 Body 中发送
    if (typeof url === 'string' && url.includes('/review/')) {
        delete sendDatas.Authorization;
        delete sendDatas.authorization;
        delete sendDatas.token;
        delete sendDatas.Token;
    }
    
    buildWsProtocols();
    createWebSoket();
}

// 手动关闭websocket （这里手动关闭会执行onclose事件）
export const closeWebsocket = () => {
    if (wsObj) {
        writeToScreen('手动关闭websocket');
        lockReconnect = true;
        wsCreateHandler && clearTimeout(wsCreateHandler);
        heartCheck.stop();
        disposeSocket();
    }
}

// 创建ws函数
const createWebSoket = () => {
    if (typeof(WebSocket) === 'undefined') {
        writeToScreen("您的浏览器不支持WebSocket，无法获取数据");
        return false
    }
    // const host = window.location.host;
    // userId = GetQueryString("userId");
    // wsUrl = "ws://" + host + "/websoket" + userId;

    try {
        if (wsProtocols && wsProtocols.length > 0) {
            wsActiveProtocols = wsProtocols;
            wsObj = createSocket(wsUrl, wsProtocols);
        } else {
            wsActiveProtocols = null;
            wsObj = createSocket(wsUrl);
        }
        initWsEventHandle();
    } catch (e) {
        if (wsProtocols && wsProtocols.length > 0) {
            if (wsProtocolMode === 'pair') {
                wsProtocolMode = 'tokenOnly';
                buildWsProtocols();
                try {
                    wsActiveProtocols = wsProtocols;
                    wsObj = createSocket(wsUrl, wsProtocols);
                    initWsEventHandle();
                    return;
                } catch {
                }
            }
            wsPreferProtocols = false;
            buildWsProtocols();
            try {
                wsActiveProtocols = null;
                wsObj = createSocket(wsUrl);
                initWsEventHandle();
                return;
            } catch {
            }
        }
        writeToScreen("连接异常，开始重连");
        if (typeof errorCallback === 'function') {
            errorCallback(e);
        }
        reconnect();
    }
}

const initWsEventHandle = () => {
    try {
        // 连接成功
        wsObj.onopen = (event) => {
            onWsOpen(event);
            heartCheck.start();
        }

        // 监听服务器端返回的信息
        wsObj.onmessage = (event) => {
            onWsMessage(event);
            heartCheck.start();
        }

        wsObj.onclose = (event) => {
            writeToScreen('onclose执行关闭事件');
            onWsClose(event);
        }

        wsObj.onerror = (event) => {
            writeToScreen('onerror执行error事件，开始重连');
            onWsError(event);
            reconnect();
        }
    } catch (err) {
        writeToScreen('绑定事件没有成功，开始重连');
        if (typeof errorCallback === 'function') {
            errorCallback(err);
        }
        reconnect();
    }
}

const onWsOpen = (event) => {
    writeToScreen('CONNECT');
    reconnectAttempts = 0;
    if (!wsActiveProtocols) {
        wsPreferProtocols = false;
        buildWsProtocols();
    }
    // // 客户端与服务器端通信
    // wsObj.send('我发送消息给服务端');
    // 添加状态判断，当为OPEN时，发送消息
    if (wsObj.readyState === wsObj.OPEN) { // wsObj.OPEN = 1 
        
        // console.log(store.getters.getheartBeat,'心跳')
            // 发给后端的数据需要字符串化
        wsObj.send(JSON.stringify(sendDatas));
    }
    if (wsObj.readyState === wsObj.CLOSED) { // wsObj.CLOSED = 3 
        writeToScreen('wsObj.readyState=3, ws连接异常，开始重连');
        // if(!window.isDebugger){
        //     store.commit('SET_heartBeat', 'CLOSED');
        // }
        reconnect();
        if (typeof errorCallback === 'function') {
            errorCallback(event);
        }
    }
}
const onWsMessage = (event) => {
    const jsonStr = event.data;
    // writeToScreen('onWsMessage接收到服务器的数据: ', jsonStr);
    if (typeof messageCallback === 'function') {
        messageCallback(jsonStr);
    }
}
const onWsClose = (event) => {
    writeToScreen('DISCONNECT');
    heartCheck.stop();
    // e.code === 1000  表示正常关闭。 无论为何目的而创建, 该链接都已成功完成任务。
    // e.code !== 1000  表示非正常关闭。
    console.log('onclose event: ', event)
    if (event && event.code !== 1000) {
        writeToScreen('非正常关闭');
        if (typeof errorCallback === 'function') {
            errorCallback(event);
        }
        if ((event.code === 1002 || event.code === 1006) && wsPreferProtocols && wsActiveProtocols) {
            if (wsProtocolMode === 'pair') {
                wsProtocolMode = 'tokenOnly';
                buildWsProtocols();
            } else {
                wsPreferProtocols = false;
                buildWsProtocols();
            }
        }
        // 如果不是手动关闭，这里的重连会执行；如果调用了手动关闭函数，这里重连不会执行
        reconnect();
    }
}
const onWsError = (event) => {
    heartCheck.stop();
    writeToScreen('onWsError: ', event.data);
    if (typeof errorCallback === 'function') {
        errorCallback(event);
    }
}

const writeToScreen = (massage) => {
    console.log(massage);
}

// 重连函数
const reconnect = () => {
    if (lockReconnect) {
        return;
    }
    if (reconnectAttempts >= maxReconnectAttempts) {
        lockReconnect = true;
        wsCreateHandler && clearTimeout(wsCreateHandler);
        heartCheck.stop();
        writeToScreen('重连次数已达上限，停止重连');
        if (typeof errorCallback === 'function') {
            errorCallback(new Error('WebSocket重连次数已达上限'));
        }
        return;
    }
    reconnectAttempts += 1;
    const delayMs = Math.min(30000, 3000 * reconnectAttempts);
    writeToScreen(`${Math.round(delayMs / 1000)}秒后重连`);
    lockReconnect = true;
    // 没连接上会一直重连，设置延迟避免请求过多
    wsCreateHandler && clearTimeout(wsCreateHandler);
    wsCreateHandler = setTimeout(() => {
        writeToScreen('重连...' + wsUrl);
        // A websocket can remain TCP-open while the application stream is
        // silent. Replace it explicitly so heartbeat recovery never leaves a
        // second frontend session subscribed to the same runtime stream.
        disposeSocket();
        createWebSoket();
        lockReconnect = false;
        writeToScreen('重连完成');
    }, delayMs);
}

// 心跳检查（看看websocket是否还在正常连接中）
let heartCheck = {
    timeout: 15000,
    timeoutObj: null,
    serverTimeoutObj: null,
    // 重启
    reset () {
        clearTimeout(this.timeoutObj);
        clearTimeout(this.serverTimeoutObj);
        this.start();
    },
    // 停止
    stop () {
        clearTimeout(this.timeoutObj);
        clearTimeout(this.serverTimeoutObj);
    },
    // 开启定时器
    start () {
        this.timeoutObj && clearTimeout(this.timeoutObj);
        this.serverTimeoutObj && clearTimeout(this.serverTimeoutObj);
        // 15s之内如果没有收到后台的消息，则认为是连接断开了，需要重连
        this.timeoutObj = setTimeout(() => {
            writeToScreen("心跳检查，发送ping到后台");
            try {
                const datas = { ping: true };
                wsObj.send(JSON.stringify(datas));
            } catch (err) {
                writeToScreen(`发送ping异常: ${String(err ?? '')}`);
            }
            console.log("内嵌定时器this.serverTimeoutObj: ", this.serverTimeoutObj)
                // 内嵌定时器
            this.serverTimeoutObj = setTimeout(() => {
                writeToScreen("没有收到后台的数据，重新连接");
                reconnect();
            }, this.timeout)
        }, this.timeout)
    }
}
