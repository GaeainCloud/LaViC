#include "../RuntimeControl.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <iostream>
#include <thread>
#include <atomic>
#include <vector>
using namespace runtimecontrol;
void expect(bool value) { if (!value) throw std::runtime_error("assertion failed"); }
void denies(const std::function<void()>& fn, const char* code) {
    try { fn(); } catch (const std::exception& e) { expect(QString(e.what()).contains(code)); return; }
    throw std::runtime_error("expected denial");
}
int main(int argc, char** argv) {
    QCoreApplication app(argc, argv); QTemporaryDir directory; directory.setAutoRemove(false);
    qputenv("GAEACTOR_RUNTIME_GUARD_FILE", (directory.path() + "/guard.json").toUtf8());
    const QString adminToken(40, 'a'); qputenv("GAEACTOR_RUNTIME_ADMIN_TOKEN", adminToken.toUtf8());
    QJsonObject owners{{"1", "R"}, {"2", "B"}};
    auto& guard = Guard::instance();
    auto bound = guard.control({{"op", "bind"}, {"battleRunId", "battle"}, {"recordSig", "record"}, {"factions", QJsonArray{
        QJsonObject{{"factionId", "red"}, {"engineIffCodes", QJsonArray{"R"}}}, QJsonObject{{"factionId", "blue"}, {"engineIffCodes", QJsonArray{"B"}}}}}}, adminToken, owners);
    expect(bound.value("battleRunId") == "battle");
    const auto red = guard.control({{"op", "acquire"}, {"battleRunId", "battle"}, {"factionId", "red"}, {"expectedEpoch", 0}, {"runtimeSessionId", "red-session"}}, adminToken, owners);
    const auto blue = guard.control({{"op", "acquire"}, {"battleRunId", "battle"}, {"factionId", "blue"}, {"expectedEpoch", 0}, {"runtimeSessionId", "blue-session"}}, adminToken, owners);
    const QString credential = red.value("credential").toString();
    QJsonObject contract{{"executorId", "move-1"}, {"agentId", "1"}, {"runtimeSafe", true}, {"paramSchema", QJsonObject{{"type", "object"}, {"additionalProperties", false}, {"properties", QJsonObject{{"speed", QJsonObject{{"type", "number"}}}}}}}};
    QJsonObject context{{"factionId", "red"}, {"battleRunId", "battle"}, {"recordSig", "record"}, {"runtimeSessionId", "red-session"}, {"controllerEpoch", 1}, {"taskGoalId", "task"}, {"missionGoalId", "mission"}, {"invocationId", "intent"}, {"validUntilWallTime", QDateTime::currentDateTimeUtc().addSecs(30).toString(Qt::ISODateWithMs)}};
    context.insert("ownershipRevision", QString::fromLatin1(QCryptographicHash::hash(QJsonDocument(QJsonArray{QJsonArray{"1", "red"}, QJsonArray{"2", "blue"}}).toJson(QJsonDocument::Compact), QCryptographicHash::Sha256).toHex()));
    QJsonObject command{{"commandId", "c1"}, {"taskGoalId", "task"}, {"executorId", "move-1"}, {"agentId", "1"}, {"params", QJsonObject{{"speed", 2}}}, {"runtimeContext", context}};
    expect(guard.authorize(command, credential, contract, owners) == "red");
    denies([&]{ guard.authorize(command, "", contract, owners); }, "CROSS_FACTION_CONTROL_DENIED");
    denies([&]{ guard.authorize(command, blue.value("credential").toString(), contract, owners); }, "CROSS_FACTION_CONTROL_DENIED");
    auto forged = command; forged.insert("agentId", "2"); denies([&]{ guard.authorize(forged, credential, contract, owners); }, "EXECUTOR_BINDING_MISMATCH");
    auto changedOwner = owners; changedOwner.insert("1", "B"); denies([&]{ guard.authorize(command, credential, contract, changedOwner); }, "CROSS_FACTION_CONTROL_DENIED");
    auto nested = command; nested.insert("params", QJsonObject{{"speed", 2}, {"nested", QJsonObject{{"agentId", "2"}}}});
    denies([&]{ guard.authorize(nested, credential, contract, owners); }, "UNDECLARED_PARAMETER");
    auto refContract = contract;
    auto refSchema = QJsonObject{{"type", "object"}, {"additionalProperties", false}, {"properties", QJsonObject{{"entity", QJsonObject{{"type", "string"}, {"x-entity-reference", "controlled_resource"}}}}}};
    refContract.insert("paramSchema", refSchema);
    auto referenced = command; referenced.insert("commandId", "reference-check"); referenced.insert("params", QJsonObject{{"entity", "2"}});
    denies([&]{ guard.authorize(referenced, credential, refContract, owners); }, "CROSS_FACTION_CONTROL_DENIED");
    refSchema.insert("properties", QJsonObject{{"entity", QJsonObject{{"type", "string"}, {"x-entity-reference", "observed_entity"}}}});
    refContract.insert("paramSchema", refSchema);
    denies([&]{ guard.authorize(referenced, credential, refContract, owners); }, "ENTITY_NOT_VISIBLE");
    expect(guard.authorize(referenced, credential, refContract, owners, {}, QJsonObject{{"red", QJsonArray{"2"}}}) == "red");
    expect(!mayMutate("1")); { InvocationScope scoped({"1"}); expect(mayMutate("1")); expect(!mayMutate("2")); } expect(!mayMutate("1"));
    std::atomic<int> deliveries{0}; std::vector<std::thread> requests;
    for (int i = 0; i < 16; ++i) requests.emplace_back([&]{ std::lock_guard<std::recursive_mutex> serial(submissionMutex()); if (guard.command("c1", credential).isEmpty()) { guard.reserve(command, "red"); ++deliveries; } });
    for (auto& request : requests) request.join(); expect(deliveries == 1);
    guard.reserve(command, "red"); auto conflict = command; conflict.insert("params", QJsonObject{{"speed", 5}}); denies([&]{ guard.reserve(conflict, "red"); }, "COMMAND_ID_CONFLICT");
    auto next = command; next.insert("commandId", "c2"); denies([&]{ guard.reserve(next, "red"); }, "RESOURCE_BUSY");
    expect(readJson(filePath()).value("commands").toObject().contains("c1"));
    denies([&]{ guard.command("c1", blue.value("credential").toString()); }, "COMMAND_ACCESS_DENIED");
    auto late = command; late.insert("commandId", "late-request");
    auto withNulls = late; withNulls.insert("approval", QJsonValue::Null); withNulls.insert("dryRun", false);
    expect(commandDigest(late) == commandDigest(withNulls));
    auto retirement = guard.control({{"op", "retire_if_absent"}, {"battleRunId", "battle"}, {"command", late}}, credential, owners);
    expect(retirement.value("retired").toBool());
    expect(guard.authorize(withNulls, credential, contract, owners) == "red");
    expect(guard.command("late-request", credential).value("status").toObject().value("state") == "rejected");
    guard.reserve(withNulls, "red"); // A queued request cannot replace the durable rejection.
    expect(guard.command("late-request", credential).value("resolved").toBool());
    auto acceptedRetirement = guard.control({{"op", "retire_if_absent"}, {"battleRunId", "battle"}, {"command", command}}, credential, owners);
    expect(!acceptedRetirement.value("retired").toBool());
    guard.control({{"op", "revoke"}, {"battleRunId", "battle"}, {"factionId", "red"}, {"expectedEpoch", 1}}, adminToken, owners);
    denies([&]{ guard.authorize(command, credential, contract, owners); }, "CONTROLLER_REVOKED");
    expect(!guard.command("c1", credential).isEmpty()); // Reconciliation survives revocation.
    guard.update("c1", {{"state", "succeeded"}}, {}, false);
    denies([&]{ guard.reserve(next, "red"); }, "RESOURCE_BUSY"); // Engine ACK is not physical outcome.
    guard.control({{"op", "settle"}, {"battleRunId", "battle"}, {"commandId", "c1"}}, credential, owners);
    guard.control({{"op", "release"}, {"battleRunId", "battle"}}, adminToken, owners);
    expect(!protectedBattle()); std::cout << "runtime guard: identity, ownership, reference closure, fencing, atomic reservation, persistence and settlement PASS\n";
}
