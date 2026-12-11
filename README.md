<div align="center">

## 基于 ARM-Linux 的端云协同多模态智能交互终端


[![Qt](https://img.shields.io/badge/Qt-5.15-41CD52?logo=qt&logoColor=white)](https://www.qt.io/)  [![C](https://img.shields.io/badge/C-99-A8B9CC?logo=c&logoColor=white)](https://en.wikipedia.org/wiki/C99)   [![Platform](https://img.shields.io/badge/Platform-ARM%20Linux-orange)](https://www.arm.com/) 
</div>

---

## 📖 项目简介

本项目基于 **正点原子 IMX6ULL（ARM 架构）** 边缘计算节点，从零构建的一款面向工业控制与智能消费场景的多模态交互终端。

项目采用 **前后端分离** 的工业级应用架构：前端基于 **Qt/C++** 开发 HMI 触控交互界面，后端使用 **纯 C** 实现边缘数据采集与通信网关。两者通过 **UNIX Domain Socket** 实现高可靠的数据交互与状态同步，具备极强的容错性与稳定性。

---

## 🏗️ 工业级架构设计

| 模块 | 技术栈 | 工程职责 |
| :--- | :--- | :--- |
| **HMI 前端** | Qt5 / C++ | 工业触控界面渲染、无边框 UI、虚拟软键盘、配置热更新下发 |
| **边缘网关** | C99 / libcurl / cJSON | 底层硬件数据采集（ALSA）、云端协议对接、状态机守护 |
| **通信总线** | UNIX Socket | 自定义私有应用层协议（防粘包/半包），毫秒级 IPC 通信 |

---

## ✨ 核心特性与工程亮点

- 🛡️ **高可靠多进程守护**：前端通过 `QProcess` 与 Linux 管道实现底层网关的生命周期管控与实时日志捕获。确保 HMI 界面异常或重启时，底层硬件采集与云端上报数据流不发生断流。
- 🔗 **高可靠 IPC 协议设计**：摒弃原生字符串拼接，通过定义严谨的帧结构（以 `\n` 为分隔符）彻底解决流式 Socket 传输中的**粘包/半包**问题；配合心跳保活机制实现断线自动重连。
- 🔐 **系统级安全与热更新**：摒弃敏感信息硬编码，实现 API 密钥从 HMI 界面到 C 网关内存的动态下发（Zero-Restart 热更新），保障设备部署安全性。
- 📊 **全链路状态追溯**：底层硬件网关状态、云端 API 响应、UI 操作动作均通过全局日志审计系统实时落盘并可视化展示。
- 🖥️ **面向嵌入式环境的 HMI**：纯代码手写防误触虚拟软键盘，重写底层 `paintEvent` 实现全屏无边框自适应渲染，完美适配工业触摸屏。
- 🌐 **全链路云端协同**：稳定对接百度 ASR/TTS 与智谱 LLM API，内置 Token 鉴权缓存、复杂 JSON 解析与弱网超时重试容错机制。

---

## 🚀 编译与部署指南

### 1. HMI 前端（Qt）
1. 安装 **Qt 5.15** 及 C++ 编译器。
2. 克隆仓库：
   ```bash
   git clone https://github.com/你的用户名/你的仓库名.git
   ```
3. 使用 **Qt Creator** 打开 `.pro` 文件，选择对应架构（x86 或 ARM）直接构建。

### 2. 边缘网关（C）
1. 确保已安装交叉编译链（如 `arm-linux-gnueabihf-gcc`）。
2. 进入 `src/` 目录，执行：
   ```bash
   make clean && make
   ```

---

## 🔑 运行配置说明（重要）

> ⚠️ **出于工控现场信息安全规范，真实的 `config.c` 配置文件未上传至本仓库。**

首次运行前，请在 `src/` 目录下**新建** `config.c`，填入您的 API 密钥：

```c
// src/config.c
char g_baidu_key[256]    = "你的百度API Key";
char g_baidu_secret[256] = "你的百度Secret Key";
char g_zhipu_key[256]    = "你的智谱API Key";
```

> 💡 **动态热更新**：您也可以在 Qt HMI 界面的 **Settings** 页面输入密钥，点击保存后，系统会通过 IPC 协议实时同步至底层网关内存，无需重新编译或重启系统。

---

## 🎬 演示视频

👉 [点击此处观看项目完整演示（B站）](【基于imax6ull开发板的AI语音助手】 https://www.bilibili.com/video/BV1LvCxz4EMd/?share_source=copy_web&vd_source=eff7da771ee13b126e10280aa28fa919)

---

## 📂 工程目录结构

```text
.
├── src/                    # 边缘网关（C 后端源码）
│   ├── main.c              # Socket 服务端 + 状态机引擎
│   ├── asr_http.c          # 云端 ASR 协议对接
│   ├── llm_http.c          # 云端 LLM 协议对接
│   ├── tts_http.c          # 云端 TTS 协议对接
│   ├── audio_hal/          # ALSA 硬件音频采集与播放
│   └── config.c            # ⚠️ 密钥配置（本地新建，禁止上传）
├── ui/                     # HMI 前端（Qt 源码）
│   ├── mainwindow.cpp      # 工业触控界面与页面路由管理
│   ├── realbackend.cpp     # IPC 通信、多进程管控与日志捕获
│   ├── wifimanager.cpp     # 无线网络扫描与底层连接
│   ├── res.qrc             # 静态资源文件（图片 / QSS）
│   └── style.qss           # 全局暗色工业主题样式表
└── README.md
```

---

<div align="center">

**⭐ 如果这个项目的架构设计对您有启发，那真是非常荣幸~ ⭐**



</div>