import { mapHubCommandToHttp, mapHubResponseToResult } from "./mapper.js";
import { commandError } from "../../command/errors.js";
import { createCommandResult } from "../../command/result.js";
import type { ValidatedCommandEnvelope } from "../../schemas/command.js";
import type { CommandResultEnvelope } from "../../schemas/result.js";
import type { CommandAdapter } from "../../routing/router.js";
import type { HubBaseUrlResolver } from "../../hub/endpoint-resolver.js";

export type HubHttpAdapterOptions = {
  baseUrl?: string;
  baseUrlResolver?: HubBaseUrlResolver;
  timeoutMs: number;
  coreBaseUrl?: string;
  coreTimeoutMs: number;
};

const ASSIGN_HANDLE_AGENTS_ACTION = "ASSIGN_HANDLE_AGENTS";

async function safeReadJson(response: Response): Promise<unknown> {
  const text = await response.text();
  if (!text) {
    return {};
  }

  try {
    return JSON.parse(text);
  } catch {
    return { raw: text };
  }
}

export class HubHttpAdapter implements CommandAdapter {
  constructor(private readonly options: HubHttpAdapterOptions) {}

  adapterName(): string {
    return "HubHttpAdapter";
  }

  backendName(): string {
    return "legacy-cpp";
  }

  supportedCommands(): string[] {
    return [
      "world.entity.query.loaded",
      "world.entity.query.runtime",
      "world.entity.command.action",
      "simulation.runtime.speed.set",
      "events.query.page",
    ];
  }

  isConfigured(): boolean {
    return Boolean(this.hubBaseUrl());
  }

  async execute(
    command: ValidatedCommandEnvelope,
  ): Promise<CommandResultEnvelope> {
    if (this.isAssignHandleAgentsCommand(command)) {
      return this.executeAssignHandleAgents(
        command as ValidatedCommandEnvelope<"world.entity.command.action">,
      );
    }

    const baseUrl = this.hubBaseUrl();
    if (!baseUrl) {
      return createCommandResult(command, {
        accepted: false,
        status: "unsupported",
        handled_by: "hub.http",
        trace: {
          adapter: this.adapterName(),
          target: "unconfigured",
        },
        errors: [
          commandError(
            "capability_missing",
            "Hub HTTP adapter is not configured",
            { command: command.name },
          ),
        ],
      });
    }

    const request = mapHubCommandToHttp(command);
    const target = new URL(request.path, baseUrl).toString();

    if (command.execution.dry_run) {
      return mapHubResponseToResult(command, request, { request }, 200, target);
    }

    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), this.options.timeoutMs);

    try {
      const response = await fetch(target, {
        method: request.method,
        headers:
          request.method === "POST"
            ? { "content-type": "application/json" }
            : undefined,
        body: request.body ? JSON.stringify(request.body) : undefined,
        signal: controller.signal,
      });
      const body = await safeReadJson(response);
      return mapHubResponseToResult(
        command,
        request,
        body,
        response.status,
        target,
      );
    } catch (error) {
      return createCommandResult(command, {
        accepted: false,
        status: "failed",
        handled_by: "hub.http",
        trace: {
          adapter: this.adapterName(),
          legacy_method: request.path,
          target,
        },
        errors: [
          commandError("backend_timeout", "Hub HTTP request failed", {
            command: command.name,
            cause: error instanceof Error ? error.message : String(error),
          }),
        ],
      });
    } finally {
      clearTimeout(timer);
    }
  }

  private hubBaseUrl(): string | undefined {
    return this.options.baseUrlResolver?.currentBaseUrl() ?? this.options.baseUrl;
  }

  private isAssignHandleAgentsCommand(
    command: ValidatedCommandEnvelope,
  ): boolean {
    if (command.name !== "world.entity.command.action") {
      return false;
    }

    const actionCommand =
      command as ValidatedCommandEnvelope<"world.entity.command.action">;
    return actionCommand.payload.action === ASSIGN_HANDLE_AGENTS_ACTION;
  }

  private async executeAssignHandleAgents(
    command: ValidatedCommandEnvelope<"world.entity.command.action">,
  ): Promise<CommandResultEnvelope> {
    if (!this.options.coreBaseUrl) {
      return createCommandResult(command, {
        accepted: false,
        status: "unsupported",
        handled_by: "hub.http",
        trace: {
          adapter: this.adapterName(),
          target: "unconfigured-core",
        },
        errors: [
          commandError(
            "capability_missing",
            "LaViC core base URL is not configured for ASSIGN_HANDLE_AGENTS",
            { command: command.name },
          ),
        ],
      });
    }

    const params = command.payload.params ?? {};
    const recordSig =
      command.payload.recordSig ?? command.session_id;
    const targetId =
      typeof params.targetId === "string"
        ? params.targetId
        : typeof command.payload.entity_ids?.[0] === "string"
          ? command.payload.entity_ids[0]
          : undefined;
    const handleAgentIds = this.normalizeStringArray(
      params.handleAgentIds ??
        params.handleagentsId ??
        params.missileIds ??
        params.weaponIds,
    );

    if (!recordSig || !targetId || handleAgentIds.length === 0) {
      return createCommandResult(command, {
        accepted: false,
        status: "rejected",
        handled_by: "hub.http",
        trace: {
          adapter: this.adapterName(),
          target: this.options.coreBaseUrl,
        },
        errors: [
          commandError(
            "invalid_payload",
            "ASSIGN_HANDLE_AGENTS requires recordSig, targetId, and handleAgentIds",
            {
              recordSig,
              targetId,
              handleAgentIds,
            },
          ),
        ],
      });
    }

    try {
      const targetLookup = await this.fetchCoreJson("/TargetAgentQueryRunning", {
        targetsId: [targetId],
        recordSig,
      });
      const targetInfo = this.extractTargetInfo(targetLookup);
      const handleId = this.extractHandleId(targetInfo);
      const effectiveTargetId =
        (targetInfo &&
          typeof targetInfo.targetId === "string" &&
          targetInfo.targetId.length > 0 &&
          targetInfo.targetId) ||
        targetId;

      if (!handleId) {
        return createCommandResult(command, {
          accepted: false,
          status: "failed",
          handled_by: "hub.http",
          trace: {
            adapter: this.adapterName(),
            target: new URL(
              "/TargetAgentQueryRunning",
              this.options.coreBaseUrl,
            ).toString(),
          },
          errors: [
            commandError(
              "backend_error",
              "TargetAgentQueryRunning did not return a usable handleId",
              {
                targetId,
                response: targetLookup,
              },
            ),
          ],
        });
      }

      const requestBody = {
        handleagentids: [
          {
            handleId,
            targetId: effectiveTargetId,
            handleagentsId: handleAgentIds,
          },
        ],
        recordSig,
      };
      const applyResponse = await this.fetchCoreJson(
        "/setHandleAgents",
        requestBody,
      );

      return createCommandResult(command, {
        accepted: true,
        status: command.execution.dry_run ? "accepted" : "applied",
        handled_by: "hub.http",
        trace: {
          adapter: this.adapterName(),
          legacy_method: "/setHandleAgents",
          target: new URL("/setHandleAgents", this.options.coreBaseUrl).toString(),
        },
        data: {
          targetLookup,
          requestBody,
          applyResponse,
        },
      });
    } catch (error) {
      return createCommandResult(command, {
        accepted: false,
        status: "failed",
        handled_by: "hub.http",
        trace: {
          adapter: this.adapterName(),
          legacy_method: "/setHandleAgents",
          target: this.options.coreBaseUrl,
        },
        errors: [
          commandError("backend_timeout", "ASSIGN_HANDLE_AGENTS request failed", {
            command: command.name,
            cause: error instanceof Error ? error.message : String(error),
          }),
        ],
      });
    }
  }

  private normalizeStringArray(value: unknown): string[] {
    return Array.isArray(value)
      ? value.filter((entry): entry is string => typeof entry === "string" && entry.length > 0)
      : [];
  }

  private async fetchCoreJson(
    path: string,
    body: Record<string, unknown>,
  ): Promise<unknown> {
    if (!this.options.coreBaseUrl) {
      return {};
    }

    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), this.options.coreTimeoutMs);

    try {
      const response = await fetch(new URL(path, this.options.coreBaseUrl), {
        method: "POST",
        headers: {
          "content-type": "application/json",
        },
        body: JSON.stringify(body),
        signal: controller.signal,
      });
      if (!response.ok) {
        throw new Error(`Core request failed with ${response.status}`);
      }
      return await safeReadJson(response);
    } finally {
      clearTimeout(timer);
    }
  }

  private extractTargetInfo(response: unknown): Record<string, unknown> | null {
    const root = this.parseEmbeddedJson(
      typeof response === "object" && response !== null && "data" in response
        ? response.data
        : response,
    );
    const targetInfos = Array.isArray(root.targetInfos) ? root.targetInfos : [];
    const targetInfo = targetInfos.find(
      (entry): entry is Record<string, unknown> =>
        !!entry && typeof entry === "object",
    );
    return targetInfo ?? null;
  }

  private extractHandleId(targetInfo: Record<string, unknown> | null): string | undefined {
    if (!targetInfo) {
      return undefined;
    }

    const handles = Array.isArray(targetInfo.targetmodsighandles)
      ? targetInfo.targetmodsighandles
      : [];
    for (const handleEntry of handles) {
      if (!handleEntry || typeof handleEntry !== "object") {
        continue;
      }
      const modsigHandle =
        "modsighandle" in handleEntry &&
        handleEntry.modsighandle &&
        typeof handleEntry.modsighandle === "object"
          ? (handleEntry.modsighandle as Record<string, unknown>)
          : null;
      if (!modsigHandle) {
        continue;
      }
      const handleId =
        typeof modsigHandle.handling_agnt_ids_hash_key === "string"
          ? modsigHandle.handling_agnt_ids_hash_key
          : typeof modsigHandle.handlingAgntIdsHashKey === "string"
            ? modsigHandle.handlingAgntIdsHashKey
            : undefined;
      if (handleId) {
        return handleId;
      }
    }

    return undefined;
  }

  private parseEmbeddedJson(value: unknown): Record<string, unknown> {
    if (typeof value === "string") {
      try {
        const parsed = JSON.parse(value) as unknown;
        return parsed && typeof parsed === "object" && !Array.isArray(parsed)
          ? (parsed as Record<string, unknown>)
          : {};
      } catch {
        return {};
      }
    }

    return value && typeof value === "object" && !Array.isArray(value)
      ? (value as Record<string, unknown>)
      : {};
  }
}
