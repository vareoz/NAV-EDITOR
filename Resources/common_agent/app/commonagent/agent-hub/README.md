# Agent Hub 启动素材

- `loading.webp`：保留给 Native QRC 使用的原始 60 × 60、120 帧透明循环动效。Web 聊天 Thinking 使用 `BizScene/EditorScene/Agent/resources/editpilot_loading.webp` 的模块导入产物；Web 组包排除本目录中的重复动图副本，保留带哈希的聊天资源。
- `loading-glow.png`：设计提供的原始 400 × 400 透明静态切图；Web 启动页、模式切换 loading 和 Native QML 共用，均按 200 × 200 逻辑像素显示。保留原图透明度，不额外添加滤镜。

Native 通过 `common_agent_loading.qrc` 引用同一目录中的素材；更换素材后需要重新构建 Native 资源及 Web 包。

启动交接的布局依据实验组 2 的位置跳变反馈统一：Native、HTML bootstrap 和模式切换加载态使用 180px 的定位容器，容器中心位于内容区中心下方 14px。200px artwork 从容器顶部开始，文案从顶部 160px 开始，单行行高为 20px；球心因此固定在内容区中心下方 24px，文案顶部在中心下方 84px。长译文向下换行，不推动球心。加载失败时恢复按错误文案及重试按钮内容居中。

主页面在布局稳定后才提交导航，并通过 `agentHubLoadingWidth/Height` 把此时的内容区尺寸交给 HTML 首帧。CEF 尚未处理原生 resize 时，bootstrap 按该尺寸排布；实际视口发生尺寸更新后改回跟随视口。调试文案色通过启动提示及首屏诊断样式接续，后续仍由现有 i18n 诊断状态接管。

bootstrap 外层按 Native 内容区的物理左上角定位，避免 RTL 在旧视口比内容区更宽时改变坐标原点；内部文字继续遵循文档方向。
