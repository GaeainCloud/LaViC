// 默认的表格配置
const defaultTableConfig = {
    columns: [
        { title: 'Name', dataIndex: 'name' },
        { title: 'Start Date', dataIndex: 'start_date' },
        { title: 'End Date', dataIndex: 'end_date' },
    ],
    dataFormat: 'json', // 默认数据格式
    paramName: 'data', // 默认参数名
};

// 默认的甘特图配置
const defaultGanttConfig = {
    // 这里放置甘特图默认的配置
};

// 根据用户信息动态配置表格和甘特图
export function configureData(user) {
    // 假设根据用户角色不同进行不同的配置
    if (user.role === 'admin') {
        // 管理员用户的配置
        return {
            tableConfig: {
                columns: [
                    { title: 'Name', dataIndex: 'name' },
                    { title: 'Start Date', dataIndex: 'start_date' },
                    { title: 'End Date', dataIndex: 'end_date' },
                    { title: 'Duration', dataIndex: 'duration' },
                ],
                dataFormat: 'xml', // 数据格式改为 XML
                paramName: 'userData', // 参数名改为 userData
            },
            ganttConfig: {
                // 这里放置管理员用户的甘特图配置
            },
        };
    } else {
        // 普通用户的配置
        return {
            tableConfig: defaultTableConfig,
            ganttConfig: defaultGanttConfig,
        };
    }
}