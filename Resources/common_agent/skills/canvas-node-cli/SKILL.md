---
name: canvas-node-cli
description: Use when CommonAgent needs to inspect current-project Assets or read and mutate persistent Canvas nodes through lyra-cli-ipc. Do not use for Timeline or draft-content editing, or for viewport-only selection, zoom, and pan.
---

# Canvas Node CLI

使用 Bash 调用 `lyra-cli-ipc canvas`，读取当前项目素材区和持久化 Canvas，并以 revision 保护写操作。

## 执行规则

- 每次 Bash 工具调用只执行一条 CLI 命令，不拼接 shell 命令。
- 业务命令始终添加 `--output json`；同时检查进程 exit code、stdout 和 stderr。
- 当前 Session 的 endpoint、身份和 capability 由 Host 与工具执行器自动注入。不要读取、输出、自行构造或传递任何 `COMMON_AGENT_CANVAS_*` 值、socket 或内部 Action。
- 不读取、猜测或传递 `artifact.ref`。只有 `asset get --include-local-path` 返回的 `resource.from` 才是可使用的本地路径。
- `--project-id` 只用于断言当前项目，不能切换或访问其他项目。
- 参数不确定时先运行 `lyra-cli-ipc canvas <层级> --help` 或 `canvas capabilities`。
- `--help` 是无需 Session 的本地命令；`capabilities` 是业务命令，必须在当前 CommonAgent Session 的 Bash/PowerShell 中执行。

## 标准流程

1. 按任务读取素材或 Canvas；能力不确定时先执行：

   ```bash
   lyra-cli-ipc canvas capabilities --output json
   ```

   确认 exit code 为 `0` 且 `schema` 为
   `agent-hub.canvas-capabilities.v1`，再依据 `commands`、`node_types`、
   `asset_kinds` 和 `concurrency` 选择操作。

2. 保存本次操作需要的标识和 revision：

   - Canvas read：顶层 `canvas_revision`、`page_ids`、`data.nodes[]`。
   - Node：`object_id`、`revision`、`parent_frame_id`、`layout`。
   - Asset：`asset_id`、`revision`、`status`。

3. 对删除、成组、移动或批量结构变更，先用相同参数加 `--dry-run` 验证。
4. 使用刚读取的 revision 执行真实写操作。
5. 写成功后重新 read，确认最终父子关系、布局和 revision。

## 正确解析 JSON

- 读取结果中的 Node ID 是 `data.nodes[].object_id`。
- 创建及其他写操作的新/受影响 Node ID 是 `results[].node_id`，不是 `object_id`。
- 写结果同时提供 `results[].revision` 和新的顶层 `canvas_revision`。
- duplicate 的来源是 `results[].source_node_id`。
- `missing_object_ids` 或 `missing_asset_ids` 非空时，不能假定请求对象存在。
- `dry_run: true` 仅表示预览成功；预览结果没有提交，不能当作后续写入的新基线。

## 并发控制

| 操作 | 必须使用的基线 |
| --- | --- |
| update、delete、transform | 目标 Node 最新 `revision` → `--expected-revision` |
| move、duplicate、frame、unframe | 最新 `canvas_revision` → `--expected-canvas-revision` |
| 从 Asset 创建 | Asset 最新 `revision` + 最新 `canvas_revision` |
| 普通 create | 无显式 revision 参数；成功后仍需读取确认 |

发生 `canvas_cli_revision_conflict`、`canvas_cli_canvas_revision_conflict` 或 `canvas_cli_asset_revision_conflict` 时，重新读取当前状态并重新规划。不要用旧 revision 盲目重试。

## 素材安全

- 仅将 `status=ready` 的 Asset 放到 Canvas。
- `missing` 表示源文件、授权或 Host Artifact 已不可用；不要尝试绕过。
- 需要本地文件时请求 `--include-local-path`。若 `local_path_status=unavailable`，不得猜路径或退回内部缓存位置。
- 分页继续查询时保持原过滤、排序和 limit 不变；遇到 `canvas_cli_cursor_stale`，从第一页重新开始。

## 失败处理

- exit code 非 0 时先解析 stderr 中的 `error.code`，不要解析空 stdout。
- 输入或命令错误：运行对应 `--help` 后修正一次。
- revision/cursor 冲突：重新读取，不复用旧参数。
- 素材不可用或对象不存在：向用户说明具体 Asset/Node，停止依赖它的后续操作。
- exit code `2` 且提示缺少 Canvas endpoint/Session context：确认命令是否在活动
  CommonAgent Session 中执行；普通本地终端出现该错误属于预期。不要手工设置环境变量。
- 活动 Session 仍出现 Host/Session/capability 错误：只重试一次
  `canvas capabilities`；仍失败则报告脱敏后的 exit code 和 stderr，不要改走内部 IPC。
- stdout/stderr 不应包含 macOS sandbox launcher 诊断；若出现，仅将其作为执行器回归报告，不能当作 Canvas JSON。

精确命令、过滤、布局和结构操作示例见 [references/commands.md](references/commands.md)。
