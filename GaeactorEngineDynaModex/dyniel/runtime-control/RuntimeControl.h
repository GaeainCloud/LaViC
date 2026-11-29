#pragma once

// V1 runtime control is opt-in. All processes in a simulation group share the
// same private guard file. No controller credentials enter scripts or DTO logs.
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>
#include <QSet>
#include <QUuid>
#include <mutex>
#include <memory>
#include <functional>
#include <algorithm>
#include <stdexcept>
#ifdef Q_OS_UNIX
#include <unistd.h>
#include <fcntl.h>
#endif

namespace runtimecontrol {
inline QString filePath() { return qEnvironmentVariable("GAEACTOR_RUNTIME_GUARD_FILE"); }
inline QString newId() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }
inline QString digest(const QJsonObject& value) {
    return QString::fromLatin1(QCryptographicHash::hash(QJsonDocument(value).toJson(QJsonDocument::Compact), QCryptographicHash::Sha256).toHex());
}
inline QString commandDigest(QJsonObject command) {
    // Oatpp includes absent optional DTO fields as null. RuntimeControl's Any
    // payload does not; normalize their equivalent wire representations.
    for (const auto& key : command.keys()) if (command.value(key).isNull()) command.remove(key);
    if (!command.contains("dryRun")) command.insert("dryRun", false);
    if (!command.contains("params")) command.insert("params", QJsonObject{});
    return digest(command);
}
inline QString tokenHash(QString value) {
    if (value.startsWith("Bearer ")) value = value.mid(7);
    return QString::fromLatin1(QCryptographicHash::hash(value.toUtf8(), QCryptographicHash::Sha256).toHex());
}
inline QJsonObject readJson(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error("RUNTIME_STORE_UNAVAILABLE");
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) throw std::runtime_error("RUNTIME_STORE_CORRUPT");
    return doc.object();
}
inline void writeJson(const QString& path, const QJsonObject& object) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) throw std::runtime_error("RUNTIME_STORE_UNAVAILABLE");
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    const auto bytes = QJsonDocument(object).toJson(QJsonDocument::Compact);
    if (file.write(bytes) != bytes.size() || !file.flush()) throw std::runtime_error("RUNTIME_STORE_WRITE_FAILED");
#ifdef Q_OS_UNIX
    if (::fsync(file.handle()) != 0) throw std::runtime_error("RUNTIME_STORE_FSYNC_FAILED");
#endif
    if (!file.commit()) throw std::runtime_error("RUNTIME_STORE_COMMIT_FAILED");
#ifdef Q_OS_UNIX
    const int directory = ::open(QFileInfo(path).absolutePath().toUtf8().constData(), O_RDONLY | O_DIRECTORY);
    if (directory < 0) throw std::runtime_error("RUNTIME_STORE_FSYNC_FAILED");
    const int synced = ::fsync(directory); ::close(directory);
    if (synced != 0) throw std::runtime_error("RUNTIME_STORE_FSYNC_FAILED");
#endif
}
inline bool ownsRuntimeInstance(const QString& id) {
    if (filePath().isEmpty()) return false;
    try { return readJson(filePath() + ".ownership").value("owners").toObject().contains(id); }
    catch (...) { return true; } // configured but missing/corrupt ownership must fail closed
}
inline bool protectedBattle() {
    if (filePath().isEmpty()) return false;
    try { return readJson(filePath() + ".ownership").value("protected").toBool(); }
    catch (...) { return true; }
}
// Used only within the synchronous, authenticated Hub dispatch. Script/runtime
// calls without this scope cannot replace dynamics or enqueue actions on owned instances.
inline thread_local QSet<QString> authorizedInstances;
class InvocationScope {
    QSet<QString> previous;
public:
    explicit InvocationScope(const QSet<QString>& ids): previous(authorizedInstances) { authorizedInstances = ids; }
    ~InvocationScope() { authorizedInstances = previous; }
};
inline bool mayMutate(const QString& id) { return authorizedInstances.contains(id) || !ownsRuntimeInstance(id); }
inline std::recursive_mutex& submissionMutex() { static std::recursive_mutex value; return value; }

class Guard {
    QJsonObject state;
    QString boot = newId();
    std::unique_ptr<QLockFile> lock;
    bool ready = false;
    QString lastProjectionDigest;
    void appendRuntimeEvents(const QString& commandId, const QString& faction, const QJsonArray& events, int fromIndex) {
        auto replay = state.value("runtimeEvents").toArray();
        qint64 sequence = static_cast<qint64>(state.value("eventSequence").toDouble());
        for (int index = fromIndex; index < events.size(); ++index) {
            const auto event = events.at(index).toObject();
            ++sequence;
            replay.append(QJsonObject{{"cursor", QString::number(sequence)}, {"commandId", commandId},
                {"factionId", faction}, {"type", QStringLiteral("command.") + event.value("state").toString("updated")},
                {"payload", event}});
        }
        // Bound durable growth. Cursor gaps are detected against earliestEventSequence.
        while (replay.size() > 10000) replay.removeAt(0);
        state.insert("runtimeEvents", replay);
        state.insert("eventSequence", static_cast<double>(sequence));
        state.insert("earliestEventSequence", replay.isEmpty() ? sequence + 1 : replay.first().toObject().value("cursor").toString().toLongLong());
    }
    void save() {
        QJsonObject owners;
        const auto bindings = state.value("bindings").toObject();
        // Keep control ownership after revocation until all commands are reconciled
        // and the administrator explicitly releases the battle.
        for (auto it = bindings.begin(); it != bindings.end(); ++it) {
            const auto ids = it.value().toObject().value("instanceIds").toArray();
            for (const auto& id : ids) owners.insert(id.toString(), it.key());
        }
        const QJsonObject projection{{"protected", state.value("protected")}, {"owners", owners}, {"battleRunId", state.value("battleRunId")}};
        const auto projectionDigest = digest(projection);
        if (projectionDigest != lastProjectionDigest) { writeJson(filePath() + ".ownership", projection); lastProjectionDigest = projectionDigest; }
        writeJson(filePath(), state);
    }
    static void require(bool condition, const char* code) { if (!condition) throw std::runtime_error(code); }
    void admin(const QString& credential) const {
        const QString configured = qEnvironmentVariable("GAEACTOR_RUNTIME_ADMIN_TOKEN");
        require(ready && configured.size() >= 32 && tokenHash(credential) == tokenHash(configured), "RUNTIME_ADMIN_REQUIRED");
    }
public:
    Guard() {
        if (filePath().isEmpty() || qEnvironmentVariable("GAEACTOR_RUNTIME_ADMIN_TOKEN").size() < 32) return;
        QDir().mkpath(QFileInfo(filePath()).absolutePath());
        lock.reset(new QLockFile(filePath() + ".hub-lock"));
        lock->setStaleLockTime(0);
        if (!lock->tryLock(0)) return;
        if (QFile::exists(filePath())) {
            state = readJson(filePath());
            // Hub restart invalidates the old battle. Never reinterpret a missing
            // in-memory dynamics record as proof that a command did not execute.
            state.insert("valid", false);
        } else state = {{"protected", false}, {"valid", false}, {"bindings", QJsonObject{}}, {"commands", QJsonObject{}},
            {"runtimeEvents", QJsonArray{}}, {"eventSequence", 0}, {"earliestEventSequence", 1}};
        if (!state.contains("runtimeEvents")) state.insert("runtimeEvents", QJsonArray{});
        if (!state.contains("eventSequence")) state.insert("eventSequence", 0);
        if (!state.contains("earliestEventSequence")) state.insert("earliestEventSequence", 1);
        state.insert("engineBootId", boot);
        save(); ready = true;
    }
    static Guard& instance() { static Guard guard; return guard; }
    QJsonObject capabilities(double simTime) const {
        return {{"protocolVersion", 1}, {"factionGuard", ready}, {"atomicCommandReservation", ready},
            {"persistentCommands", ready}, {"controllerEpoch", ready}, {"durableCommands", ready},
            {"authoritativeStatus", ready}, {"retireIfAbsent", ready}, {"settleOrEquivalent", ready},
            {"strictLiveObservation", ready}, {"eventReplay", ready},
            {"engineBootId", boot}, {"battleRunId", state.value("battleRunId")},
            {"recordSig", state.value("recordSig")}, {"battleValid", state.value("valid")},
            {"simulationTime", simTime}, {"cancelSupported", false}};
    }
    QJsonObject control(const QJsonObject& request, const QString& credential, const QJsonObject& liveOwners) {
        std::lock_guard<std::recursive_mutex> serial(submissionMutex());
        const QString op = request.value("op").toString();
        if (op == "retire_if_absent") {
            require(state.value("valid").toBool() && request.value("battleRunId") == state.value("battleRunId"), "BATTLE_SCOPE_MISMATCH");
            const auto cmd = request.value("command").toObject(); const auto context = cmd.value("runtimeContext").toObject();
            const QString faction = authenticatedFaction(credential); const QString id = cmd.value("commandId").toString();
            require(!faction.isEmpty() && !id.isEmpty() && context.value("factionId").toString() == faction && context.value("battleRunId") == state.value("battleRunId"), "COMMAND_ACCESS_DENIED");
            auto commands = state.value("commands").toObject();
            if (commands.contains(id)) {
                const auto prior = command(id, credential);
                require(prior.value("digest").toString() == commandDigest(cmd), "COMMAND_ID_CONFLICT");
                return {{"retired", false}, {"status", prior.value("status")}};
            }
            const QJsonObject status{{"commandId", id}, {"accepted", false}, {"state", "rejected"}, {"message", "durably retired before acceptance"},
                {"errors", QJsonArray{QJsonObject{{"code", "command_retired"}}}}};
            commands.insert(id, QJsonObject{{"digest", commandDigest(cmd)}, {"factionId", faction}, {"agentId", cmd.value("agentId")}, {"context", context},
                {"resolved", true}, {"status", status}, {"events", QJsonArray{}}, {"resources", QJsonArray{}}});
            state.insert("commands", commands); save(); return {{"retired", true}, {"status", status}};
        }
        if (op == "settle") {
            require(request.value("battleRunId") == state.value("battleRunId"), "BATTLE_SCOPE_MISMATCH");
            const QString id = request.value("commandId").toString();
            auto record = command(id, credential); require(!record.isEmpty(), "COMMAND_NOT_FOUND");
            require(record.value("status").toObject().value("state").toString() == "succeeded", "COMMAND_NOT_TERMINAL");
            record.insert("resolved", true); auto commands = state.value("commands").toObject(); commands.insert(id, record);
            state.insert("commands", commands); save(); return {{"resolved", true}};
        }
        admin(credential);
        if (op == "bind") {
            require(!state.value("protected").toBool(), "ENGINE_BINDING_BUSY");
            const QString record = request.value("recordSig").toString();
            require(!record.isEmpty(), "RECORD_REQUIRED");
            const auto factions = request.value("factions").toArray();
            require(!factions.isEmpty(), "FACTION_REQUIRED");
            QJsonObject iff; QJsonObject bindings;
            for (const auto& item : factions) {
                const auto f = item.toObject(); const QString id = f.value("factionId").toString();
                require(!id.isEmpty() && !bindings.contains(id), "FACTION_MAPPING_UNRESOLVED");
                const auto codes = f.value("engineIffCodes").toArray();
                require(!codes.isEmpty(), "FACTION_MAPPING_UNRESOLVED");
                for (const auto& code : codes) {
                    require(code.isString() && !code.toString().isEmpty() && !iff.contains(code.toString()), "FACTION_MAPPING_UNRESOLVED");
                    iff.insert(code.toString(), id);
                }
                bindings.insert(id, QJsonObject{{"controllerEpoch", 0}, {"active", false}, {"instanceIds", QJsonArray{}}, {"tokens", QJsonArray{}}});
            }
            QJsonObject frozen;
            for (auto it = liveOwners.begin(); it != liveOwners.end(); ++it) {
                const QString faction = iff.value(it.value().toString()).toString();
                if (faction.isEmpty()) continue;
                frozen.insert(it.key(), faction);
                auto b = bindings.value(faction).toObject(); auto ids = b.value("instanceIds").toArray(); ids.append(it.key()); b.insert("instanceIds", ids); bindings.insert(faction, b);
            }
            for (const auto& b : bindings) require(!b.toObject().value("instanceIds").toArray().isEmpty(), "FACTION_MAPPING_UNRESOLVED");
            state = {{"recordSig", record}, {"battleRunId", request.value("battleRunId").toString().isEmpty() ? newId() : request.value("battleRunId").toString()}, {"engineBootId", boot}, {"protected", true}, {"valid", true},
                {"iffMapping", iff}, {"owners", frozen}, {"bindings", bindings}, {"commands", QJsonObject{}},
                {"runtimeEvents", QJsonArray{}}, {"eventSequence", 0}, {"earliestEventSequence", 1}};
            save(); return capabilities(0);
        }
        require(request.value("battleRunId") == state.value("battleRunId"), "BATTLE_SCOPE_MISMATCH");
        if (op == "inspect") {
            QJsonObject result;
            const auto bindings = state.value("bindings").toObject();
            for (auto it = bindings.begin(); it != bindings.end(); ++it) {
                const auto b = it.value().toObject();
                result.insert(it.key(), QJsonObject{{"controllerEpoch", b.value("controllerEpoch")}, {"active", b.value("active")}});
            }
            return {{"bindings", result}, {"valid", state.value("valid")}};
        }
        if (op == "abandon_invalidated") {
            require(!state.value("valid").toBool() && liveOwners.isEmpty(), "ENGINE_RUN_NOT_TERMINATED");
            require(request.value("expectedEngineBootId").toString() == boot, "ENGINE_BOOT_CONFLICT");
            state.insert("protected", false); state.insert("bindings", QJsonObject{});
            state.insert("abandoned", true); save(); return {{"abandoned", true}};
        }
        if (op == "release") {
            const auto commands = state.value("commands").toObject();
            for (const auto& c : commands) require(c.toObject().value("resolved").toBool(), "COMMAND_IN_FLIGHT");
            state.insert("protected", false); state.insert("valid", false); state.insert("bindings", QJsonObject{}); save(); return {{"released", true}};
        }
        require(state.value("valid").toBool(), "BATTLE_INVALIDATED");
        const QString faction = request.value("factionId").toString(); auto bindings = state.value("bindings").toObject();
        require(bindings.contains(faction), "FACTION_NOT_FOUND"); auto binding = bindings.value(faction).toObject();
        require(request.value("expectedEpoch").toInt(-1) == binding.value("controllerEpoch").toInt(), "CONTROLLER_EPOCH_CONFLICT");
        const int epoch = binding.value("controllerEpoch").toInt() + 1;
        if (op == "acquire") {
            const QString session = request.value("runtimeSessionId").toString(); require(!session.isEmpty(), "SESSION_REQUIRED");
            const QString token = newId() + newId(); auto tokens = binding.value("tokens").toArray(); tokens.append(tokenHash(token));
            binding.insert("tokens", tokens); binding.insert("tokenHash", tokenHash(token)); binding.insert("runtimeSessionId", session);
            binding.insert("controllerEpoch", epoch); binding.insert("active", true); bindings.insert(faction, binding); state.insert("bindings", bindings); save();
            return {{"controllerEpoch", epoch}, {"credential", token}, {"runtimeSessionId", session}, {"battleRunId", state.value("battleRunId")}};
        }
        require(op == "revoke", "INVALID_CONTROL_OPERATION");
        binding.insert("controllerEpoch", epoch); binding.insert("active", false); bindings.insert(faction, binding); state.insert("bindings", bindings); save();
        return {{"controllerEpoch", epoch}, {"active", false}};
    }
    QString factionForIff(const QString& iff) const { return state.value("iffMapping").toObject().value(iff).toString(); }
    QString authenticatedFaction(const QString& credential) const {
        const QString hash = tokenHash(credential); const auto bindings = state.value("bindings").toObject();
        for (auto it = bindings.begin(); it != bindings.end(); ++it) {
            for (const auto& known : it.value().toObject().value("tokens").toArray()) if (known.toString() == hash) return it.key();
        }
        return {};
    }
    QJsonObject observationProjection(const QString& credential, const QJsonObject& liveOwners, const QJsonObject& observations) const {
        QJsonArray owned; QJsonArray visible;
        if (!state.value("protected").toBool()) {
            for (auto it = liveOwners.begin(); it != liveOwners.end(); ++it) { owned.append(it.key()); visible.append(it.key()); }
            return {{"factionId", "readonly"}, {"ownedAgentIds", owned}, {"visibleEntityIds", visible}};
        }
        const QString faction = authenticatedFaction(credential);
        require(!faction.isEmpty(), "COMMAND_ACCESS_DENIED");
        const auto frozen = state.value("owners").toObject();
        for (auto it = liveOwners.begin(); it != liveOwners.end(); ++it) {
            if (frozen.value(it.key()).toString() == faction) { owned.append(it.key()); visible.append(it.key()); }
        }
        for (const auto& id : observations.value(faction).toArray()) if (!visible.contains(id)) visible.append(id);
        return {{"factionId", faction}, {"ownedAgentIds", owned}, {"visibleEntityIds", visible}};
    }
    QJsonObject runtimeEvents(const QString& after, int limit, const QString& credential, double simTime) const {
        const QString faction = authenticatedFaction(credential);
        require(!state.value("protected").toBool() || !faction.isEmpty(), "COMMAND_ACCESS_DENIED");
        bool parsed = false; const qint64 cursor = after.isEmpty() ? 0 : after.toLongLong(&parsed);
        require(after.isEmpty() || parsed, "EVENT_GAP");
        const qint64 earliest = static_cast<qint64>(state.value("earliestEventSequence").toDouble(1));
        require(cursor == 0 || cursor >= earliest - 1, "EVENT_GAP");
        QJsonArray result; qint64 next = cursor;
        for (const auto& value : state.value("runtimeEvents").toArray()) {
            const auto stored = value.toObject(); const qint64 sequence = stored.value("cursor").toString().toLongLong();
            if (sequence <= cursor) continue;
            // Advance over other factions without disclosing their event. Each
            // faction keeps an independent cursor, so this avoids rescanning a
            // permanently invisible prefix while preserving future delivery.
            next = sequence;
            if (!faction.isEmpty() && stored.value("factionId").toString() != faction) continue;
            auto payload = stored.value("payload").toObject(); payload.insert("commandId", stored.value("commandId"));
            result.append(QJsonObject{{"eventId", boot + ":" + QString::number(sequence)}, {"sessionId", state.value("battleRunId")},
                {"type", stored.value("type")}, {"recordSig", state.value("recordSig")}, {"simTime", simTime},
                {"source", QJsonObject{{"subsystem", "gaeactor-engine"}}}, {"payload", payload}});
            if (result.size() >= std::max(1, std::min(limit, 1000))) break;
        }
        return {{"events", result}, {"nextCursor", QString::number(next)}, {"engineBootId", boot}, {"simulationTime", simTime}};
    }
    QString authorize(const QJsonObject& command, const QString& credential, const QJsonObject& contract, const QJsonObject& liveOwners, const QJsonObject& entityRevisions = {}, const QJsonObject& observations = {}) const {
        if (!state.value("protected").toBool() && command.value("runtimeContext").toObject().isEmpty()) return {};
        require(ready && state.value("valid").toBool(), "BATTLE_INVALIDATED");
        const auto context = command.value("runtimeContext").toObject(); const QString faction = authenticatedFaction(credential);
        require(!faction.isEmpty() && context.value("factionId").toString() == faction, "CROSS_FACTION_CONTROL_DENIED");
        const auto binding = state.value("bindings").toObject().value(faction).toObject();
        require(binding.value("active").toBool() && binding.value("tokenHash").toString() == tokenHash(credential), "CONTROLLER_REVOKED");
        require(context.value("controllerEpoch") == binding.value("controllerEpoch") && context.value("runtimeSessionId") == binding.value("runtimeSessionId"), "CONTROLLER_EPOCH_CONFLICT");
        require(context.value("battleRunId") == state.value("battleRunId") && context.value("recordSig") == state.value("recordSig"), "BATTLE_SCOPE_MISMATCH");
        require(context.value("taskGoalId") == command.value("taskGoalId") && !context.value("missionGoalId").toString().isEmpty() && !context.value("invocationId").toString().isEmpty(), "GOAL_PROVENANCE_REQUIRED");
        const auto replay = state.value("commands").toObject().value(command.value("commandId").toString()).toObject();
        if (!replay.isEmpty()) {
            require(replay.value("factionId").toString() == faction, "COMMAND_ACCESS_DENIED");
            require(replay.value("digest").toString() == commandDigest(command), "COMMAND_ID_CONFLICT");
            return faction; // A replay has no new side effects; mutable preconditions may have changed.
        }
        const auto expiry = QDateTime::fromString(context.value("validUntilWallTime").toString(), Qt::ISODateWithMs);
        require(expiry.isValid() && expiry.toMSecsSinceEpoch() >= QDateTime::currentMSecsSinceEpoch(), "COMMAND_EXPIRED");
        const QString actor = command.value("agentId").toString();
        require(!actor.isEmpty() && contract.value("agentId").toString() == actor && contract.value("executorId") == command.value("executorId"), "EXECUTOR_BINDING_MISMATCH");
        const auto mapping = state.value("iffMapping").toObject(); const auto frozen = state.value("owners").toObject();
        auto owned = [&](const QString& id) {
            require(frozen.value(id).toString() == faction && mapping.value(liveOwners.value(id).toString()).toString() == faction, "CROSS_FACTION_CONTROL_DENIED");
        };
        owned(actor);
        QJsonArray ownershipPairs;
        for (auto it = liveOwners.begin(); it != liveOwners.end(); ++it) {
            const auto mapped = mapping.value(it.value().toString()).toString();
            if (!mapped.isEmpty()) ownershipPairs.append(QJsonArray{it.key(), mapped});
        }
        const auto ownershipRevision = QString::fromLatin1(QCryptographicHash::hash(QJsonDocument(ownershipPairs).toJson(QJsonDocument::Compact), QCryptographicHash::Sha256).toHex());
        require(context.value("ownershipRevision").toString() == ownershipRevision, "OWNERSHIP_REVISION_CONFLICT");
        const auto expected = context.value("expectedEntityRevisions").toObject();
        if (!entityRevisions.isEmpty()) require(expected.contains(actor), "ENTITY_REVISION_REQUIRED");
        for (auto it = expected.begin(); it != expected.end(); ++it) require(entityRevisions.contains(it.key()) && entityRevisions.value(it.key()) == it.value(), "ENTITY_REVISION_CONFLICT");
        for (const auto& id : contract.value("resourceBinding").toObject().value("resourceIds").toArray()) {
            QString resource = id.toString(); if (resource.startsWith("agent:")) resource = resource.mid(6); owned(resource);
        }
        require(contract.value("runtimeSafe").toBool(), "EXECUTOR_SCOPE_UNVERIFIED");
        // Runtime-safe contracts are schema-closed. String/entity references must
        // be explicitly declared by the engine contract, including nested lists.
        const auto params = command.value("params").toObject(); const auto schema = contract.value("paramSchema").toObject();
        const auto references = contract.value("entityReferences").toArray();
        auto kindAt = [&](const QString& path, const QJsonObject& spec) {
            QString kind = spec.value("x-entity-reference").toString();
            for (const auto& value : references) {
                const auto ref = value.toObject(); const auto pattern = ref.value("path").toString().split('.'); const auto parts = path.split('.');
                if (pattern.size() != parts.size()) continue;
                bool matches = true; for (int i = 0; i < parts.size(); ++i) if (pattern[i] != "*" && pattern[i] != parts[i]) matches = false;
                if (matches) kind = ref.value("kind").toString();
            }
            return kind;
        };
        std::function<void(const QJsonValue&, const QJsonObject&, const QString&)> check;
        check = [&](const QJsonValue& value, const QJsonObject& spec, const QString& path) {
            const QString ref = kindAt(path, spec);
            if (!ref.isEmpty()) {
                const auto values = value.isArray() ? value.toArray() : QJsonArray{value};
                for (const auto& id : values) {
                    require(id.isString(), "ENTITY_REFERENCE_INVALID");
                    if (ref == "controlled_resource") owned(id.toString());
                    else if (ref == "observed_entity") require(frozen.value(id.toString()).toString() == faction || observations.value(faction).toArray().contains(id), "ENTITY_NOT_VISIBLE");
                    else if (ref == "public_resource" || ref == "entity_local_resource") require(contract.value("referenceAllowlist").toObject().value(path).toArray().contains(id), "ENTITY_REFERENCE_UNVERIFIED");
                    else require(false, "ENTITY_REFERENCE_UNCLASSIFIED");
                }
                return;
            }
            if (value.isObject()) {
                require(spec.value("additionalProperties") == QJsonValue(false), "ENTITY_REFERENCE_UNCLASSIFIED");
                const auto properties = spec.value("properties").toObject(); const auto object = value.toObject();
                for (auto it = object.begin(); it != object.end(); ++it) { require(properties.contains(it.key()), "UNDECLARED_PARAMETER"); check(it.value(), properties.value(it.key()).toObject(), path.isEmpty() ? it.key() : path + "." + it.key()); }
            } else if (value.isArray()) {
                const auto item = spec.value("items").toObject(); require(!item.isEmpty(), "ENTITY_REFERENCE_UNCLASSIFIED");
                int index = 0; for (const auto& child : value.toArray()) check(child, item, path + "." + QString::number(index++));
            } else if (value.isString()) require(spec.contains("enum"), "ENTITY_REFERENCE_UNCLASSIFIED");
        };
        check(params, schema, {});
        return faction;
    }
    QJsonObject command(const QString& id, const QString& credential) const {
        const auto record = state.value("commands").toObject().value(id).toObject();
        require(!authenticatedFaction(credential).isEmpty(), "COMMAND_ACCESS_DENIED");
        if (record.isEmpty()) return {};
        require(!authenticatedFaction(credential).isEmpty() && authenticatedFaction(credential) == record.value("factionId").toString(), "COMMAND_ACCESS_DENIED");
        return record;
    }
    QSet<QString> controlledInstances(const QJsonObject& cmd, const QJsonObject& contract) const {
        QSet<QString> ids{cmd.value("agentId").toString()};
        for (const auto& id : contract.value("resourceBinding").toObject().value("resourceIds").toArray()) {
            QString resource = id.toString(); if (resource.startsWith("agent:")) resource = resource.mid(6); ids.insert(resource);
        }
        std::function<void(QJsonValue, QStringList)> walk = [&](QJsonValue value, QStringList path) {
            if (path.isEmpty()) { if (value.isArray()) for (const auto& id : value.toArray()) ids.insert(id.toString()); else ids.insert(value.toString()); return; }
            const auto head = path.takeFirst();
            if (head == "*") { if (value.isArray()) for (const auto& child : value.toArray()) walk(child, path); else for (const auto& child : value.toObject()) walk(child, path); }
            else if (value.isObject() && value.toObject().contains(head)) walk(value.toObject().value(head), path);
        };
        for (const auto& value : contract.value("entityReferences").toArray()) {
            const auto ref = value.toObject(); if (ref.value("kind") == "controlled_resource") walk(cmd.value("params"), ref.value("path").toString().split('.'));
        }
        std::function<void(QJsonValue, QJsonObject)> schemaWalk = [&](QJsonValue value, QJsonObject schema) {
            if (schema.value("x-entity-reference") == "controlled_resource") {
                const auto values = value.isArray() ? value.toArray() : QJsonArray{value};
                for (const auto& id : values) ids.insert(id.toString()); return;
            }
            if (value.isObject()) { const auto object = value.toObject(); for (auto it = object.begin(); it != object.end(); ++it) schemaWalk(it.value(), schema.value("properties").toObject().value(it.key()).toObject()); }
            else if (value.isArray()) for (const auto& child : value.toArray()) schemaWalk(child, schema.value("items").toObject());
        };
        schemaWalk(cmd.value("params"), contract.value("paramSchema").toObject());
        ids.remove(QString()); return ids;
    }
    void reserve(const QJsonObject& cmd, const QString& faction, const QJsonObject& contract = {}) {
        if (faction.isEmpty()) return;
        auto commands = state.value("commands").toObject(); const QString id = cmd.value("commandId").toString(); require(!id.isEmpty(), "COMMAND_ID_REQUIRED");
        if (commands.contains(id)) { require(commands.value(id).toObject().value("digest").toString() == commandDigest(cmd), "COMMAND_ID_CONFLICT"); return; }
        const QString actor = cmd.value("agentId").toString();
        const auto controlled = controlledInstances(cmd, contract); QJsonArray resources; for (const auto& id : controlled) resources.append(id);
        for (const auto& value : commands) {
            const auto record = value.toObject();
            if (!record.value("resolved").toBool()) for (const auto& id : record.value("resources").toArray()) require(!controlled.contains(id.toString()), "RESOURCE_BUSY");
        }
        commands.insert(id, QJsonObject{{"agentId", actor}, {"resources", resources}, {"digest", commandDigest(cmd)}, {"factionId", faction}, {"context", cmd.value("runtimeContext")}, {"resolved", false},
            {"status", QJsonObject{{"commandId", id}, {"accepted", false}, {"state", "dispatching"}, {"message", "durably reserved; outcome requires reconciliation"}}}, {"events", QJsonArray{}}});
        state.insert("commands", commands); save();
    }
    void update(const QString& id, const QJsonObject& status, const QJsonArray& events, bool resolved) {
        auto commands = state.value("commands").toObject(); if (!commands.contains(id)) return;
        auto record = commands.value(id).toObject();
        if (record.value("status").toObject() == status && record.value("events").toArray() == events && (!resolved || record.value("resolved").toBool())) return;
        const int previousEventCount = record.value("events").toArray().size();
        appendRuntimeEvents(id, record.value("factionId").toString(), events, previousEventCount);
        record.insert("status", status); record.insert("events", events); record.insert("resolved", record.value("resolved").toBool() || resolved);
        commands.insert(id, record); state.insert("commands", commands); save();
    }
};
}
