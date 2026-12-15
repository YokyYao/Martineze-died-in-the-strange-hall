# 马丁内斯死在惊奇馆 · 巨人馆

**开发版 0.2.0　·　Apple 芯片 Mac　·　Unreal Engine 5.9**

## 要装什么才能玩？

GitHub 提供可编译的游戏工程。下载源码 ZIP 后，需要在 Mac 上编译一次。仓库没有打包好的 `.app`，当前只提供 Apple 芯片 Mac 的启动脚本。

| 你拿到的版本 | 需要安装 | 怎么启动 |
| --- | --- | --- |
| 从 GitHub 下载，先玩关卡 | **完整版 Xcode、Metal Toolchain、Epic Games Launcher 和 UE 5.9** | 双击 `试玩巨人馆.command` |
| 从 GitHub 下载，还想和恋人自由聊天 | 在上面基础上加 **arm64 版 Python 3.11**，再用脚本下载约 **5.71 GB** 的 AI 模型 | 先运行一次 `安装本地对话.command`，再启动游戏，按 Esc 进入「声音与画面 / 本地 AI」 |
| 已经拿到带模型的 Mac 独立版 | 无需另装 UE、Xcode 或 Python | 双击 `巨人馆·Unreal.app` |

**建议先玩基础版。** 角色、手部和建筑模型、动画、贴图、对白、塔的手记朗读和复盘配乐都已包含。无需 Blender、Tripo、原模、剧本文件或付费 API。关闭 AI 也能调查、打字询问常见话题、举证和看完整复盘。

## 从 GitHub 启动

1. 安装 [完整版 Xcode](https://developer.apple.com/xcode/)。打开一次，按提示完成初始化。在 **Xcode → Settings → Locations** 选好 Command Line Tools，在 **Components** 安装 **Metal Toolchain**。
2. 按 [Epic 安装指南](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine) 安装并登录 Epic Games Launcher。在 **Unreal Engine → Library** 安装 **UE 5.9**。本项目开发环境为 UE 5.9.0 和 Xcode 27.2。
3. [下载完整工程 ZIP](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/archive/refs/heads/main.zip)，解压整个文件夹，保留 `Unreal`、`agent` 等目录。
4. 双击根目录的 **试玩巨人馆.command**。首次启动会编译游戏模块和着色器，等游戏窗口出现后点一下窗口即可操作。

如果双击脚本无法启动，在终端输入 `cd `（保留空格），把解压后的文件夹拖进终端，按回车，再运行以下命令。

```bash
bash 试玩巨人馆.command
```

<details>
<summary>用 Git 下载或把 UE 装在了其他目录</summary>

```bash
git clone https://github.com/YokyYao/Martineze-died-in-the-strange-hall.git
cd Martineze-died-in-the-strange-hall
bash 试玩巨人馆.command
```

启动脚本默认在 `/Users/Shared/Epic Games/UE_5.9` 查找引擎。自定义路径请替换下面的目录。

```bash
UE_ROOT="/Volumes/Games/UE_5.9" bash 试玩巨人馆.command
```

</details>

## 可选安装 · 本地 AI 对话

已有带模型的独立版可以跳过安装，直接在游戏里打开开关。固定话题、八项物证出示和三次举证在关掉本地 AI 时也可使用。

1. 安装 [Python 3.11](https://www.python.org/downloads/macos/) 的 Apple 芯片版本。已有 Homebrew 也可运行 `brew install python@3.11`。
2. 双击根目录的 **安装本地对话.command**，或在仓库根目录运行 `bash 安装本地对话.command`。脚本会创建项目专用环境，安装依赖并下载模型。下载中断可以重新运行。除 5.71 GB 模型外，请为依赖和临时文件留出空间。
3. 安装完成后双击 **试玩巨人馆.command**。游戏默认关闭 AI，走动时按 **Esc → 声音与画面 / 本地 AI → 本地 AI 对话**，或与恋人交谈时在话题菜单按 **I** 开关。无需单独启动服务。

<details>
<summary>本地使用了哪些模型？</summary>

[对话模型](https://huggingface.co/mlx-community/Qwen3-4B-Instruct-2507-4bit)和[主要语音模型](https://huggingface.co/mlx-community/Qwen3-TTS-12Hz-1.7B-CustomVoice-8bit)使用 MLX。[备用语音](https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.1)使用 Kokoro。下载来源、固定版本和校验值见[模型清单](agent/model_files.json)。游戏运行时通过本机子进程通信，询问内容不发往云端，无需账号或 API 密钥。

恋人只能检索本阶段允许讲述的见闻。短问题会尝试双语朗读，即兴翻译可能不准确。主持人提取你说了哪些判断，游戏再核对证据、理由、矛盾和模型位置。关掉 AI 也能完成推理。

</details>

## 第一章 · 第二扇窗

昨夜，塔和恋人从窗外看进书房。清晨，两人站回同一个位置。为什么这一次，看到的东西变了？

你扮演塔，走进四间书房，调查现场的四个人和身边的物件。沿途有 22 处可以细看的地方，8 份手记可以出示给恋人，或带到能翻转的建筑模型前。主持人会追问你选择证据的理由。本次试玩从短片直接进入巨人馆，围绕同一处现场的三个疑点展开。没有倒计时，体验目标约 15 至 25 分钟。完成建筑复原后有可控制的慢镜头、手记与终场对白，凶手身份留在后续故事中。

![巨人馆的双扇门与塔的第一人称手部](Unreal/screens/gate.png)

## 第一次进馆

1. 开场约 52 秒，空格暂停，回车跳过。走到门前，出现提示按 **E**。进馆后先听恋人说完，再走近、面向她按 **T**。可以问她「你昨晚觉得哪里不太对劲？」。
2. 面向可疑物品靠近调查。低处的东西要低头看。手记有英文朗读与中文字幕。杂物、私人物品也能翻看，未必能用于举证。
3. 拿到两份记录后按 **M**，选择两页尝试解释。可以先说其中一页证明了什么，再转动模型验证另一页。想回现场时可随时退出模型。

| 调查 | 操作 |
| --- | --- |
| 行走和观察 | WASD 行走，Shift 快走，鼠标环视，右键聚焦，F 手电，G 看向调查方向 |
| 和恋人交流 | 靠近按 T，选话题或再按 T 打字。Enter 发送，空格跳过一句，F 出示手记，J 回看对话 |
| 开关本地 AI | 在交谈选项页按 I，或在走动时按 Esc 进入「声音与画面 / 本地 AI」 |
| 查阅手记 | N 打开，← → 翻页，空格暂停或继续，T 重听，Esc 返回 |
| 复原现场 | M 打开模型，Q / R 转动，数字 1 至 8 选择已记录的两页。观察条件满足后可按空格切换窗外视角 |
| 举证 | E 打开笔录，T 输入，Enter 发送，Shift + Enter 换行。J 翻证词，G 听追问，核对后按 E 确认 |
| 输入途中 | 可直接点画面上的按钮，或按 Ctrl + J 看证词，Ctrl + G 要提示，Ctrl + Q / R 转模型，Ctrl + 1 至 8 换证据，Tab 暂存并切换输入焦点 |
| 保存推理 | 打字时按 Esc 直接返回模型，按 E 再进入，T 续写。不同手记组合分别保存，姿态和机关位置会重新核对 |
| 结案复盘 | 点击「回看当夜」或按 P。空格暂停，← → 前后半秒，按住 Shift 前后两秒。1 自动镜头，6 剖面，7 窗外。播完自动翻到三页复盘手记，N 可以提前阅读 |
| 继续查阅 | 复原成功后，在模型前按 B 重读复盘手记。K 进入终场。回到现场后，B 仍是昨夜的缆车 |
| 暂停和退出 | 走动时按 Esc，可以调设置、返回主菜单或点「退出游戏」。在对话、物件或模型里先按 Esc 回到现场 |

本机自动保存现场进度、已解锁手记、每组物证的草稿、已确认的推理及最近 24 轮完成的对话。启动后选「继续调查」接着玩。存档只保留一轮主进度，确认「从头开始」并进入新现场后才替换。开发工程和独立包各用自己的存档。

| 向恋人出示物证 | 塔的手记 |
| --- | --- |
| [![追问](Unreal/screens/witness.png)](Unreal/screens/witness.png) | [![手记](Unreal/screens/field.png)](Unreal/screens/field.png) |

<details>
<summary>查看建筑模型和可翻找的角落（含解谜提示）</summary>

![转动复原台上的巨人馆](Unreal/screens/desk.png)

![第一人称在杂物箱中翻找](Unreal/screens/case.jpg)

</details>

<details>
<summary>启动故障排查和开发者打包说明</summary>

如果只想检测 UE、Xcode 和关键资源，可运行 `bash 试玩巨人馆.command --check`。

- **提示缺少游戏模块**。先运行 `bash 试玩巨人馆.command --build-only`，成功后再打开 [RainMuseum.uproject](Unreal/RainMuseum/RainMuseum.uproject)。编辑器里的关卡路径为 `/Game/Archive/Maps/EastIsland`，可用 Standalone Game 试玩。
- **找不到 Metal 编译器**。检查 `xcode-select -p` 是否指向完整 Xcode，再用 `xcrun --find metal` 检查组件。目录只有 CommandLineTools 时，回到 Xcode 的 Locations 选择完整版本。
- **只下载了 Source 目录**。地图和体验所需的模型在 [Content/Archive](Unreal/RainMuseum/Content/Archive)，请重新下载整个仓库。工程使用普通 Git 文件。
- **本地 AI 显示模型缺失**。在仓库目录执行 `bash 安装本地对话.command --check`。这一步只校验，不会下载。缺少文件时重新运行安装脚本。基础包未内置模型时，请从源码入口运行，或重新打包。
- **模型启动失败**。可先保持 AI 关闭。若 MLX 报告无法创建 Metal Shared Event，可用 `RAIN_JOBS=1 bash 安装本地对话.command --compat` 在工程内编译兼容库。需要 Xcode、网络和额外的编译空间，此步骤可选。
- **想自己打包**。根目录运行 `RAIN_CONFIG=Shipping RAIN_JOBS=1 RAIN_ACTOR=0 bash Unreal/package.sh` 输出 `tmp/ue/Packaged/Mac/RainMuseum.app`。本地临时签名供自己测试。若要嵌入已装好的 AI，可改成 `RAIN_ACTOR=1`。独立包嵌入 Python 依赖的流程在 Apple 芯片和 Miniforge Python 3.11 上验证过。
- **只想检查资源**。运行 `python3 test/chapter_assets.py` 和 `python3 test/memory_bank.py --audio`。使用 Python 3.11 即可，两项检查均不启动 UE 或加载模型。

</details>

## 内容和音频

[游戏代码](Unreal/RainMuseum/Source/RainMuseum)负责移动、物品、对话、模型和举证。[本地角色](agent)负责语义识别与对白。案情相关的[回归测试](test)含有剧透，建议通关后阅读。

[复盘混音](Unreal/RainMuseum/Content/Archive/Sound/mech1.uasset)包含自制机械拟音和贝多芬《科里奥兰序曲》Op. 62 的片段。音乐依据 [Breitkopf & Härtel 1862 年版 B.18](https://imslp.org/wiki/Coriolan%2C_Op.62_%28Beethoven%2C_Ludwig_van%29) 前六页摘编，在本地用 [Versilian Studios VSCO 2 Community Edition](https://versilian-studios.com/vsco-community/) 的 [CC0 采样](https://github.com/sgossner/VSCO-2-CE/blob/master/LICENSE)渲染。调查阶段保留雨、浪、脚步和人声。

游戏里用到的节制、三名守卫、恋人和塔均使用加工后的 Tripo 人物资产。仓库聚焦这一个可玩关卡。原剧本、原模、影视母版、第三方模型权重、引擎、编译产物及个人配置不随工程上传。
