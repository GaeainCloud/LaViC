import type {
  FastExecutor,
  FastExecutorInput,
  FastExecutorOutput,
  FastExecutorRegistry,
} from "../fast-executor.js";
import type { TodoItem } from "../todo-types.js";

export class TodoExecutor implements FastExecutor {
  readonly executorId = "todo-executor";
  readonly handlesGoalTypes = ["todo"];
  readonly handlesTodoTypes = ["*"];

  #registry: FastExecutorRegistry;

  constructor(registry: FastExecutorRegistry) {
    this.#registry = registry;
  }

  execute(ctx: FastExecutorInput): FastExecutorOutput {
    return this.#empty(ctx.tickId, "todo-executor requires executeTodo");
  }

  executeTodo(ctx: FastExecutorInput, todo: TodoItem): FastExecutorOutput {
    const executor = this.#registry.getByExecutorId(todo.executorId);
    if (!executor || executor.executorId === this.executorId) {
      return this.#empty(ctx.tickId, `todo executor not found: ${todo.executorId}`);
    }
    return executor.executeTodo?.(ctx, todo) ?? executor.execute(ctx);
  }

  #empty(tickId: number, note: string): FastExecutorOutput {
    return {
      proposals: [],
      reviewDecision: {
        tickId,
        approvedActions: [],
        approvedCommands: [],
        rejectedActions: [],
        notes: [note],
      },
    };
  }
}
