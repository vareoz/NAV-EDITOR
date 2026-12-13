# Canvas CLI 命令参考

所有业务示例都返回 JSON。一次 Bash 调用只运行其中一条命令。

## 帮助与能力

```bash
lyra-cli-ipc canvas --help
lyra-cli-ipc canvas capabilities --output json
lyra-cli-ipc canvas asset --help
lyra-cli-ipc canvas node --help
lyra-cli-ipc canvas node move --help
```

帮助命令本地生成，exit code 应为 `0`。`capabilities` 需要活动 Session，成功回包
至少包含：

```json
{
  "schema": "agent-hub.canvas-capabilities.v1",
  "commands": {
    "asset": ["list", "get"],
    "read": ["canvas", "node"],
    "node": ["create", "update", "delete", "transform", "move", "duplicate", "frame", "unframe"]
  },
  "pagination": {
    "default_limit": 100,
    "maximum_limit": 500
  }
}
```

同时读取 `node_types`、`asset_kinds` 和 `concurrency`，不要只按上述最小示例推断能力。

## 素材区

分页列出素材；`kind`、`source`、`status` 可重复：

```bash
lyra-cli-ipc canvas asset list --kind video --status ready --query "hero" --sort updated-at --order desc --limit 100 --output json
```

下一页必须保持过滤、排序和 limit 不变：

```bash
lyra-cli-ipc canvas asset list --kind video --status ready --query "hero" --sort updated-at --order desc --limit 100 --cursor <NEXT_CURSOR> --output json
```

按 UUID 读取一个或多个素材：

```bash
lyra-cli-ipc canvas asset get --id <ASSET_UUID> --id <ASSET_UUID_2> --output json
```

仅在确实需要处理文件时请求可信路径：

```bash
lyra-cli-ipc canvas asset get --id <ASSET_UUID> --include-local-path --output json
```

可用过滤值：

- kind：`image`、`video`、`audio`、`document`、`draft`
- source：`manual`、`generated`、`conversation`、`draft`
- status：`generating`、`ready`、`failed`、`missing`
- sort：`updated-at`、`created-at`、`name`

## 读取 Canvas 和 Node

读取整个 Canvas：

```bash
lyra-cli-ipc canvas read --scope canvas --output json
```

读取一个或多个 Node：

```bash
lyra-cli-ipc canvas read --scope node --id <NODE_ID> --id <NODE_ID_2> --output json
```

过滤 Canvas：

```bash
lyra-cli-ipc canvas read --scope canvas --filter '{"node_types":["video","image"],"task_statuses":["succeed"],"has_resource":true}' --output json
```

JSON 过长时可把 `--filter`、`--input` 或 `--layouts` 写入当前 Session workspace，再使用 `@/workspace/...json`。不要引用 workspace 外文件。

根级移动的 `--parent-id` 必须取自 read 返回的 `page_ids`，不要猜测 `page_001`。

## 创建

创建基础 Node：

```bash
lyra-cli-ipc canvas node create --type text --title "标题" --output json
```

创建结果 ID 位于 `results[0].node_id`。要写入文本正文，使用创建结果的 revision：

```bash
lyra-cli-ipc canvas node update --id <NEW_NODE_ID> --expected-revision <NEW_NODE_REVISION> --patch '{"content":"正文"}' --output json
```

通过对象输入创建：

```bash
lyra-cli-ipc canvas node create --input '{"type":"image","title":"封面","reference_object_ids":["<SOURCE_NODE_ID>"]}' --output json
```

将素材放到 Canvas：

```bash
lyra-cli-ipc canvas node create --asset-id <ASSET_UUID> --expected-asset-revision <ASSET_REVISION> --expected-canvas-revision <CANVAS_REVISION> --x 80 --y 120 --output json
```

可选 `--parent-id <PAGE_OR_FRAME_ID>`。基础 Node 类型为 `text`、`image`、`video`、`audio`、`document`、`frame`；Asset 还支持 `draft`。

## 更新、变换和删除

更新标题或文本正文：

```bash
lyra-cli-ipc canvas node update --id <NODE_ID> --expected-revision <NODE_REVISION> --patch '{"title":"新标题","content":"新正文"}' --output json
```

改变布局：

```bash
lyra-cli-ipc canvas node transform --id <NODE_ID> --expected-revision <NODE_REVISION> --x 160 --y 120 --width 640 --height 360 --rotation 10 --scale-x 1 --scale-y 1 --z-index 5 --output json
```

删除：

```bash
lyra-cli-ipc canvas node delete --id <NODE_ID> --expected-revision <NODE_REVISION> --dry-run --output json
```

```bash
lyra-cli-ipc canvas node delete --id <NODE_ID> --expected-revision <NODE_REVISION> --output json
```

## 移动、复制和 Frame

移动或重排多个 Node：

```bash
lyra-cli-ipc canvas node move --id <NODE_ID> --id <NODE_ID_2> --parent-id <PAGE_OR_FRAME_ID> --expected-canvas-revision <CANVAS_REVISION> --index 0 --output json
```

移动到 Frame 行布局：

```bash
lyra-cli-ipc canvas node move --id <NODE_ID> --parent-id <FRAME_ID> --expected-canvas-revision <CANVAS_REVISION> --row-index 1 --create-row --row-offset-x 24 --layouts '{"<NODE_ID>":{"x":0,"y":0,"width":320,"height":180,"rotation":0,"scale_x":1,"scale_y":1,"z_index":0}}' --output json
```

`--layouts` 只允许已选 Node，字段为 `x`、`y`、`width`、`height`、`rotation`、`scale_x`、`scale_y`、`z_index`。Frame 会按行重新排版子节点，所以写后必须 read 验证最终坐标。

复制：

```bash
lyra-cli-ipc canvas node duplicate --id <NODE_ID> --id <NODE_ID_2> --expected-canvas-revision <CANVAS_REVISION> --offset-x 32 --offset-y 32 --output json
```

若选择同时包含祖先 Frame 和其后代，只复制最外层选中根；以 `results[].source_node_id` 判断每个副本来源。

将至少两个同父节点组合为 Frame：

```bash
lyra-cli-ipc canvas node frame --id <NODE_ID> --id <NODE_ID_2> --expected-canvas-revision <CANVAS_REVISION> --label "Scene" --dry-run --output json
```

```bash
lyra-cli-ipc canvas node frame --id <NODE_ID> --id <NODE_ID_2> --expected-canvas-revision <CANVAS_REVISION> --label "Scene" --output json
```

解除 Frame：

```bash
lyra-cli-ipc canvas node unframe --id <FRAME_ID> --expected-canvas-revision <CANVAS_REVISION> --output json
```

## 错误码处理

- 进程 exit code：`0` 成功，`1` Canvas 校验/业务失败，`2` 命令或 IPC
  context 错误，`5` 超时，`6` 网络/传输失败。
- `canvas_cli_revision_conflict`：重新读取目标 Node。
- `canvas_cli_canvas_revision_conflict`：重新读取整个 Canvas。
- `canvas_cli_asset_revision_conflict`：重新获取 Asset 和 Canvas。
- `canvas_cli_cursor_stale`：丢弃 cursor，从第一页查询。
- `canvas_cli_asset_unavailable`：不要放置该素材。
- `canvas_cli_project_mismatch`：停止操作；当前 Session 不属于断言的项目。
- `COMMON_AGENT_CANVAS_RPC_ENDPOINT`、Session 或 capability 缺失：不要打印或
  手工补环境变量；确认是在活动 CommonAgent Session 中执行，重试一次
  `canvas capabilities` 后仍失败则停止。
