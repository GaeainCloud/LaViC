import preprocessTemplateRaw from '../../assets/learnCode/preprocess_template.py?raw'
import rewardFunctionTemplateRaw from '../../assets/learnCode/reward_function_template.py?raw'
import actionMappingTemplateRaw from '../../assets/learnCode/action_mapping_template.py?raw'
import observationScriptTemplateRaw from '../../assets/learnCode/observation_script_template.py?raw'

export const normalizeTemplateText = (text) => String(text || '').replace(/\r\n/g, '\n')

export const preprocessTemplate = normalizeTemplateText(preprocessTemplateRaw)
export const rewardFunctionTemplate = normalizeTemplateText(rewardFunctionTemplateRaw)
export const actionMappingTemplate = normalizeTemplateText(actionMappingTemplateRaw)
export const observationScriptTemplate = normalizeTemplateText(observationScriptTemplateRaw)

export const normalizationTemplate = `
def normalization(data):
    """
    内置归一化逻辑 (示例)
    将观测值映射到 [-1, 1] 区间
    """
    # 假设 data 为 numpy array
    # return (data - min) / (max - min) * 2 - 1
    pass
`

export const templateToLines = (text) => normalizeTemplateText(text).split('\n')
