
#ifndef AGENT_SERVICE_HPP
#define AGENT_SERVICE_HPP

#include "../dto/AgentDto.hpp"

#include "oatpp/web/protocol/http/Http.hpp"
#include "oatpp/core/macro/component.hpp"

#include "GaeaComm.h"
namespace oatpp {
namespace parser {
namespace json {
namespace mapping {

class ObjectMapper;
}
}
}
}
class AgentService
{
public:
    AgentService();
    ~AgentService();
private:
    typedef oatpp::web::protocol::http::Status Status;
public:
    oatpp::Object<System_evaluate_plan_Dto> inputSystemEvaluatePlan(const oatpp::Object<System_evaluate_plan_Dto>& dto);
    oatpp::Object<System_evaluate_result_Dto> getSystemEvaluatePlanResult();
public:
    void setDataCallback(http_receive_callback func);
private:
    http_receive_callback m_httpreceive_callback;
    std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper> m_jsonmapper;
};


#endif //AGENT_SERVICE_HPP
