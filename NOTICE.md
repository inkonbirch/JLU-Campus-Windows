# JLU Campus · Windows 2.0.0

2026-12-31 修改。此非官方构建以 Windows 项目和同系列 Mac 版的可移植认证模块为基础。新增 Win32 界面、系统托盘、Windows 凭据存取、系统电源与登录项逻辑、网卡选择及受限重连策略。未捆绑 Qt 运行库。保留原项目作者与第三方声明。

- [code4lala/drcom-jlu-qt](https://github.com/code4lala/drcom-jlu-qt/tree/v1.0.0.7) 与贡献者。使用本标签的 DogcomSocket 和 encrypt 源文件，适配 64 位 Windows 套接字与指定本地网卡，改为限制认证服务端点的 UDP 通信。原项目附带的 LICENSE 为 GPLv3，原 README 同时提及 AGPLv3，保留两份许可文本，不更改原有授权。
- [JLU Campus Mac](https://github.com/inkonbirch/JLU-Campus-Mac/tree/8049d72c70b9a87e66a7ac1885f8de6114c328a5/Native) 提供界面图标、鼎新楼插画、认证会话模块和离线测试基础。感谢 [jsy061030 的 Mac 分支](https://github.com/jsy061030/drcom-jlu-qt-macOS)、[mchome/dogcom](https://github.com/mchome/dogcom) 和 [drcoms/jlu-drcom-client](https://github.com/drcoms/jlu-drcom-client)。感谢 lyj3516 为上游客户端设计图标。
- 保留 encrypt 目录内的源文件声明，感谢 Alexander Peslyak 和 Steve Reid。部分界面图标来自 Lucide，许可见 LUCIDE-LICENSE.txt。构建工具使用 LLVM-MinGW，相关许可见 LLVM-LICENSE.txt。

本程序没有学校官方背书。请遵守学校的校园网使用规定。
