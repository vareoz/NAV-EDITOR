---
name: media-preprocess-cli
description: Use when the user requests speech recognition, transcription, or spoken text with timestamps from selected local audio or video, including batch ASR and querying, waiting for, or cancelling MPCli ASR jobs.
---

# MPCli ASR

通过当前 CommonAgent Session 的 Bash 调用 `lyra-cli-ipc mp asr`，识别用户选择的本地音视频，返回文本、时间戳和结果文件。`mp` 表示素材预处理，当前仅支持 ASR 与作业控制。

“本地 ASR”指客户端完成音频预处理、上传和 ASR 服务调用，模型仍在云端运行。无需单独上传素材；本 Skill 不提供独立转码上传/FileRef、VLM、添加字幕或时间线编辑能力，不创建工作区、导入或交付草稿。

## 运行条件

- 使用配套的 MPCli ASR Native 实现和 CLI；只更新脚本不能让旧客户端获得该能力。在已登录、对应 Native 会话窗口保持可见的 CommonAgent 对话中执行。关闭窗口或切换会话可能使任务上下文失效。
- 输入必须是用户实际选择、Native 可读取的本地音频或含音轨视频。只识别完整素材，自动探测类型、时长和语言；不接受 URL、VID、UNC 网络路径、segment ID、material ID、图片、空文件或无音轨视频。
- Host 自动注入会话身份和 IPC 信息。不要读取、构造或转发 `COMMON_AGENT_*`、Native token、socket 或内部 `--request-json`。普通终端能找到 CLI 不代表具备有效会话。
- 若能力不可用或调用失败，报告实际原因；不要改走导入草稿、编辑时间线或其他 ASR 命令来替代本次请求。

## 快速开始

先核对本机帮助和输入结构；以下两条命令在 CLI 本地返回，不连接 Native：

```bash
lyra-cli-ipc mp asr --help
lyra-cli-ipc mp asr schema
```

将示例路径替换为真实选中素材，为本次逻辑请求设置幂等键，再执行：

```bash
lyra-cli-ipc mp asr --input "C:/media/input.mp4" --idempotency-key "asr-input-request-001" --wait --timeout 600s
```

单文件自动使用 `task_id=item-1`。不传 `--wait` 时仅提交并返回当前作业快照；拿到真实 `result.job_id` 后查询或等待。不要把示例路径、幂等键或作业 ID 当作实际运行结果。

## 参数与批量输入

| 参数 | 规则 |
| --- | --- |
| `--input PATH` | 单素材；与 `--manifest` 二选一，相对路径按 CLI 当前目录解析。 |
| `--manifest FILE` | 批量 JSON 清单，1–20 项、最多 1 MiB；素材相对路径按清单所在目录解析。 |
| `--idempotency-key KEY` | 提交必填；1–128 个字符，无控制字符或首尾空白。不同逻辑请求使用不同键，重试保留原键。 |
| `--wait` | 等待作业终态，不接受参数值。 |
| `--timeout 600s` | 仅与提交的 `--wait` 或 `task wait` 一起使用。默认 600 秒，必须大于 0、最多 1800 秒；支持 `ms`、`s`、`m`，无单位按秒。 |

批量时，先将下面结构写入实际 JSON 文件，再传给 `--manifest`。顶层只能有 `items`，每项只能有 `task_id` 和 `source_path`：

```json
{
  "items": [
    { "task_id": "video-a", "source_path": "C:/media/a.mp4" },
    { "task_id": "audio-b", "source_path": "./audio/b.wav" }
  ]
}
```

```bash
lyra-cli-ipc mp asr --manifest "C:/media/asr-items.json" --idempotency-key "asr-batch-request-001" --wait --timeout 600s
```

`task_id` 在批内唯一，1–128 个字符，无控制字符或首尾空白。上例的相对素材路径解析为 `C:/media/audio/b.wav`。Native 创建作业前校验全部输入；任一素材校验失败会拒绝整批，不会只提交有效子集。修正素材后再提交，不要静默遗漏用户选中的文件。

不支持 `--preset`、`--media-type`、`--language`、`--concurrency`、`--max-attempts`、`--overwrite`、自定义输出路径或识别区间。不要混用 `media asr batch` 的 `--path-item`、`--segment-item`、`--material-item`，也不要传草稿或时间线上下文参数。

## 作业控制与重试

使用响应中的真实 `job_id` 替换占位符：

```bash
lyra-cli-ipc mp asr task status "<job_id>"
lyra-cli-ipc mp asr task wait "<job_id>" --timeout 600s
lyra-cli-ipc mp asr task cancel "<job_id>"
lyra-cli-ipc mp asr task list --limit 20
```

- 优先用 `task wait` 等待，避免频繁轮询。`task list` 的 `--limit` 默认 20、范围 1–100；返回 `result.jobs` 摘要，不含转写正文。
- `WAIT_TIMEOUT` 只结束本次等待，Job 继续运行；保留 `job_id` 再次查询或等待。Job 另有从创建起计算的 20 分钟执行上限，包含排队；触发 `EXECUTION_TIMEOUT` 后取消未完成任务，调大等待时间不会延长此上限。
- 用户要求停止时调用 `task cancel`，再查询确认终态。`ok=true` 只表示取消请求成功，不能据此宣布所有素材已取消。
- 同一有效会话、相同幂等键和输入指纹复用同一 Job；指纹包含素材顺序、`task_id`、规范化路径、文件大小及修改时间。同键改输入返回 `IDEMPOTENCY_CONFLICT`。
- 原 Job 已失败时，相同键仍返回原失败 Job，不会重跑。确认需要重新执行后使用新键；素材或任务内容改变也属于新请求。幂等去重与 ASR 结果缓存不同，新 Job 仍可能命中缓存。
- IPC 断开不代表后台未执行：有 `job_id` 时先查询原作业；没有时，在原有效会话中用原幂等键和原输入重试，保持素材顺序和 `task_id` 不变。不要盲目换键重复识别。
- 查询和幂等记录限原有效会话；Native 重启、会话失效或旧 Job 被最多 32 条历史淘汰后，不保证能恢复原任务。

## 读取和交付结果

读取 stdout JSON 信封 `{ "ok": true, "result": {}, "error": null }`，同时检查退出码：成功为 0，`WAIT_TIMEOUT` 为 124，其他失败为 1。错误的 `error` 包含 `code`、`message`，`result` 仍可能保留作业快照和成功项。

1. 提交回执、查询或取消的 `ok=true` 不代表识别成功。交付前确认 `result.terminal=true`，逐项检查 `state=finished`、`error=null` 和识别内容。部分失败时保留成功项，明确列出失败项，不能把整个批次报告为成功。
2. `items[].asr.text` 是识别文本；`asr.utterances` 保留服务返回的句子、词级时间戳等结构。时间戳为毫秒、相对于原素材起点，不是时间线位置。成功项 `asr.is_silence=true` 表示未识别到语音，可以返回空文本，不属于失败。
3. `items[].result_path` 指向完整 **ASR 对象** JSON，不是 Job 信封。完整对象超过 256 KiB 时，内联 `asr.truncated=true`，只含最长 4096 字符的文本预览等摘要；必须读取结果文件后再交付全文和全部时间戳。读取失败应明确说明，不能把预览当全文。
4. 结果文件是临时产物，Native 正常退出或 Job 被淘汰时会清理；需要长期保留时及时复制到当前工作区，不要承诺稍后仍可读取。
5. 回复至少包含实际 `job_id`、各项 `task_id/state/cache_hit`、识别文本或结果文件路径。用户要完整文本时按上述规则读取全文；失败则附实际错误码和原因，不编造结果。

`items[].cache_hit` 表示命中端上 ASR 结果缓存，命中时跳过转码、上传和 ASR 网络请求；未命中则由 Native 自动执行这些步骤。Job 顶层 `cache_hit=true` 要求全部素材成功且全部命中。不要与 ASR payload 的 `hit_cache` 混淆。

状态包括 `pending`、`running`、`canceling`、`finished`、`failed`、`canceled`；`progress` 在单素材项内，没有 Job 顶层聚合进度，也没有 `partial_success` 状态。

## 常见失败处理

| 错误 | 处理 |
| --- | --- |
| `invalid_request` / `INVALID_ARGUMENT` | 核对本机帮助、互斥输入、幂等键和清单结构，不套用其他 CLI 参数。 |
| `AUTH_REQUIRED` | 提示用户登录并打开匹配的 Native 会话窗口，在对应会话执行；不要自行拼接身份信息。 |
| `INVALID_SOURCE` / `NO_AUDIO_STREAM` / `UNSUPPORTED_SOURCE` | 核对实际选中的本地文件，必要时重新选择；不编造路径或静默跳过。 |
| `BUSY` / `QUEUE_FULL` | 先查询已有作业，等待释放后以原键和原输入重试，避免连续重复提交。 |
| `PROCESSING_FAILED` / `ASR_FAILED` | 检查 `items[].error`、`native_code` 和消息；保留成功项，再决定是否重新执行失败素材。 |
| `CANCELED` / `JOB_NOT_FOUND` | 核对终态、原会话和真实 ID；任务可能已取消、过期或不属于当前会话。 |
| `INVALID_RESPONSE` / IPC 断开 | 按上述断连恢复流程查询或重试，不能认定任务未执行。 |
| `ASR_UNAVAILABLE` / `SERVICE_STOPPED` | 确认配套客户端能力和会话状态；报告不可用，不改成编辑操作。 |
