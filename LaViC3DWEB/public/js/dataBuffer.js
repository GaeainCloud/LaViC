import { dealSensorPosData, dealArrayPosData, dealsinglePosData, dealsingleEventData, dealArrayEventData } from './dataProcessing';

// 队列节点类
class Node {
    constructor(data) {
        this.data = data; // 节点数据
        this.next = null; // 指向下一个节点的指针
        this.prev = null; // 指向前一个节点的指针
    }
}

// 队列类
class Queue {
    constructor() {
        this.head = null; // 队列头部节点
        this.tail = null; // 队列尾部节点
        this.size = 0; // 队列的大小
    }

    // 入队操作：将数据添加到队列尾部
    enqueue(data) {
        const newNode = new Node(data); // 创建新节点
        if (!this.head) {
            // 如果队列为空，新节点即为头部也是尾部
            this.head = newNode;
            this.tail = newNode;
        } else {
            // 如果队列不为空，将新节点添加到队列尾部，并更新尾部指针
            newNode.prev = this.tail;
            this.tail.next = newNode;
            this.tail = newNode;
        }
        this.size++; // 队列大小加一
    }

    // 出队操作：移除并返回队列头部节点的数据
    dequeue() {
        if (!this.head) return null; // 如果队列为空，则返回 null
        const data = this.head.data; // 获取头部节点的数据
        this.head = this.head.next; // 更新头部指针为下一个节点
        if (this.head) {
            // 如果移除节点后队列不为空，则更新下一个节点的前一个节点指针为 null
            this.head.prev = null;
        } else {
            // 如果移除节点后队列为空，则尾部也置为 null
            this.tail = null;
        }
        this.size--; // 队列大小减一
        return data; // 返回移除节点的数据
    }

    // 查看队列头部节点的数据，但不移除
    peek() {
        if (!this.head) return null; // 如果队列为空，则返回 null
        return this.head.data; // 返回头部节点的数据
    }

    // 检查队列是否为空
    isEmpty() {
        return this.size === 0; // 如果队列大小为 0，则为空
    }
}

class DataBuffer {
    constructor(maxSizePerQueue, expiryTime) {
        this.queues = Array.from({ length: 100 }, () => new Queue()); // 创建10个队列
        this.maxSizePerQueue = maxSizePerQueue; // 每个队列的最大尺寸
        this.expiryTime = expiryTime;
        this.timer = setInterval(this.cleanup.bind(this), expiryTime);
    }

    cleanup() {
        const currentTime = Date.now();
        this.queues.forEach(queue => {
            while (!queue.isEmpty()) {
                const data = queue.peek(); // 获取队列头部数据但不删除
                if (data.timestamp < currentTime - this.expiryTime) {
                    // 数据已过期，从队列中删除
                    queue.dequeue();
                } else {
                    // 遇到第一个未过期的数据就退出循环
                    break;
                }
            }
        });
    }

    addData(data) {
        let added = false;
        this.queues.some(queue => {
            if (queue.size < this.maxSizePerQueue) {
                queue.enqueue(data);
                added = true;
                return true; // 终止循环
            }
            return false;
        });
        return added;
    }

    getData() {
        let moveData = {
            type: 0,
            data: null,
        };
        for (const queue of this.queues) {
            const rawData = queue.dequeue(); // 移除并返回队列头部节点的数据
            if (rawData) {
                // 解析数据
                const datatype = rawData.getInt32(8, true);
                switch (datatype) {
                    case 0x07:
                        moveData.type = 1
                        moveData.data = dealSensorPosData(rawData)
                        return moveData;
                        // case 0x08:
                        // moveData.type = 2
                        // moveData.data = dealsinglePosData(rawData)
                        //     return moveData
                        //     break;
                        // case 0x0b:
                        // moveData.type = 3
                        // moveData.data = dealsingleEventData(rawData)
                        //     return moveData
                        //     break;
                    case 0x0d:
                        moveData.type = 4
                        moveData.data = dealArrayPosData(rawData)
                        return moveData;
                        // case 0x10:
                        // moveData.type = 5
                        // moveData.data = dealArrayEventData(rawData)
                        //     return moveData
                        //     break;
                    default:
                        return null; // 对于其他类型的数据，可以返回 null 或者其他你认为合适的默认值
                }
            }
        }
        return null; // 如果没有找到符合条件的数据，返回 null
    }

    clearData() {
        // 清空所有队列
        this.queues.forEach(queue => {
            while (!queue.isEmpty()) {
                queue.dequeue();
            }
        });
    }
}

export default DataBuffer;