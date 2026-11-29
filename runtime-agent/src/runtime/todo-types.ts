export type TodoState =
  | "pending"
  | "assigned"
  | "in_progress"
  | "completed"
  | "blocked"
  | "cancelled";

export type TodoTrigger =
  | {
      type: "immediate";
    }
  | {
      type: "on_event";
      eventTypes: string[];
    }
  | {
      type: "on_tick";
      everyTicks: number;
    }
  | {
      type: "on_blackboard_change";
      blackboardRegion: string;
      blackboardKey?: string;
      minRevision?: number;
    };

export interface TodoItem {
  todoId: string;
  title: string;
  description: string;
  state: TodoState;
  goalId: string;
  executorId: string;
  executorParams: Record<string, unknown>;
  priority: number;
  dependsOn: string[];
  trigger: TodoTrigger;
  createdAtTick: number;
  updatedAtTick: number;
  completedAtTick?: number;
  blockedReason?: string;
  pendingReason?: string;
  waitingDependencyIds?: string[];
  lastCommandIds?: string[];
  metadata?: Record<string, unknown>;
}

export type TodoSummary = {
  total: number;
  pending: number;
  assigned: number;
  inProgress: number;
  completed: number;
  blocked: number;
  cancelled: number;
  items: TodoItem[];
  activeItems: TodoItem[];
};

export function isTodoItem(value: unknown): value is TodoItem {
  if (!value || typeof value !== "object") return false;
  const record = value as Record<string, unknown>;
  return (
    typeof record.todoId === "string" &&
    typeof record.title === "string" &&
    typeof record.state === "string" &&
    typeof record.goalId === "string" &&
    typeof record.executorId === "string"
  );
}

export function activeTodoStates(): Set<TodoState> {
  return new Set(["pending", "assigned", "in_progress", "blocked"]);
}
