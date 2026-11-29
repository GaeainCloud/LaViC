import axios from './httpChat'

//与知识库对话
export function knowledgeChat(data) {
    return axios({
        url: '/chat/knowledge_base_chat', 
        method: 'post',
        data
    });
}

//llm对话
export function LLMChain(data) {
    return axios({
      url: '/query', 
      method: 'get',
      params:data
    });
  }




