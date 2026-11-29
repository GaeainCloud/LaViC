// 模式枚举
export const OODA_MODE = Object.freeze({
  NONE: 0,
  ACTION: 1,
  OODA: 2,
  AGENT: 3,
  FLDMD_SET: 4,
  DOMAIN: 5,
  WAYPOINTS: 6,
  VARDEFS: 7,
  POI: 8,
  DYNAMICS_COMMON: 9,
  SUBAGENT: 10,
  SUBAGENT_OFFSET: 11,
  MULTIPLE_SELECT: 12,
  BEHAVIOR_TREE: 13,
  DOCTRINE: 14,
  PROTOCOL: 15,
  COGNITIVE: 16,
  SPACE_TIME: 17,
  DYNAMICS: 18,
  EVAL_INDEX: 19
});

// Drawer 标题映射
export const DRAWER_TITLE_MAP = {
  [OODA_MODE.ACTION]: '动作配置',
  [OODA_MODE.OODA]: '感知行为配置',
  [OODA_MODE.AGENT]: 'Agent配置',
  [OODA_MODE.FLDMD_SET]: '感知范围集合配置',
  [OODA_MODE.DOMAIN]: '感知范围配置',
  [OODA_MODE.WAYPOINTS]: '任务路径设置',
  [OODA_MODE.VARDEFS]: '参数定义配置',
  [OODA_MODE.POI]: '兴趣点（POI）配置',
  [OODA_MODE.DYNAMICS_COMMON]: '动力学配置',
  [OODA_MODE.SUBAGENT]: '子级实体配置',
  [OODA_MODE.SUBAGENT_OFFSET]: '子项配置',
  [OODA_MODE.BEHAVIOR_TREE]: '行为树配置',
  [OODA_MODE.DOCTRINE]: '条令配置',
  [OODA_MODE.PROTOCOL]: '通信协议栈配置',
  [OODA_MODE.COGNITIVE]: '认知模型配置',
  [OODA_MODE.EVAL_INDEX]: '评估指标'
};

// 校验规则工厂函数
export const getDomainRules = () => ({
  sensorCorePlugin: [
    { required: true, message: '请选择插件名称', trigger: 'change' },
  ],
  phyconf: [
    { required: true, message: '请选择物理配置', trigger: 'change' },
  ],
  mode: [
    { required: true, message: '请选择初始工作模式', trigger: 'change' },
  ],
});

export const getAgentRules = (t, isNameExistStatus) => ({
  agentKeyword: [
    { required: true, message: '请输入智能体关键字', trigger: 'blur' },
  ],
  agentName: [
    { required: true, message: '请输入智能体名称', trigger: 'blur' },
    {
      validator: (rule, value) => {
        return new Promise((resolve, reject) => {
          if (!value) {
            resolve();
            return;
          }
          if (isNameExistStatus && !isNameExistStatus.value) {
            reject('名称已存在，请使用其他名称');
          } else {
            resolve();
          }
        });
      },
      trigger: 'blur',
    },
  ],
  agentCamp: [
    { required: true, message: '请选择参与方', trigger: 'change' }
  ],
  businessType: [
    { required: true, message: '请选择装备类型', trigger: 'change' }
  ],
  modelUrlSlim: [
    { required: true, message: '请选择模型', trigger: 'change' }
  ],
});

export const getPoisRule = (t) => ({
  poiKeyword: [
    { required: true, message: t('message.pleaseEnter') + t('message.poiKeyWord'), trigger: 'blur' },
  ],
  poiNameI18n: [
    { required: true, message: t('message.pleaseEnter') + t('message.poiNameI18n'), trigger: 'blur' },
  ],
  poiName: [
    { required: true, message: t('message.pleaseEnter') + t('message.poiName'), trigger: 'blur' },
  ],
});

export const getFldmRules = (t) => ({
  fldmdName: [
    { required: true, message: t('message.pleaseEnter') + t('message.fldmd') + t('message.serverName'), trigger: 'blur' },
  ],
  fldmdNameI18n: [
    { required: true, message: t('message.pleaseEnter') + t('message.International'), trigger: 'blur' },
  ],
  fldmdkwd: [
    { required: true, message: t('message.pleaseEnter') + t('message.fldmd') + t('message.vardefsKeyWord'), trigger: 'blur' },
  ],
});

export const getWayPonintsDataConfigRules = (t) => ({
  wpsKeyword: [
    { required: true, message: t('message.pleaseEnter') + '任务路径点关键字', trigger: 'blur' },
  ],
});
