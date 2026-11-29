#pragma once
#include "RuntimeControl.h"
#include "oatpp/web/server/interceptor/RequestInterceptor.hpp"
#include "oatpp/web/protocol/http/outgoing/ResponseFactory.hpp"

namespace runtimecontrol {
class RequestInterceptor : public oatpp::web::server::interceptor::RequestInterceptor {
    bool manager;
public:
    explicit RequestInterceptor(bool isManager = false): manager(isManager) {}
    std::shared_ptr<OutgoingResponse> intercept(const std::shared_ptr<IncomingRequest>& request) override {
        const auto method = request->getStartingLine().method.toString();
        const auto rawPath = request->getStartingLine().path.toString();
        const QString path = QString::fromUtf8(rawPath->c_str()).section('?', 0, 0);
        if (method == "OPTIONS" || !protectedBattle()) return nullptr;
        // Agents have exactly one authenticated write channel. Legacy HTTP writes,
        // tuning and scripts are unavailable while a battle owns the instances.
        if (method == "GET" || method == "HEAD") {
            // Read endpoints stay operator-only at runtime; controller command
            // lookups perform a second faction check.
            return nullptr;
        }
        if (!manager && (path == "/RuntimeControl" || path == "/AgentCommand" || path == "/AgentCommand/validate")) return nullptr;
        static const QSet<QString> queries = {"/EventsPageQuery", "/QueryHgtData", "/AgentQueryRunning", "/SensingAgentQueryRunning", "/AttachAgentQueryRunning", "/AgentsAttachRelationQueryRunning", "/AgentsCollaborateRelationQueryRunning", "/TargetAgentQueryRunning", "/ModsigAgentQueryRunning", "/TargetModsigAgentQueryRunning"};
        if (queries.contains(path)) return nullptr;
        auto response = oatpp::web::protocol::http::outgoing::ResponseFactory::createResponse(
            oatpp::web::protocol::http::Status::CODE_409, "{\"code\":\"RUNTIME_CONTROL_OWNED\",\"message\":\"legacy mutation disabled while runtime battle owns instances\"}");
        // The interceptor rejects before consuming the request body. Do not
        // reuse this connection with unread bytes as the next request line.
        response->putHeader("Connection", "close");
        response->putHeader("Content-Type", "application/json");
        return response;
    }
};
}
