# 第三方组件与授权声明（NOTICE）

Laolong GTALauncher
Copyright (C) 2026 long-bili
SPDX-License-Identifier: GPL-3.0-or-later

本程序以 **GNU General Public License v3.0 or later** 发布，完整条款见 [`LICENSE`](LICENSE)。
本文件列出随源码或二进制一同分发、或在其基础上构建的第三方组件。

---

## 1. 运行时与目标项目

| 组件 | 用途 | 授权 | 链接 |
|---|---|---|---|
| **LarpCity / larp** | 本启动器所管理的兼容层（不随本仓库分发） | GPL-3.0-or-later | https://github.com/larpcity/larp |
| **Microsoft Edge WebView2** | 界面渲染（系统组件，不随程序分发） | Microsoft 软件许可条款 | https://developer.microsoft.com/microsoft-edge/webview2/ |

> 本程序不包含任何游戏文件、游戏代码或素材。运行游戏需要你自备游戏本体与 Larp 运行时。

## 2. 编译进程序的第三方代码与素材

| 组件 | 版本 | 用途 | 授权 | 许可全文 |
|---|---|---|---|---|
| **Microsoft.Web.WebView2 SDK** | 1.0.4370.26 | WebView2 头文件与静态 Loader | Microsoft SDK 许可（允许随应用再分发） | https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.4370.26 |
| **nlohmann/json** | 3.11.3 | C++ JSON（界面与内核的消息桥） | MIT | [`licenses/MIT-nlohmann-json.txt`](licenses/MIT-nlohmann-json.txt) |
| **Material Symbols Outlined** | v391 | 界面图标字体 | Apache-2.0 | [`licenses/Apache-2.0.txt`](licenses/Apache-2.0.txt) |
| **Roboto Flex** | v31（latin 子集） | 界面字体 | SIL Open Font License 1.1 | [`licenses/OFL-1.1.txt`](licenses/OFL-1.1.txt) |
| **Material Design 3** | — | 设计规范（非代码） | 规范文本，见官网 | https://m3.material.io/ |

字体与图标字体的版权归 Google LLC 及其贡献者所有；Roboto Flex 的版权声明为
“Copyright 2011 The Roboto Flex Project Authors (https://github.com/googlefonts/roboto-flex)”。

## 3. 数据来源

- `laolong/public/schema/settings.json` 中的设置键、取值范围与中文名称/说明，取自
  LarpCity/larp 仓库的 `crates/larp-game/src/settings.rs` 与 `locales/zh-CN.json`（GPL-3.0-or-later）。
- `laolong/public/schema/env.json` 中的环境变量表，整理自 LarpCity/larp 的
  `docs/environment-variables.md`（GPL-3.0-or-later）。

由于上述内容来源于 GPL-3.0-or-later 项目，本程序整体同样以 GPL-3.0-or-later 发布。

## 4. 上游致谢

LarpCity 建立在多个开源项目之上，本启动器同样受益于它们：

- **CNF (`larp`)** — 原始兼容层基线
- **VIctory** by Marvisak 及贡献者
- **Darner** by tyr0nsur 及贡献者
- **XCL** by ivall（行为参考）
- LarpCity 社区的所有贡献者与测试者
