---
name: timeline-draft-cli
description: Insert a current-project draft Asset into the focused native timeline using lyra-cli-ipc, either nested or expanded, with append, ripple or overwrite placement. Use for adding an existing draft to the timeline, not for Canvas node layout or opening/replacing a project.
---

# Timeline Draft CLI

使用当前 CommonAgent Session 的 Bash 调用 `lyra-cli-ipc timeline add-draft`。素材区资产 ID 不是草稿 ID，也不是 Canvas Node ID。

## 安全边界

- Host 自动注入 Session 身份与 capability；不要读取、构造或转发 `COMMON_AGENT_CANVAS_*`、socket、内部 Action 或草稿路径。
- 只能添加当前项目素材区中的可用 draft Asset；该项目必须是原生端当前打开的项目。
- 命令写入当前聚焦时间线，不切换或替换项目。`--target-timeline-id` 只是断言。
- `overwrite` 删除覆盖区间内的现有内容，只有用户明确要求覆盖时才能使用。未指定位置时使用默认 `append`。
- 每次 Bash 执行一条命令并使用 `--output json`；同时检查退出码和 stderr。

## 操作流程

1. 不确定参数时运行 `lyra-cli-ipc timeline add-draft --help`，此命令无需 Session，也不连接原生端。
2. 用 `lyra-cli-ipc canvas asset list --kind draft --output json` 找到用户指定的资产；必要时用 `canvas asset get --id <asset-id> --output json` 获取最新 revision。不要凭名称猜 UUID。
3. 使用所选资产 ID、最新 asset revision 和计划中的放置策略执行 `--dry-run`。记录 `timeline_id` 和 `expected_timeline_revision`。
4. 去掉 `--dry-run`，带上 `--target-timeline-id`、`--expected-timeline-revision` 和新的 `--request-id` 执行。只有退出码为 0 且 `committed=true` 才能报告已插入。

例如追加原生嵌套草稿（将占位值替换为刚读取的值）：

```bash
lyra-cli-ipc timeline add-draft --asset-id <asset-id> --expected-asset-revision <asset-revision> --dry-run --output json
```

```bash
lyra-cli-ipc timeline add-draft --asset-id <asset-id> --expected-asset-revision <asset-revision> --target-timeline-id <timeline-id> --expected-timeline-revision <timeline-revision> --request-id <unique-insert-id> --output json
```

## 放置与表示

- `--representation nested`（默认）：添加原生子草稿，保留其内部多轨内容，不渲染成视频。
- `--representation expanded`：解开来源草稿的顶层轨道，内部嵌套仍保留。
- `--placement append`（默认）：追加到所有目标轨道最晚结束时间之后；不得同时传 position/collision。
- `--placement at --position-us <微秒> --collision ripple`：必要时在插入点分割，所有受影响轨道的后续片段后移来源时长。
- `--placement at --position-us <微秒> --collision overwrite`：覆盖所有目标轨道的 `[插入点, 插入点+来源时长)`；保留区间外内容。

## 返回与失败

- `dry_run=true` 只是只读预检，不证明资源导入、打散或实际编辑已成功。
- 成功返回 `added_segment_ids`、`removed_segment_ids` 和 `timeline_revision`；它们是原生时间线片段/历史标识，不是 Canvas 节点。
- `timeline_cli_*conflict`、`timeline_cli_source_changed`、`timeline_cli_project_mismatch`：重新读取并重新规划，不自动覆盖并发编辑。
- `timeline_cli_busy`：当前有编辑/导入任务，等它结束后由用户决定重试。
- Native 普通 Draft 命令的 `draft_busy` 是执行前拒绝；JS 客户端在同一总时限内最多尝试 3 次，持续 busy 会保留 `retryable: true`。本技能的 `timeline add-draft` 使用 v2，仍按上面的 `timeline_cli_busy` 规则处理。
- 超时或连接中断时，不用新的 request ID 盲目重试。原生进程存活期间，同一 request ID 和相同参数有重复执行保护；进程重启后需先核对时间线。
- `timeline_cli_rollback_failed`：停止后续编辑并报告需要人工核对，不能宣称未修改。
- 原生命令不可用时说明需要含此功能的新客户端；不要退回创建 Canvas 节点来冒充时间线插入。
