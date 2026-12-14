# 马丁内斯死在惊奇馆 · 巨人馆

昨夜，塔和恋人隔着窗户看过一间书房。天亮后，两个人再看了一次。

这是一个第一人称建筑推理试玩关卡。你扮演塔，可以在馆里行走、检查实物、向恋人提问，再把两份手记和自己摆出的模型交给主持人。主持人会追问你的理由。试玩没有倒计时。

## 从零启动

本仓库提供 **Unreal Engine 5.9 源码工程**。以下步骤适用于 Apple 芯片 Mac。关卡、角色骨骼、动画、材质、环境声、对白和复盘配乐都已导入工程。基础试玩无需 Blender、Tripo、模型权重或付费 API。

1. 安装 [Xcode](https://developer.apple.com/xcode/)，打开一次完成初始化。在 Xcode 的 Settings → Locations 选择命令行工具，在 Components 核对 Metal Toolchain。
2. 根据 [Epic 的安装指南](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine) 安装 Epic Games Launcher，在 Unreal Engine → Library 安装 UE 5.9。工程在 Apple 芯片、UE 5.9.0 和 Xcode 27.2 上开发。
3. 下载[完整源码 ZIP](https://github.com/YokyYao/Martineze-died-in-the-strange-hall/archive/refs/heads/main.zip)并解压，或在终端运行下面三行。Git 下载保留可执行权限。
4. 双击仓库根目录的 **试玩巨人馆.command**，或在解压目录里运行 `bash 试玩巨人馆.command`。第一次启动会编译模块和着色器。窗口打开后，点进游戏即可操作。

```bash
git clone https://github.com/YokyYao/Martineze-died-in-the-strange-hall.git
cd Martineze-died-in-the-strange-hall
bash 试玩巨人馆.command
```

如果只想检查依赖，可用 `bash 试玩巨人馆.command --check`。非默认安装路径需要指定引擎根目录，例如 `UE_ROOT="/Volumes/Games/UE_5.9" bash 试玩巨人馆.command`。

## 怎么玩

| 想做的事 | 操作 |
| --- | --- |
| 进馆调查 | WASD 移动，鼠标环视，E 互动，F 手电，G 看向可调查的方向 |
| 与恋人交谈 | 靠近按 T，选话题或再按 T 打字。F 出示手记，J 回看对话 |
| 查阅手记 | N 打开，左右键翻页 |
| 尝试复原 | M 查看缩尺模型，Q 与 R 调整方向，数字键选择已记录的两份手记 |
| 举证 | E 打开笔录，T 陈述理由，J 翻证词，G 请求提示 |
| 回看当晚 | 完成举证后按 P，空格暂停，Esc 返回 |

首次游玩建议先听恋人怎么描述昨晚的见闻。手记中的记载和她亲眼看到的事情可以相互核对。无需先读代码或剧本。

## 常见问题

- **提示缺少游戏模块**。先运行 `bash 试玩巨人馆.command --build-only`，成功后再打开 [RainMuseum.uproject](Unreal/RainMuseum/RainMuseum.uproject)。编辑器里的关卡路径为 `/Game/Archive/Maps/EastIsland`，可用 Standalone Game 试玩。
- **找不到 Metal 编译器**。检查 `xcode-select -p` 是否指向完整 Xcode，再用 `xcrun --find metal` 检查组件。目录只有 CommandLineTools 时，回到 Xcode 的 Locations 选择完整版本。
- **只下载了 Source 目录**。地图和体验所需的模型在 [Content/Archive](Unreal/RainMuseum/Content/Archive)，请重新下载整个仓库。工程使用普通 Git 文件。
- **想自己打包**。在项目根目录运行 `RAIN_CONFIG=Shipping bash Unreal/package.sh`，输出位于 `tmp/ue/Packaged/Mac/RainMuseum.app`。此包使用本机临时签名，供本地测试。

## 内容和音频

[游戏代码](Unreal/RainMuseum/Source/RainMuseum)负责移动、物品、对话、模型和举证。[本地角色](agent)负责语义识别与对白。案情相关的[回归测试](test)含有剧透，建议通关后阅读。

[复盘混音](Unreal/RainMuseum/Content/Archive/Sound/mech1.uasset)包含自制机械拟音和贝多芬《科里奥兰序曲》Op. 62 的片段。音乐依据 [Breitkopf & Härtel 1862 年版 B.18](https://imslp.org/wiki/Coriolan%2C_Op.62_%28Beethoven%2C_Ludwig_van%29) 前六页摘编，在本地用 [Versilian Studios VSCO 2 Community Edition](https://versilian-studios.com/vsco-community/) 的 [CC0 采样](https://github.com/sgossner/VSCO-2-CE/blob/master/LICENSE)渲染。调查阶段保留雨、浪、脚步和人声。

仓库聚焦这一个可玩关卡。原剧本、原模、影视母版、第三方模型权重、引擎、编译产物及个人配置不随工程上传。
