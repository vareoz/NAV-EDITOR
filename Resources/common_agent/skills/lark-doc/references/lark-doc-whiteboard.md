# lark-doc 画板处理指南（CommonAgent）

当前 CommonAgent 只内置 `lark-doc` / `lark-shared`，不内置 `lark-whiteboard` 或 SubAgent 画板编辑链路。因此画板能力仅限于通过 `docs +create` / `docs +update` 在文档中新增画板块。

## 支持范围

- 可以新增 `<whiteboard type="mermaid">...</whiteboard>`。
- 可以新增 `<whiteboard type="svg">完整自包含 SVG</whiteboard>`。
- 可以新增 `<whiteboard type="plantuml">...</whiteboard>`。
- 可以使用本地相对路径简写，例如 `<whiteboard type="svg" path="@diagram.svg"></whiteboard>`，由 CLI 写入前展开。

## 不支持范围

- 不查询、导出或修改已有画板内容。
- 不调用 `lark-whiteboard`。
- 不启动 SubAgent。
- 如果用户要求编辑已有画板，只能先用 `docs +fetch` 提取 `<whiteboard token="...">` 并说明当前 CommonAgent 未内置画板编辑能力。

## 写入示例

```xml
<whiteboard type="mermaid">
flowchart TD
  A[需求] --> B[方案]
  B --> C[落地]
</whiteboard>
```

```xml
<whiteboard type="svg">
  <svg viewBox="0 0 640 360" xmlns="http://www.w3.org/2000/svg">
    <rect x="32" y="32" width="576" height="296" rx="20" fill="#f7f8fa"/>
    <text x="64" y="96" font-size="28">文档图示</text>
  </svg>
</whiteboard>
```

## 校验

- Mermaid 内容必须是完整 Mermaid 语法。
- SVG 内容必须包含完整 `<svg>` 根节点和 `viewBox`，不要引用外部图片、脚本或远程资源。
- 复杂图如果无法用内联 Mermaid / SVG / PlantUML 表达，向用户说明当前 CommonAgent 只能新增文档画板块，不能进行独立画板编辑。
