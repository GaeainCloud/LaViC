import type { TodoPromptMessage } from "./types.js";

export function buildTodoInitPrompt(input: {
  plan: unknown;
  tools: unknown;
  snapshot: unknown;
  existingTodos: unknown[];
}): TodoPromptMessage {
  const system = [
    "你是一个任务规划Agent。根据任务目标和可用执行器，生成TODO待办项。",
    "要求：",
    "1. 每个TODO必须指定一个实际存在的executorId（从tools中选取）。",
    "2. executorParams必须完整，包含执行器需要的参数。",
    "3. trigger类型只能从 immediate/on_event/on_tick/on_blackboard_change 中选择。",
    "4. 必须声明dependsOn依赖关系。",
    "5. 检查existingTodos，避免重复生成。",
    "只返回JSON：{\"todos\":[{todoId,title,description,goalId,executorId,executorParams,priority,dependsOn,trigger}]}。",
  ].join("\n");
  const user = JSON.stringify(
    {
      plan: input.plan,
      tools: input.tools,
      snapshot: input.snapshot,
      existingTodos: input.existingTodos,
    },
    null,
    2,
  );
  return {
    system,
    user,
    promptStats: {
      systemChars: system.length,
      userChars: user.length,
    },
  };
}

export function buildTodoCyclePrompt(input: {
  activeTodos: unknown[];
  changes: unknown;
  feedback: unknown;
  availableExecutors: unknown[];
}): TodoPromptMessage {
  const system = [
    "你是一个任务监控Agent。检查当前态势变化，决定是否需要新增、修改或勾除TODO项。",
    "仅返回增量变更。不变更的TODO不需要出现在输出中。",
    "输出JSON：{\"ops\":[{\"action\":\"create|complete|block|update\",...}]}。",
    "规则：create必须指定实际存在的executorId；complete用于勾除；block必须附reason；同一周期最多5个ops。",
  ].join("\n");
  const user = JSON.stringify(
    {
      activeTodos: input.activeTodos,
      changes: input.changes,
      feedback: input.feedback,
      availableExecutors: input.availableExecutors,
    },
    null,
    2,
  );
  return {
    system,
    user,
    promptStats: {
      systemChars: system.length,
      userChars: user.length,
    },
  };
}
