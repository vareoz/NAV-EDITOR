---
name: lark-doc
version: 2.0.0-commonagent
description: 飞书云文档（Docx / Wiki 文档）：读取、创建和编辑飞书文档正文。当用户给出文档 URL 或 token，或需要查看、写入、追加、替换、插入文档内容、插入或下载文档图片附件时使用。当前 CommonAgent 只内置飞书文档能力；文档中嵌入的表格、多维表格、IM、评论、Drive 权限等对象只提取 token 或说明边界，不下钻操作。
---

# 飞书云文档

用于读取、创建和编辑飞书 Docx / Wiki 文档正文。遇到 doubao.com 的 `/docx/` 或 `/wiki/` URL/token 也按路径和 token 路由到本 Skill，不要因为域名不是飞书而回退 WebFetch。

**身份：文档操作默认使用 `--as user`。** 直接执行 `lark-cli ...`；不要先用 `which lark-cli`、`command -v lark-cli` 等命令探测路径，native 打包环境已把 `lark-cli` 注册到 `PATH`。

```bash
# 读取正文
lark-cli docs +fetch --doc "文档URL或token" --doc-format markdown --as user

# 新建文档
lark-cli docs +create --content '<title>标题</title><p>正文</p>' --as user

# 追加到文档末尾
lark-cli docs +update --doc "文档URL或token" --command append --content '<p>新增内容</p>' --as user

# 精确替换文本
lark-cli docs +update --doc "文档URL或token" --command str_replace --pattern "旧文本" --content "新文本" --as user
```

## 前置条件

执行对应操作前必须先读取需要的 reference：

1. 所有认证、授权、身份、权限不足、scope 问题先加载 [`../lark-shared/SKILL.md`](../lark-shared/SKILL.md)。
2. 读取文档用 [`references/lark-doc-fetch.md`](references/lark-doc-fetch.md)。
3. 创建或编辑文档正文时，默认先读 [`references/lark-doc-xml.md`](references/lark-doc-xml.md) 和 [`references/style/lark-doc-style.md`](references/style/lark-doc-style.md)。用户明确要求 Markdown 或提供 Markdown 内容时，改读 [`references/lark-doc-md.md`](references/lark-doc-md.md)。
4. 从零创建文档时加读 [`references/lark-doc-create.md`](references/lark-doc-create.md) 和 [`references/style/lark-doc-create-workflow.md`](references/style/lark-doc-create-workflow.md)。
5. 编辑已有文档时加读 [`references/lark-doc-update.md`](references/lark-doc-update.md) 和 [`references/style/lark-doc-update-workflow.md`](references/style/lark-doc-update-workflow.md)。

## 快速决策

- 只读 / 摘要：用 `docs +fetch --doc "<url-or-token>" --doc-format markdown --as user`。
- 创建新文档：用 `docs +create`；默认 XML，Markdown 只在用户明确要求时使用。
- 追加整段内容：用 `docs +update --command append`。
- 明确旧文本到新文本：用 `docs +update --command str_replace`。
- 按位置插入、替换、移动 block：先按 `lark-doc-fetch.md` 获取 block id，再按 `lark-doc-update.md` 使用 `block_insert_after`、`block_replace`、`block_move_after` 等指令。
- `overwrite`、`block_delete`、资源删除等可能破坏已有内容的操作，必须先向用户说明影响范围并获得明确确认。
- 写入后用退出码 0 或返回 JSON 的 `ok == true` 判断成功；如果需要验证正文，再用 `docs +fetch` 局部读取。
- 如果返回 `need_user_authorization`、权限不足或 scope 相关错误，加载 `lark-shared` 并按错误 hint 中的真实 scope 走授权；写入命令不要把 scope 降级成 readonly。
- 如果文档内嵌 sheet、bitable、IM、评论、Drive 权限等非文档正文对象，只提取 token 或说明当前 CommonAgent 未内置对应能力；不要编造对其它飞书对象的操作结果。

## Shortcuts

| Shortcut | 说明 |
| --- | --- |
| [`+fetch`](references/lark-doc-fetch.md) | Fetch Lark document content |
| [`+create`](references/lark-doc-create.md) | Create a Lark document with XML / Markdown |
| [`+update`](references/lark-doc-update.md) | Update a Lark document with append / str_replace / block operations |
| [`+media-insert`](references/lark-doc-media-insert.md) | Insert a local image or file at the end of a Lark document |
| [`+media-download`](references/lark-doc-media-download.md) | Download document media or whiteboard thumbnail |
| [`+media-preview`](references/lark-doc-media-preview.md) | Preview document media |
| [`+resource-download` / `+resource-update` / `+resource-delete`](references/lark-doc-resource-cover.md) | Manage Docx cover image resources; update/delete require explicit confirmation |

## 不在本 Skill 范围

- 文档评论、Drive 文件权限、复制文档副本、文件夹管理。
- 电子表格、多维表格、IM 消息、日志、审批、日历等其它飞书业务对象的内部操作。
- 二维码授权展示；授权始终按 `lark-shared` 的 URL-only 状态机处理。
