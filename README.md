<p align="center"><img src="./assets/icon.png" width="96" alt="吉大校园网"></p>

<h1 align="center">JLU Campus for Windows</h1>

<p align="center">从系统托盘连接吉大校园网，唤醒电脑后自动尝试重连。</p>

<p align="center"><kbd>Windows 10 / 11</kbd>　<kbd>x64</kbd>　<kbd>Win32</kbd>　<kbd>免安装</kbd></p>

<p align="center"><img src="./images/windows.png" alt="Windows 版登录、在线和设置界面设计图"></p>

<p align="center"><sub>界面设计图 · 示例数据</sub></p>

吉林大学校园网非官方客户端。解压后运行 `JLU Campus.exe`，无需另装 Qt。支持复制校园网 IP、选择网卡、登录 Windows 时启动和跟随系统切换深浅色。

<p align="center"><strong><a href="https://github.com/inkonbirch/JLU-Campus-Windows/releases/download/v2.0.1/JLU-Campus-Windows-2.0.1-x64.zip">下载 Windows x64 便携版 · v2.0.1</a></strong>　·　<a href="https://github.com/inkonbirch/JLU-Campus-Windows/releases/tag/v2.0.1">发布说明与校验值</a></p>

适用于 Windows 10 22H2 和 Windows 11 的 64 位 x86 电脑。请下载上面的 ZIP，GitHub 自动生成的 Source code 压缩包只含源码。程序未经 Authenticode 签名，Windows 可能提示未知发布者。请从本仓库下载并核对 SHA-256。

## 第一次使用

1. 解压整个压缩包到自己的固定文件夹。退出其他校园网认证客户端，避免争用端口。双击 JLU Campus.exe，无需另装 Qt。程序以普通用户权限运行。若单位策略限制运行，请联系管理员。
2. 先接入校园网。无线用户连接 JLU.PC，有线用户核对学校登记的网卡地址与网络配置。输入校园网账号（邮箱名前缀）和密码，点击「连接校园网」。
3. 网卡默认自动选择。若选错，点「网卡」，从本机已连接并获得 IPv4 地址的以太网或 Wi-Fi 网卡中选择。更换转接器后请重新核对。此操作不会更改学校绑定。
4. 点右上角 × 收起到系统托盘。左键点建筑图标打开或收起，右键可打开设置或退出。Windows 可能把图标放在任务栏上箭头的隐藏图标区。再次双击 EXE 也可唤出面板。
5. 首次使用建议先手动连接，核对 IP 和计时，再试断开、睡眠和唤醒。反馈问题时请遮住账号、密码、IP 和网卡地址。

## 连接与隐私

- 「记住密码」默认关闭。勾选后，手动连接成功才把账号和密码写入当前用户的 Windows 凭据管理器，条目名为 JLU Campus/Windows/CampusLogin。取消勾选会删除该条目。当次会话的输入在退出前仍保留在内存中。
- 「自动登录」需要记住密码。程序启动时会核对上次成功登录的网卡、IPv4 网段和网关。匹配不代表网络身份已得到验证，请仅在可信环境启用。未匹配时需手动连接。
- 「唤醒后自动重连」只恢复睡前在线的连接。网络不匹配时等待约两分钟。网络匹配后最多尝试三次，密码错误时停止。主动断开或取消会清除等待。电脑真正睡着时无法维持校园网会话。
- 「保持在线」仅在线时阻止空闲睡眠，仍可锁屏。默认只在接通电源时生效，无法阻止手动睡眠、合盖或系统强制休眠。
- 登录 Windows 时启动和启动时收起到托盘默认关闭。启用自启后若移动 EXE，请在新位置重新启用。应用会记住网卡选择和设置，存储于当前 Windows 用户的 Software\\JLU Campus\\Windows，不向此处写入密码。自启使用当前用户的 Run 登录项。
- 默认不打开校园网之窗。关闭这项设置后，手动登录成功会打开上游客户端使用的校方通知页。切换深浅色时跟随系统应用主题，托盘图标跟随系统主题。

## 构建与测试

使用 Linux、Bash 和 LLVM-MinGW 的 x86_64 UCRT 工具链。将其 bin 目录加入 PATH 后，在源码根目录执行 bash build.sh。生成文件为 build/JLU Campus.exe。编译不需要 Node、Qt 或网络，资源已包含在 assets 目录。仅在重新生成图标资源时需要进入 assets 目录运行 node build-art.cjs，并事先安装 lucide 和 sharp。

Linux 下执行 bash test.sh，需 g++ 和 POSIX 线程支持。测试使用内存模拟收发，覆盖登录、拒绝、心跳、取消、重连决策、电源判断、视图布局及命中区域。没有向校园网发送测试账号。2.0.0 已完成 Windows 真机试用。[Windows 云端测试](https://github.com/inkonbirch/JLU-Campus-Windows/actions/runs/52903264501)另行验证了程序启动、设置切换、托盘收起与恢复、单实例运行和退出。云端测试未使用真实校园网账号。

## 项目来源与致谢

感谢 [code4lala/drcom-jlu-qt](https://github.com/code4lala/drcom-jlu-qt) 及其贡献者提供跨平台客户端，感谢 [mchome/dogcom](https://github.com/mchome/dogcom) 及相关开源项目。完整的上游来源及授权说明见 [NOTICE.md](./NOTICE.md)。

感谢我文哥还有小闹钟，谢谢。其他不多说了，你们肯定都懂。

[LICENSE](./LICENSE) · [AGPL-3.txt](./AGPL-3.txt) · [Lucide 图标许可](./LUCIDE-LICENSE.txt) · [LLVM 许可](./LLVM-LICENSE.txt)
