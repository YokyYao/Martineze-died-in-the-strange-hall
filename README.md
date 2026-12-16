# 马丁内斯死在惊奇馆 · 巨人馆

**开发版 0.3.5　·　Apple 芯片 Mac　·　Unreal Engine 5.9**

## 下载 Mac 试玩版

**[下载标准版 · 一个 DMG 文件 · 1.90 GB](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/releases/download/v0.3.5/RainMuseum-0.3.5-Mac.dmg)**　｜　[查看完整版及全部附件](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/releases/tag/v0.3.5)

两版任选其一，都能离线玩序章「无名之客」和第一章「第二扇窗」，包含全部试玩场景、角色、手记、配音、配乐和举证复盘。无需安装开发工具或注册账号。

- **标准版**适合第一次试玩。只下载上面的一个文件。使用预录语音和内置问答，保持「本地 AI 对话」关闭即可。
- **AI 完整版**额外包含本地对话与语音生成模型，共 7.40 GB。请下载下面四个文件，保留原名，放在同一文件夹。确认四个都下载完成后，只双击第一个 `.dmg`，Mac 会自动读取其余分卷。

| AI 完整版 | 下载文件 |
| --- | --- |
| 1 / 4 · 打开这一份 | [RainMuseum-0.3.5-Mac-AI.dmg](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/releases/download/v0.3.5/RainMuseum-0.3.5-Mac-AI.dmg) |
| 2 / 4 | [RainMuseum-0.3.5-Mac-AI.002.dmgpart](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/releases/download/v0.3.5/RainMuseum-0.3.5-Mac-AI.002.dmgpart) |
| 3 / 4 | [RainMuseum-0.3.5-Mac-AI.003.dmgpart](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/releases/download/v0.3.5/RainMuseum-0.3.5-Mac-AI.003.dmgpart) |
| 4 / 4 | [RainMuseum-0.3.5-Mac-AI.004.dmgpart](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/releases/download/v0.3.5/RainMuseum-0.3.5-Mac-AI.004.dmgpart) |

### 安装与上手

1. 请使用 Apple 芯片 Mac。下载完成后，标准版建议再留 4 GB，AI 完整版再留 12 GB。
2. 打开安装盘后，把「巨人馆·Unreal」拖到右侧的「应用程序」文件夹，等待拷贝完成，再从访达推出安装盘。
3. 从「应用程序」打开游戏。开场结束后，面向窗边的恋人按 **T** 交谈，按 **E** 调查桌上的邀请函。

主程序最低系统为 macOS 14，部分可选 AI 组件要求 macOS 26.2 或更高版本。船上使用固定话题，清晨调查可以打字提问。AI 完整版按 **Esc** 进入「声音与画面 / 本地 AI」可启用模型。

当前测试包只有本地签名，尚未通过 Apple 公证。首次打开若遇安全提示，请先核实来源，查看安装盘里的《试玩指南》或 [Apple 官方说明](https://support.apple.com/zh-cn/102445)。需要核对文件完整性时可下载 [SHA-256 校验值](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/releases/download/v0.3.5/SHA256SUMS.txt)。

<details>
<summary>开发者专用 · 下载源码、编译游戏与安装本地模型</summary>

### 从源码运行需要什么？

已下载上方安装包的玩家可以跳过这一节。GitHub 的 Code → Download ZIP 和发布页的 Source code 均为源码，需要在 Mac 上编译一次。

| 你拿到的版本 | 需要安装 | 怎么启动 |
| --- | --- | --- |
| 用源码编译关卡 | **完整版 Xcode、Metal Toolchain、Epic Games Launcher 和 UE 5.9** | 双击 `试玩巨人馆.command` |
| 使用源码和本地 AI 模型 | 在上面基础上加 **arm64 版 Python 3.11**，再用脚本下载约 **5.71 GB** 的 AI 模型 | 先运行一次 `安装本地对话.command`，再启动游戏，按 Esc 进入「声音与画面 / 本地 AI」 |

角色、手部和建筑模型、动画、贴图、对白、塔的手记朗读、场景配乐和复盘音效都已包含。无需 Blender、Tripo、原模、剧本文件或付费 API。关闭 AI 也能调查、打字询问常见话题、举证和看完整复盘。

### 从 GitHub 源码启动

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

### 源码版可选安装 · 本地 AI 对话

已有带模型的独立版可以跳过安装，直接在游戏里打开开关。固定话题、八项物证出示和三次举证在关掉本地 AI 时也可使用。

1. 安装 [Python 3.11](https://www.python.org/downloads/macos/) 的 Apple 芯片版本。已有 Homebrew 也可运行 `brew install python@3.11`。
2. 双击根目录的 **安装本地对话.command**，或在仓库根目录运行 `bash 安装本地对话.command`。脚本会创建项目专用环境，安装依赖并下载模型。下载中断可以重新运行。除 5.71 GB 模型外，请为依赖和临时文件留出空间。
3. 安装完成后双击 **试玩巨人馆.command**。游戏默认关闭 AI，走动时按 **Esc → 声音与画面 / 本地 AI → 本地 AI 对话**，或与恋人交谈时在话题菜单按 **I** 开关。无需单独启动服务。

<details>
<summary>本地使用了哪些模型？</summary>

[对话模型](https://huggingface.co/mlx-community/Qwen3-4B-Instruct-2507-4bit)和[主要语音模型](https://huggingface.co/mlx-community/Qwen3-TTS-12Hz-1.7B-CustomVoice-8bit)使用 MLX。[备用语音](https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.1)使用 Kokoro。下载来源、固定版本和校验值见[模型清单](agent/model_files.json)。游戏运行时通过本机子进程通信，询问内容不发往云端，无需账号或 API 密钥。

恋人只能检索本阶段允许讲述的见闻。短问题会尝试双语朗读，即兴翻译可能不准确。主持人提取你说了哪些判断，游戏再核对证据、理由、矛盾和模型位置。关掉 AI 也能完成推理。

</details>

</details>

## 序章 · 无名之客

| 中心岛的八角馆 | 东行客船 |
| --- | --- |
| [![灯塔后的八角馆](Unreal/screens/octagon.png)](Unreal/screens/octagon.png) | [![开往巨人馆的客船](Unreal/screens/steamer.png)](Unreal/screens/steamer.png) |

新档从八角馆外的海面开始。旧报纸带出马丁内斯数周前的公告，塔决定回到这片海。管家递来书签。码头铃响，船长拉开八角馆的大门，招呼塔、恋人和节制去东岛。约 65 秒后，恋人抬头问你画得像不像码头，你就可以操作塔。旧档进入菜单后选「从序章开始」可观看开场，空格暂停，回车跳过。

左上角的怀表显示剧情时间。船上从 13:12 起算，游玩一秒走一秒，交谈和看表时也照常走。Esc 暂停菜单会停表，过场跳到下一时段时再按剧情校时。按 **Tab**，或按住 **Option** 点击怀表，放大后能读到表盘上的 day1、day2 或 day3。再按一次 Tab 或点击收起。已有船上书签时，「从序章开始」会先要求确认。确认后重置船上的进度，保留东岛和清晨手记。按 Esc 进入「章节选择」也能接续已保存的进度。

开场中塔、马丁内斯、管家、船长和恋人的英文对白采用 Seed Audio 1.5 预录。玩家接手后的船上问答、初访和手记主要用本地 Qwen3‑TTS 1.7B 预录。两个阶段的声线有差别。剧情配中英字幕。游玩时无需语音模型或云端账号。按 **Esc** 打开「声音与画面 / 本地 AI」，可分别调节配乐、环境音和对白。

1. 对准恋人按 **T**，可以选「我还以为是条船。」回应她，或问她为什么画这个码头。连续的上下句会自动讲完，问过的题目保留在原位并变灰。按 **E** 结束交谈。低头对准邀请函，按 **E** 阅读，再按 **E** 收起。
2. 从侧甲板绕去船头，和节制聊一句，再用望远镜看东岛。**G** 只转动视线。**N** 可回看九人的分船表和航行记录。报纸、行李舱、旧皮箱、海图、船长和舵轮都可额外探索。
3. 完成邀请函、恋人、节制和望远镜四项互动，在船头按 **回车** 前往东岛。想体验航行效果，可以在船尾看八角馆和尾流，走到前甲板对准黄铜望远镜按 **E**，用鼠标环视、滚轮变焦，再按 **E** 放下。乘缆车时可以移动鼠标看向窗外或同伴，用滚轮调节视野。八角馆在序章过场中展示，客轮和东岛的巨人馆可自由探索。

## 第一章 · 第二扇窗

昨夜，塔和恋人从窗外看进书房。清晨，两人站回同一个位置。为什么这一次，看到的东西变了？

你扮演塔，走进四间书房，调查现场的四个人和身边的物件。沿途有 22 处可以细看的地方，8 份手记可以出示给恋人，或带到能翻转的建筑模型前。主持人会追问你选择证据的理由。初访、夜查和清晨调查相互衔接，围绕同一处现场的三个疑点展开。没有倒计时。完成建筑复原后有可控制的慢镜头、手记与终场对白，凶手身份留在后续故事中。

![巨人馆的双扇门与塔的第一人称手部](Unreal/screens/gate.png)

## 第一次进馆

1. 缆车靠站后留意门前值守的人。按 **E** 开门，穿过中厅向左转，在第一间书房按 **T** 找节制交谈。等交卡结束，按 **回车** 离馆。先试门，再沿缆车站外廊看四扇窗。**E** 撑上窗台，再按 **E** 放下。清晨回到最后看过的那一扇。
2. 进入清晨调查后与恋人交谈，**T** 可以输入自己的问题。固定话题保持原样。用 **F** 出示手记后，再按 **E** 追问或 **T** 自由分析该件证物。船上的对话只提供事先配音的话题。
3. 面向可疑物品靠近调查。低处的东西要低头看。手记有英文朗读与中文字幕。杂物、私人物品也能翻看，未必能用于举证。
4. 拿到两份记录后按 **M**，选择两页尝试解释。可以先说其中一页证明了什么，再转动模型验证另一页。想回现场时可随时退出模型。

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

本机自动保存现场进度、已解锁手记、每组物证的草稿、已确认的推理及最近 24 轮完成的对话。选「继续游戏」接上次进度。航程、东岛探访和清晨调查分别保存。切换章节会保留其他章节的书签。确认重开清晨调查前，游戏会先将旧手记另存至存档里的 Backups 目录。开发工程和独立包各用自己的存档。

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
- **本地 AI 显示模型缺失**。源码用户在仓库目录执行 `bash 安装本地对话.command --check`。这一步只校验，不会下载。缺少文件时重新运行安装脚本。如果你安装的是标准版 DMG，改用本页上方的 AI 完整版即可，无需安装开发工具。
- **模型启动失败**。可先保持 AI 关闭。若 MLX 报告无法创建 Metal Shared Event，可用 `RAIN_JOBS=1 bash 安装本地对话.command --compat` 在工程内编译兼容库。需要 Xcode、网络和额外的编译空间，此步骤可选。
- **想自己打包**。根目录运行 `RAIN_CONFIG=Shipping RAIN_JOBS=1 RAIN_ACTOR=0 bash Unreal/package.sh` 输出 `tmp/ue/Packaged/Mac/RainMuseum.app`。本地临时签名供自己测试。若要嵌入已装好的 AI，可改成 `RAIN_ACTOR=1`。独立包嵌入 Python 依赖的流程在 Apple 芯片和 Miniforge Python 3.11 上验证过。
- **只想检查资源**。运行 `python3 test/chapter_assets.py` 和 `python3 test/memory_bank.py --audio`。使用 Python 3.11 即可，两项检查均不启动 UE 或加载模型。

</details>

## 内容和音频

[游戏代码](Unreal/RainMuseum/Source/RainMuseum)负责移动、物品、对话、模型和举证。[本地角色](agent)负责语义识别与对白。案情相关的[回归测试](test)含有剧透，建议通关后阅读。

[13 段场景配乐](Unreal/RainMuseum/Content/Archive/Sound)依据十首公版作品的老版乐谱摘编，使用 [VSCO 2 Community Edition 的 CC0 乐器采样](https://github.com/sgossner/VSCO-2-CE/blob/master/LICENSE)在本地渲染。[复盘混音](Unreal/RainMuseum/Content/Archive/Sound/mech1.uasset)还包括机械拟音。玩家开始问话、翻读手记或操作建筑模型后会听到相应的曲子。短暂打开又合上手记不会切歌。对白期间自动降低音乐音量，回到探索时原曲接着播放。

| 场景 | 乐谱选段 |
| --- | --- |
| 开场、发现现场与复盘 | 贝多芬[《科里奥兰序曲》Op.62](https://imslp.org/wiki/Coriolan%2C_Op.62_%28Beethoven%2C_Ludwig_van%29)，Breitkopf & Härtel 1862 年版 B.18 第 1–6 页 |
| 甲板、船舱和船上交谈 | 门德尔松[《威尼斯船歌》Op.19b 第 6 首](https://s9.imslp.org/files/imglnks/usimg/e/ea/IMSLP109642-PMLP02671-Mendelssohn_Werke_Breitkopf_Gregg_Serie_11_Band_4_MB_75_Op_19b_filter.pdf)，Rietz 编 Breitkopf & Härtel 19 世纪版 M.B.75 第 13 页。探索用开头与主旋律，问话用后段 |
| 缆车、返馆、夜巡、馆内问话 | 肖邦[《前奏曲》Op.28](https://s9.imslp.org/files/imglnks/usimg/3/3f/IMSLP254000-PMLP02344-39087013480829op28.pdf)，依次选第 4、20、2、6 首，Breitkopf & Härtel 1878 年版 |
| 初访、手记和室内搜证 | 萨蒂[《玄秘曲》](https://s9.imslp.org/files/imglnks/usimg/6/6b/IMSLP03007-Satie-Gnossiennes123orEd.pdf)第 1、2、3 首，Rouart, Lerolle & Cie 1913 年版 |
| 清晨 | 德彪西[《雪上足迹》](https://s9.imslp.org/files/imglnks/usimg/0/0c/IMSLP521885-PMLP2394-Debussy_Claude-Pr%C3%A9ludes_1er_Livre_Durand_7687_scan.pdf)开头四小节，Durand 1910 年版第 22 页 |
| 建筑模型和举证 | 巴赫[《平均律键盘曲集》第一卷 C 小调前奏曲 BWV 847](https://s9.imslp.org/files/imglnks/usimg/2/2b/IMSLP173661-PMLP05948-1.pdf)第 1–12 小节，Kroll 编 1866 年版第 6 页 |

环境声包含船舱、甲板、浪涌和雨声，望远镜、门卡、缆车踏板和舱门另有同步拟音。

游戏里用到的节制、三名守卫、恋人和塔均使用加工后的 Tripo 人物资产。客轮、八角馆、望远镜和皮箱以 Tripo 网格为基础。船身外板、索具、门廊、书厅和铜穹顶都在 Blender 里重新制作。可步行的甲板和客舱另有按尺度制作的结构，保留楼梯、移动门和道具交互。原剧本、原模、影视母版、第三方模型权重、引擎、编译产物及个人配置不随工程上传。

序章的海面由游戏实时计算，船头破浪、漂沫和船体升沉共用同一套波浪参数。工程中已带有材质和场景资源，试玩无需另装水体插件或下载模型。实现参考了 Epic 的 [Water Waves 说明](https://dev.epicgames.com/documentation/en-us/unreal-engine/simulating-waves-using-the-water-waves-asset-in-unreal-engine)。

序章使用的海天环境来自 Poly Haven 的 [Kloppenheim 01 Pure Sky](https://polyhaven.com/a/kloppenheim_01_puresky)。近岸与航道使用 [Coastal Cliff 01](https://polyhaven.com/a/coastal_cliff_01)、[02](https://polyhaven.com/a/coastal_cliff_02)、[04](https://polyhaven.com/a/coastal_cliff_04)、[Coast Rocks 02](https://polyhaven.com/a/coast_rocks_02)、[05](https://polyhaven.com/a/coast_rocks_05) 和 [Cliff Side](https://polyhaven.com/a/cliff_side)。石材、木料与金属采用 [Rock 01](https://polyhaven.com/a/rock_01)、[White Plaster Rough 01](https://polyhaven.com/a/white_plaster_rough_01)、[Plaster Stone Wall 02](https://polyhaven.com/a/plaster_stone_wall_02)、[Fine Grained Wood](https://polyhaven.com/a/fine_grained_wood) 和 [Rusty Metal Sheet](https://polyhaven.com/a/rusty_metal_sheet)。这些 Poly Haven 源资产按 [CC0](https://polyhaven.com/license) 提供。
