#agent 信息 相关函数
##位置信息
###absolute_hgt
####作用：获取当前 agent 的高度
####参数:
* dbg

```
var dbg:=0;
var hgt:=absolute_hgt(dbg);
```

- - -
###relative_hgt
####作用：获取当前 agent 的高度
####参数:
* dbg

```
var dbg:=0;
var hgt:=relative_hgt(dbg);

```
###latitude
####作用：获取当前 agent 的纬度
####参数:
* dbg

```
var dbg:=0;
var lat:=latitude(dbg);
```

- - -
###longitude
####作用：获取当前 agent 的经度
####参数:
* dbg

```
var dbg:=0;
var lon:=longitude(dbg);
```

- - -
###get_agent_latitude
####作用：获取指定 agent 的纬度
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* dbg

```
var dbg:=0;
var agentidstr:='1234567879';
var lat:=get_agent_latitude(agentidstr, dbg);

```

- - -
###get_agent_longitude
####作用：获取指定 agent 的经度
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* dbg

```
var dbg:=0;
var agentidstr:='1234567879';
var lon:=get_agent_longitude(agentidstr, dbg);

```

- - -
###get_agent_relative_hgt
####作用：获取指定 agent 的高度
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* dbg

```
var dbg:=0;
var agentidstr:='1234567879';
var hgt:=get_agent_relative_hgt(agentidstr, dbg);

```

- - -

###get_agent_runtime_d
####作用：获取指定 agent 的运行距离
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* dbg

```
var dbg:=0;
var agentidstr:='1234567879';
var runtime_dis:=get_agent_runtime_d(agentidstr, dbg);

```

- - -
###get_agent_runtime_t
####作用：获取指定 agent 的运行时间
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* dbg

```
var dbg:=0;
var agentidstr:='1234567879';
var runtime_dis:=get_agent_runtime_t(agentidstr, dbg);

```

- - -
###get_agent_speed
####作用：获取指定 agent 的运行速度
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* dbg

```
var dbg:=0;
var agentidstr:='1234567879';
var runtime_dis:=get_agent_speed(agentidstr, dbg);

```

- - -
###get_agent_speed_last_nonzero
####作用：获取指定 agent 的运行速度【非0】
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* dbg

```
var dbg:=0;
var agentidstr:='1234567879';
var runtime_dis:=get_agent_speed_last_nonzero(agentidstr, dbg);

```

- - -

###speed
####作用：获取当前 agent 的速度
####参数:
* dbg

```
var dbg:=0;
var speed_:=speed(dbg);
```

- - -
###set_speed
####作用：设置当前 agent 的速度
####参数:
* speed 设置速度
* dbg

```
var dbg := 0;
var speed:=10.0;
set_speed(speed,dbg);

```

- - -
###set_agent_speed
####作用：依据感知事件类型及感知域与当前agent的状态 按指定条件设置当前 agent 的速度
####参数:
* aid 感知域所属agent的instance id
* a_sensing_id 感知域id
* speed 设置速度
* bEventType 当前agent与感知域发生的感知检测事件类型 `1 【新增，在之前agent 未与感知域 生成感知事件的状态下，设置指定的速度，并记录实体与感知域的感知状态】/ 2 【移除，清理记录的实体与感知域的感知状态,将速度恢复至之前的非零速度状态】/ 3【未存在实体与感知域的感知状态的清空下，设置指定的速度】`
* dbg

```
var dbg := 0;
var aid:=fbb_aid;
var a_sensingid:=fbb_a_sensingid;
var speed:=0.0;
var event_type:=fbb_event_type;
set_agent_speed(aid,a_sensingid,speed,event_type,dbg);

```

- - -

###set_delay_trigger_agent_action
####作用：延时执行指定 agent 的动作函数
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* actionname 动作关键字
* delay_time_ms 延时执行毫秒
* dbg


```
var dbg:=0;
var agentidstr:='';
var actionname:='LifeSpanInvalidStopStepClearRes';
var delay_time_ms:=5000;
set_delay_trigger_agent_action('',actionname,delay_time_ms,dbg);
```

- - -
###set_delay_trigger_agent_speed
####作用：依据感知事件类型及感知域与当前agent的状态 按指定条件设置当前 agent 的速度
####参数:
* aid 感知域所属agent的instance id
* a_sensing_id 感知域id
* delay_time_ms 延时执行毫秒
* speed 设置速度
* bEventType 当前agent与感知域发生的感知检测事件类型 `1 【新增，在之前agent 未与感知域 生成感知事件的状态下，设置指定的速度，并记录实体与感知域的感知状态】/ 2 【移除，清理记录的实体与感知域的感知状态,将速度恢复至之前的非零速度状态】/ 3【未存在实体与感知域的感知状态的清空下，设置指定的速度】`
* dbg

```
var dbg := 0;
var aid:=fbb_aid;
var a_sensingid:=fbb_a_sensingid;
var delay_time_ms:=150.0;
var speed:=10.0;
var event_type:=fbb_event_type;
set_delay_trigger_agent_speed(aid,a_sensingid,delay_time_ms,speed,event_type,dbg);

```

- - -
###action
####作用：执行当前agent 的指定动作
###参数:
* axnkeyword
* dbg

```
var dbg:=0;
var axnkeyword:='Launch';
action(axnkeyword,dbg);
```

- - -
##agent挂载关系函数
###agent_attach
####作用:设置指定agent与当前 agent 的建立挂载关系 【子【指定】 建立挂载 父【当前】】
####参数:
* child_agentidstr 作为子挂载对象需要被挂载到当前agent下的 instance id
* err 错误码，非0 存在指定错误
* dbg

```
var dbg:=0;
var err:=0;
var child_agentidstr:='1234567879';
agent_attach(child_agentidstr, err, dbg);

```

- - -
###agent_attach2
####作用：设置指定agent与当前 agent 的建立挂载关系 【父【指定】 建立挂载 子【当前】】
####参数:
* child_agentidstr 最为父挂载对象需要将当前agent挂载的 instance id
* err 错误码，非0 存在指定错误
* dbg

```
var dbg:=0;
var err:=0;
var child_agentidstr:='1234567879';
agent_attach2(child_agentidstr, err, dbg);

```

- - -
###agent_detach
####作用：设置指定agent与当前 agent 的断开挂载关系 【子【指定】 断开挂载 父【当前】】
####参数:
* agentidstr 需要断开与当前agent挂载的 instance id
* child_dyn_keyword 被断开挂载的agent 的断开后 使用的动力学
* child_wpk_keyword 被断开挂载的agent 的断开后 使用的路径点
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='1234567879';
var child_dyn_keyword:='动力学关键字';
var child_wpk_keyword:='路径点关键字';
agent_detach(agentidstr, child_dyn_keyword, child_wpk_keyword, err, dbg);

```

- - -
###agent_detach2
####作用：设置当前 agent 与 其父挂载 agent 的断开挂载关系 【父 断开挂载 子【当前】】
####参数:
* child_dyn_keyword 被断开挂载的agent 的断开后 使用的动力学
* child_dyn_keyword 被断开挂载的agent 的断开后 使用的路径点
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var child_dyn_keyword:='动力学关键字';
var child_wpk_keyword:='路径点关键字';
agent_detach2(agentidstr, child_dyn_keyword, child_dyn_keyword, err, dbg);


```

- - -
###agent_speak
####作用：打印agent相关信息
####参数: 
* dbg

```
var dbg:=0;

```

- - -
##agent报文传输函数
###commstack_send
####作用：当前agent传输指定信息的报文到目标agent
####参数:
* agentTgtIdStr 报文接收agent 的instance id
* commStackUsage 报文主题
* engineKeyedName 报文解析协议
* frameHexTxt 报文内容
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentTgtIdStr:='123456789';
var cmmstkUsage := 'General';
var engineKeyedName := 'FRAME_red_general_protocol__R1IDL';
var frameHexTxt := 'fe3e1900000100000000000000000000000000000000000912';
commstack_send(handleagentid,cmmstkUsage,engineKeyedName,frameHexTxt,error,dbg);
```

- - -

###comm_send
####作用：获取当前 agent 的高度
####参数:
* agentRcvId 报文接收agent 的instance id
* topic 报文主题 * 取值 `waypoints / variables / dynamics / actions `*
* subtopic 报文子主题 *变量名*
* paramsgt 参数 * 参数类型` double / string / double[4] 位置信息【POSITION x / y / z /simtimestamp】 / double[5] 位置信息【LOCATION lon / lat / hgt /ref /simtimestamp】 `*
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentTgtIdStr:='123456789';
var topic := 'variables';
var subtopic := 'targetlocation';
var vrtlocation[5] := {0.0, 0.0, 0.0, 0.0, 0.0};
var paramsgt := vrtlocation;
comm_send(agentTgtIdStr, 'variables', 'targetlocation', vrtlocation, err, dbg)
```

- - -
###comm_upsert_contact
####作用：指定agent与当前 agent 的建立通信关系
####参数:
* agentIdStr 指定agent的instance id
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0
var err:=0;
var agentIdStr:='123456789';
comm_upsert_contact(agentIdStr, err, dbg);",

```

- - -
###dyn_feat
####作用：
####参数:
* dbg

```
var dbg:=0;

```

- - -
###dyn_progress
####作用：获取指定 agent 的动力学运行进度
####参数:
* agentIdStr * 为空为当前实体，不为空为指定 agent的 instance id*
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentIdStr:='';
var prgrss := dyn_progress('', error, dbg);
```

- - -
###dyn_shift
####作用：设置指定 agent 的动力学运行切换
####参数:
* dyn_keyword 切换 使用的动力学
* wpsmode 动力学切换模式 `0【shift wpk directly】 / 1【shift wpk with prepare_mode】 / 2【shift with tangent wps】 / 3 【shift with target wps】`
* wpk_keyword 切换 使用的路径点
* err 错误码，* 非0 存在指定错误*
* dbg
```
var dbg:=0;
var err:=0;
var dyn_keyword:='MissionDynamicsDefault';
var wpsmode:=1;
var wpk_keyword:='ParkingWay';
dyn_shift(dyn_keyword, wpsmode, wpsmode, err, dbg);
```

- - -
###end
####作用：
####参数:
* dbg

```
var dbg:=0;

```

- - -
###exit_navigation
####作用：切换动力学退出 制导动力学
####参数:
* dbg

```
var dbg:=0;
exit_navigation(dbg);
```

- - -
##foo
 ###作用：
###参数:
* dbg

```
var dbg:=0;

```

- - -

###var_get_number
####作用：获取当前 agent 的指定变量值 [返回值 double 类型]
####参数:
* varname 参数名
* dbg

```
var dbg:=0;
var varname:='runningtype';
var runningtype := var_get_number(varname,dbg);

```

- - -
##var_set_number
####作用：设置当前 agent 的指定变量值 [返回值 double 类型]
####参数:
* varname 参数名
* var_val 设置值
* dbg

```
var dbg:=0;
var varname:='runningtype';
var var_val:='5.6';
var runningtype := var_set_number(varname,var_val,dbg);

```

- - -

###get_agent_var_d
####作用：获取当前 agent 的指定变量值 [返回值 double 类型]
####参数:
* varname 参数名
* dbg

```
var dbg:=0;
var varname:='runningtype';
var runningtype := get_agent_var_d(varname,dbg);

```

- - -
###get_agent_var_number
####作用：获取指定 agent 的指定变量值 [返回值 double 类型]
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='123456789';
var varname:='runningtype';
var runningtype := get_agent_var_number(agentidstr,varname,err,dbg);

```

- - -
###get_agent_var_string
####作用：获取指定 agent 的指定变量值 [返回值 string 类型]
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='123456789';
var varname:='runningtype';
var runningtype := get_agent_var_string(agentidstr,varname,err,dbg);

```

- - -
###get_agent_var_strings_element
####作用：获取指定 agent 的指定数组变量的指定索引数据变量值 [返回值 string 类型]
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名
* index 数组索引
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='123456789';
var varname:='targetids';
var index := 0;
var targetid := get_agent_var_strings_element(agentidstr,varname,index,err,dbg);

```

- - -
###get_agent_var_strings_length
####作用：获取指定 agent 的指定数组变量的长度
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='123456789';
var varname:='targetids';
var targetid := get_agent_var_strings_length(agentidstr,varname,err,dbg);

```

- - -
##get_stopping_vicinity_dist
 ###作用：
###参数:
* dbg

```
var dbg:=0;

```

- - -
###get_target_mean_location
####作用：获取当前 agent 的指定目标的平均位置
####参数:
* targetid 指定目标的序号
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var targetid:='123456789';
var vrtlocation[5] := {0.0, 0.0, 0.0, 0.0, 0.0};
get_target_mean_location(targetid,vrtlocation, err,dbg);
```

- - -
###get_target_modsig
####作用：
####参数:
* dbg

```
var dbg:=0;

```

- - -
###get_target_modsigs_size
####作用：
####参数:
* dbg

```
var dbg:=0;

```

- - -
###ib_register_aab
####作用：
####参数:
* dbg

```
var dbg:=0;

```

- - -

###is_missionable
####作用：获取当前 agent 的的任务状态
####参数:
* dbg

```
var dbg:=0;
var missionable:=is_missionable(dbg);
```

- - -
###is_navigating
####作用：获取当前 agent 的的导航状态
####参数: 
* dbg

```
var dbg:=0;
var navigating:=is_navigating(dbg);

```

- - -
###is_target_known
####作用：
####参数:
* dbg

```
var dbg:=0;

```

- - -
###navigate
####作用：设置当前 agent 的引导制动数据
####参数:
* dt 仿真步长
* tatlon 目标经度
* tgtlat 目标纬度
* tgthgt 目标高度
* tgtref 目标高度类型
* tgtsimtimestamp 目标仿真时间戳
* dbg

```
var dbg:=0;
var dt:=0.05;
var tatlon:=119.05;
var tgtlat:=24.05;
var tgthgt:=0.05;
var tgtref:=1;
var tgtsimtimestamp:=20;
navigate(dt,tatlon,tgtlat,tgthgt,tgtref,tgtsimtimestamp,dbg);
```

- - -
###plot_reset
####作用：
####参数: 
* dbg

```
var dbg:=0;

```

- - -
###plot_show
####作用：
####参数:
* dbg

```
var dbg:=0;

```

- - -
###poi_get_space_occupy_agent
####作用：获取占用指定 兴趣点 的instance id
####参数:
* poikwd 兴趣点关键字
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var poikwd:='W01';
var occupyagentid := poi_get_space_occupy_agent(poikwd,err,dbg);

```

- - -
###poi_is_matching_keyword
####作用：获取poi兴趣点是否匹配
####参数:
* poikey 兴趣点标签
* poikwd 兴趣点关键字
* dbg

```
var dbg := 0;
var err := 0;
var poikey:=fbb_poi_key;
var poikwd:='02L';
var isMatch := poi_is_matching_keyword(poikey, '02L',dbg);

```

- - -
###poi_remove_space_occupy_agent
####作用：移除占用指定 兴趣点 的instance id
####参数:
* poikwd 兴趣点关键字
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var poikwd:='W01';
var agentidstr:='123456789';
poi_remove_space_occupy_agent(poikwd, agentidstr,err,dbg);

```

- - -
###poi_set_space_occupy_agent
####作用：设置占用指定 兴趣点 的instance id
####参数:
* poikwd 兴趣点关键字
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var poikwd:='W01';
var agentidstr:='123456789';
poi_set_space_occupy_agent(poikwd, agentidstr,err,dbg);

```

- - -
###poi_var_get_number
####作用：获取指定 兴趣点 的变量 [返回类型 double ]
####参数:
* poikwd 兴趣点关键字
* varname 变量名
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var poikwd:='01';
var varname:='tkflnd';
var poi_var:=poi_var_get_number(poikwd, varname,err,dbg);

```

- - -
###poi_var_get_number_by_location
####作用：获取指定 兴趣点 的变量 [返回类型 double ]
####参数:
* poikwd 兴趣点关键字
* varname 变量名
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var poikwd:='01';
var varname:='tkflnd';
var vrtlocation[5] := {0.0, 0.0, 0.0, 0.0, 0.0};
var poi_var:=poi_var_get_number_by_location(poikwd, varname,vrtlocation,err,dbg);

```

- - -
###poi_var_set_number
####作用：设置指定 兴趣点 的变量 [返回类型 double ]
####参数:
* poikwd 兴趣点关键字
* varname 变量名
* var_val 设置值
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var poikwd:='01';
var varname:='tkflnd';
var var_val:=5.0;
poi_var_set_number(poikwd, varname,var_val,err,dbg);

```

- - -
###protoc_get_param_bytes
####作用：报文反序列化
####参数:
* dbg

```
var dbg:=0;

```

- - -
###protoc_get_param_double
####作用：报文反序列化
####参数:
* dbg

```
var dbg:=0;

```

- - -
###protoc_get_param_int
####作用：报文反序列化
####参数:
* dbg

```
var dbg:=0;

```

- - -
###protoc_get_param_str
####作用：报文反序列化
####参数:
* dbg

```
var dbg:=0;

```

- - -
###protoc_set_param_bytes
####作用：报文序列化
####参数:
* dbg

```
var dbg:=0;

```

- - -
###protoc_set_param_double
####作用：报文序列化
####参数:
* dbg

```
var dbg:=0;

```

- - -
###protoc_set_param_int
####作用：报文序列化
####参数:
* frameHexTxt 序列化后存储字符串
* engineKeyedName 序列化报文协议
* params 序列化参数映射
* dvalues 序列化变量

* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var engineKeyedName := 'FRAME_red_general_protocol__R1IDL';
var vrtlocation[5] := {0.0, 0.0, 0.0, 0.0, 0.0};
var frameHexTxt := 'fe3e1900000100000000000000000000000000000000000912';
var params:='PARAM_lon:PARAM_lat:PARAM_hgt:PARAM_ref:PARAM_time';
var dvalues[5] := {0.0, 0.0, 0.0, 0.0,0.0};
dvalues[0] := vrtlocation[0]*10000000;
dvalues[1] := vrtlocation[1]*10000000;
dvalues[2] := vrtlocation[2]*1000;
dvalues[3] := vrtlocation[3];
dvalues[4] := vrtlocation[4];
protoc_set_param_int(frameHexTxt, engineKeyedName, params, dvalues, err, dbg);

```

- - -
###protoc_set_param_str
####作用：报文序列化
####参数:
* dbg

```
var dbg:=0;

```

- - -


- - -
###schedule_is_resource_assigned
####作用：获取当前 agent 的rschdlr_kwd 是否分配指定agent的状态
####参数:
* rschdlr_kwd  rschdlr关键字
* agentId 指定agent的instance id
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var rschdlr_kwd:='xxx';
var agentId:='123456789';
var status:= schedule_is_resource_assigned(rschdlr_kwd, agentId,err,dbg);
```

- - -
###schedule_recycle_resource
####作用：移除当前 agent 的rschdlr_kwd 是否分配指定agent的状态
####参数:
* rschdlr_kwd  rschdlr关键字
* agentId 指定agent的instance id
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var rschdlr_kwd:='xxx';
var agentId:='123456789';
schedule_recycle_resource(rschdlr_kwd, agentId,err,dbg);
```

- - -
##schedule_take_resource
####作用：设置当前 agent 的rschdlr_kwd 是否分配指定agent的状态
####参数:
* rschdlr_kwd  rschdlr关键字
* agentId 指定agent的instance id
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var rschdlr_kwd:='xxx';
var agentId:='123456789';
schedule_take_resource(rschdlr_kwd, agentId,err,dbg);
```

- - -
###set_agent_lifespan
####作用：设置指定 agent 的生命周期
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* lifestatus 状态 ` AGENT_LIFESPAN_STATUS_VALID 【无效】/ AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP 【停止step】 /AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES 【停止step并清理资源】`
* dbg

```
var dbg := 0;
var agentidstr:='123456789'
var lifestatus:= AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES;
set_agent_lifespan(agentidstr,lifestatus,dbg);

```

- - -

###set_agent_var_d
####作用：设置当前 agent 的指定变量值 [double 类型]
####参数:
* varname 参数名
* var_val 设置值
* dbg

```
var dbg:=0;
var varname:='runningtype';
var var_val:=5.0;
set_agent_var_d(varname,var_val,dbg);

```

- - -
###set_agent_var_number
####作用：设置指定 agent 的指定变量值 [double 类型]
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名
* var_val 设置值
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='123456789';
var varname:='runningtype';
var var_val:=5.0;
var runningtype := set_agent_var_number(agentidstr,varname,var_val,err,dbg);

```

- - -
##set_agent_var_string
####作用：设置指定 agent 的指定变量值 [返回值 string 类型]
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名
* var_val 设置值
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='123456789';
var varname:='runningtype';
var var_val:='111';
set_agent_var_string(agentidstr,varname,var_val,err,dbg);

```

- - -
##特定函数
###set_agent_var_strings_by_graphroute_neighbors_ids
####作用：设置指定 agent 的临近节点的数据
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名 【neighbors】
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='';
set_agent_var_strings_by_graphroute_neighbors_ids(agentidstr,varname,err,dbg);

```

- - -

###set_agent_var_strings_by_handling_agent_ids
####作用：设置指定 agent 的跟踪列表指定元素
####参数:
* filterparam
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名 【handleagentids】
* targetid 指定元素id
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var filterparam:='agentid_iffcode';
var agentidstr:='';
var varname:='handleagentids';
var targetid:='123456789';
set_agent_var_strings_by_handling_agent_ids(filterparam,agentidstr,varname,targetid,err,dbg);
```

- - -
###set_agent_var_strings_by_target_ids
####作用：设置指定 agent 的临近节点的数据
####参数:
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名 【targetids】
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var agentidstr:='';
set_agent_var_strings_by_target_ids(agentidstr,varname,err,dbg);

```

- - -

###set_target_handling_agent_ids
####作用：设置指定 handingid 的跟踪列表指定元素
####参数:
* filterparam
* agentidstr* 为空为当前实体，不为空为指定 agent的 instance id*
* varname 参数名 【handleagentids】
* targetid 指定元素id
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var targethandingid:='tgtfsn_id_1111111111';
var followagentId:='123456789';
set_target_handling_agent_ids(targethandingid,followagentId,err,dbg);
```

- - -
###set_target_modsig
####作用：
####参数:
* dbg

```
var dbg:=0;

```
##agent感知域操作函数
- - -
###smd_create_by
####作用：在当前agent下根据场域指定工作模式的感知域，并未感知域分配感知域id，生成感知域
####参数:
* fldkwd 场域关键字
* modsig 分配的感知域id
* wkmd 感知域工作模式 `-999【SLEEP】 / 0【SEARCH】 / 10【COARSETRACK】 / 11【FINETRACK】 / 20【LOSTPRC】 / 999【REFLECTION】`
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var fldkwd:='filed_223497769911277761';
var modsig:='12346789';
var wkmd:=FMD_WKMD____SLEEP___;
var modsig := smd_create_by(fldkwd, modsig,wkmd,err,dbg);
```

- - -
###smd_create_by_tmpl
####作用：在当前agent下根据场域关键字及 指定感知域模板 ，指定工作模式的感知域，生成感知域
####参数:
* fldkwd 场域关键字
* tmplmodsig 感知域模板关键字
* wkmd 感知域工作模式 `-999【SLEEP】 / 0【SEARCH】 / 10【COARSETRACK】 / 11【FINETRACK】 / 20【LOSTPRC】 / 999【REFLECTION】`
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var fldkwd:='filed_223497769911277761';
var tmplmodsig:='223497769911277761';
var wkmd:=FMD_WKMD____SLEEP___;
var modsig := smd_create_by_tmpl(fldkwd, tmplmodsig,wkmd,err,dbg);
```


- - -
###smd_create_with
####作用：在当前agent下根据场域关键字及指定工作模式的感知域，生成感知域
####参数:
* fldkwd 场域关键字
* wkmd 感知域工作模式 `-999【SLEEP】 / 0【SEARCH】 / 10【COARSETRACK】 / 11【FINETRACK】 / 20【LOSTPRC】 / 999【REFLECTION】`
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var fldkwd:='filed_223497769911277761';
var wkmd:=FMD_WKMD____SLEEP___;
var modsig := smd_create_with(fldkwd, wkmd,err,dbg);
```

- - -
###smd_ctrl
####作用：设置当前agent下根据场域关键字及 感知域id的感知域 运行状态
####参数:
* fldkwd 场域关键字
* modsig 感知域id
* pause `1【暂停】 / 0 【运行】`
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var fldkwd:='filed_223497769911277761';
var modsig:='223497769911277761';
var pause:=1;
var modsig := smd_ctrl(fldkwd, modsig,pause,err,dbg);
```

- - -
###smd_exists
####作用：获取当前agent下指定感知域id的感知域 是否存在
####参数:
* modsig 感知域id
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var modsig:='223497769911277761';
var is_exist := smd_exists(modsig,err,dbg);
```

- - -
###smd_operate_orient
####作用：设置当前agent下指定感知域id的感知域的方位朝向
####参数:
* modsig 感知域id
* pitch 俯仰
* azimuth 方位
* wkmd 工作模式
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var modsig:='223497769911277761';
var pitch:=5.0;
var azimuth:=5.0;
var wkmd:=FMD_WKMD____REFLECTION___;
smd_operate_orient(modsig, pitch, azimuth, wkmd,err,dbg);
```

- - -
##smd_operate_position
####作用：设置当前agent下指定感知域id的感知域形状，通过设置感知执行目标点的朝向
####参数:
* modsig 感知域id
* tgtlon 感知域朝向 经度
* tgtlat 感知域朝向 纬度
* tgthgt 感知域朝向 高度
* tgtref 感知域朝向 高度类型
* distance 感知域朝向 半径
* wkmd 工作模式
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var modsig:='223497769911277761';
var tgtlon:=119.0;
var tgtlat:=24.0;
var tgthgt:=5.0;
var tgtref:=1.0;
var distance:=5000.0;
var wkmd:=FMD_WKMD____REFLECTION___;
smd_operate_position(modsig, tgtlon, tgtlat, tgthgt, tgtref, distance, wkmd,err,dbg);
```

- - -
###smd_recycle
####作用：回收当前agent下指定感知域id的感知域资源
####参数:
* modsig 感知域id
* err 错误码，* 非0 存在指定错误*
* dbg

```
var dbg:=0;
var err:=0;
var modsig:='223497769911277761';
smd_recycle(modsig,err,dbg);
```

- - -
###smd_workingmode_set
####作用：设置当前agent下指定感知域id的工作模式
####参数:
* modsig 感知域id
* wkmd 工作模式
* dbg

```
var dbg:=0;
var modsig:='223497769911277761';
var wkmd:=FMD_WKMD___SEARCH___;
smd_workingmode_set(modsig, FMD_WKMD___SEARCH___,dbg);",
```

- - -

##辅助函数

###dbg_print
####作用：打印指定内容
####参数:
* dbg_title
* dbg_content
* dbg_double_int

```
var dbg_title:='GuideTargets';
var dbg_double_int:=2;
var dbg_content := 'target update '+handleagentid;
dbg_print(dbg_title,dbg_content,dbg_double_int);

```

- - -
###dbl2str
####作用：double转字符串
####参数:
* double_val

```
var double_val:=3.9;
var result := dbl2str(double_val);
```

- - -
###dbl2strex
####作用：double转字符串
####参数:
* double_val

```
var double_val:=3.9;
var result := dbl2strex(double_val);
```

- - -
###int2str
####作用：数字转字符串
####参数:
* int_val

```
var int_val:=10;
var result := int2str(int_val);
```

- - -
###str2dbl
####作用：字符串转double
####参数:
* str_val

```
var str_val:='550.3';
var val:=str2dbl(str_val);

```

- - -
###str2int
####作用：字符串转int
####参数:
* str_val


```
var str_val:='550';
var val:=str2int(str_val);

```

- - -
###str2longlong
####作用：字符串转int64
####参数:
* str_val


```
var str_val:='550';
var val:=str2int(str_val);
```

- - -
###str_contains
####作用：字符串是否包含指定字符串
####参数:
* all_str  被匹配完整字符串
* sub_str 匹配字符串


```
var all_str := '74769s';
var sub_str := '76';
var is_str_contains := str_contains(all_str,sub_str);

```

- - -
###str_endwith
####作用：字符串是否以指定字符结尾
####参数: 
* all_str  被匹配完整字符串
* end_str 匹配字符串

```
var all_str := '747';
var end_str := '7';
var is_str_endwith := str_endwith(all_str,end_str);

```

- - -
###str_startwith
####作用：字符串是否以指定字符开始
####参数:
* all_str  被匹配完整字符串
* start_str 匹配字符串

```
var all_str := '747';
var start_str := '7';
var is_str_endwith := str_startwith(all_str,start_str);

```

- - -


##辅助函数 位运算操作函数
###bitwise_and
####作用：按位与
####参数:
* status
* bit

```
var status:=3;
var bit:=1;
var bitstatus := bitwise_and(status,bit)
```

- - -
###bitwise_and_not
####作用：按位与非
####参数:
* status
* bit

```
var status:=3;
var bit:=1;
var bitstatus := bitwise_and_not(status,bit)
```

- - -
###bitwise_or
####作用：按位或
####参数:
* status
* bit

```
var status:=3;
var bit:=4;
var bitstatus := bitwise_or(status,bit)
```

- - -
##bitwise_xor
 ###作用：按位异或
###参数:
* status
* bit

```
var status:=3;
var bit:=1;
var bitstatus := bitwise_xor(status,bit)
```

- - -
