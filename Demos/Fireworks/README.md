# Fireworks

Gear Engine 的烟花示例，移植自 Caleb Miller 的 [Firework Simulator v2](https://codepen.io/MillerTime/pen/XgpNwb)。

## 来源与署名

- 原作者：Caleb Miller（CodePen: [MillerTime](https://codepen.io/MillerTime)）
- 原作品：Firework Simulator v2
- 原地址：https://codepen.io/MillerTime/pen/XgpNwb
- 早期版本：https://codepen.io/MillerTime/pen/BVvPdB
- Gear Engine 移植：基于原版 JavaScript 逻辑改写为 C++/D3D12，并使用 Gear Engine 的 `PrimitiveBatch`、渲染纹理、着色器与资源状态系统实现。

原版源码中未找到明确的许可证声明。原作品的版权仍归原作者所有；本移植版本仅作署名说明，不代表获得了额外授权。如需再分发或商用，请先向原作者确认许可条款。

## 与可视效果相关的主要移植内容

- 粒子物理、空气阻力、重力、寿命与发光闪烁逻辑、随机调色板；
- 各类 Shell 的配置概率、双色/第二色/glitter/strobe/pistil/streamer 等效果；
- 发射轨迹、拖尾的 source-over 黑色衰减、星体/火花的 `lighten` 混合、白色拖影 overlay、`BurstFlash` 爆炸闪光；
- 自动发射序列（Random、Two Random、Triple、Pyramid、Small Barrage、Finale），并在 ImGui 窗口中提供参数调节。

## 未移植内容

以下内容来自原版，但当前示例没有完整移植：

- **音效系统**：原版的 `soundManager`、音频预加载以及 lift / burst / crackle 等音效；
- **完整配置面板**：原版可切换的弹种选择、天空光照（None / Dim / Normal）、长曝光 `longExposure`、缩放 `scaleFactor` 等配置；
- **画质档位切换**：当前固定按高画质参数运行，不支持 Low / Normal / High 实时切换；
- **部分页面交互与状态**：暂停/菜单、速度条、帮助弹窗、全屏、配置持久化等 Web/CodePen 页面交互；
- **原始 Web 音频与页面资源**：不包含原版的音频文件、HTML/CSS 页面和 CodePen 相关脚本；原版 JS 参考源码也未包含在本目录中。
