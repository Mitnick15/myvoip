# MyVoip

基于 PJSIP 的 Windows SIP 软电话。Qt 界面通过 `VoiPEngine` 调用 PJSUA，参考了 `pjsua` 的呼叫流程和 `vidgui` 的视频窗口嵌入方式。

## 功能

- 向 SIP 服务器注册，或在同一局域网内直接拨打 SIP 地址。
- 独立的语音呼叫和视频呼叫。视频来电可选择语音接听、视频接听或拒接。
- 通话静音、摄像头预览、远端画面、通话记录和运行日志。
- 在视频区右上角切换「对方为主」「自己为主」或「并排」。两路画面各自按原始比例居中，通话中和全屏下都可以切换。
- 接通后自动打开「通话网络状况」，可用主窗口右下角的「网络状况」按钮重新打开。
- 通话前可选择视频分辨率。选「自动」会恢复编解码器和摄像头的默认设置。

## 运行

解压 Win32 运行包后，打开其中的 `release/MyVoip.exe`。把程序分享给同学时，保留整个 `release` 目录，其中包括 Qt、SDL2、OpenH264 和 MSVC 运行库。直接运行只需解压，修改源码时才需要配置下面的构建工具。

已构建的运行包见 [GitHub Releases](https://github.com/Mitnick15/myvoip/releases)。

## 构建

使用 Visual Studio 2022 的 C++ 桌面开发工具和 Windows SDK、Qt 5 的 **32 位 MSVC** 套件、SDL2 的 Visual C++ 开发包。PJSIP、Qt、SDL2 和 OpenH264 都使用 Win32 Release。当前目录的 `third_party/openh264` 提供 OpenH264 头文件及导入库、DLL。摄像头由 DirectShow 采集，SDL2 渲染视频，OpenH264 负责 H.264 编解码。

从项目根目录打开 **x86 Native Tools Command Prompt for VS 2022**，启动 PowerShell，然后运行以下命令。将前两行替换为各自机器的实际路径。

```powershell
$env:Path = 'C:/Qt/5.12.12/msvc2017/bin;' + $env:Path
$env:MYVOIP_SDL2 = 'C:/deps/SDL2'

if (!(Test-Path pjlib/include/pj/config_site.h)) {
    Copy-Item pjsip-apps/src/myvoip/config_site_win32.h.sample pjlib/include/pj/config_site.h
}
$openh264Headers = (Resolve-Path third_party/openh264/codec/api).Path
$env:CL = '/utf-8 /I"' + "$env:MYVOIP_SDL2/include" + '" /I"' + $openh264Headers + '" ' + $env:CL
msbuild pjsip-apps/build/libpjproject.vcxproj /m /p:Configuration=Release /p:Platform=Win32 /p:BuildToolset=v143 /p:WindowsTargetPlatformVersion=10.0
```

已有本地 `config_site.h` 时，把示例里的视频选项合进去再重编静态库。接下来用 `myvoip.pro` 生成当前电脑的构建文件。

```powershell
New-Item -ItemType Directory -Force output/myvoip | Out-Null
Push-Location output/myvoip
qmake ../../pjsip-apps/src/myvoip/myvoip.pro
nmake
windeployqt release/MyVoip.exe
Copy-Item "$env:MYVOIP_SDL2/lib/x86/SDL2.dll" release/
Copy-Item ../../third_party/openh264/openh264.dll release/
Pop-Location
```

如果静态库存放在其他位置，可以用 `qmake` 的 `MYVOIP_PJ_LIB` 和 `MYVOIP_OPENH264_LIB` 参数传入两个 `.lib` 文件的绝对路径。可执行文件在 `output/myvoip/release`。双机演示时将这个目录里的程序及其运行依赖一起复制到另一台电脑。

## 已验证的场景

Win32 Release 已重新编译，并从解压后的运行包启动验证。在同一台电脑上运行两个测试进程，已验证纯语音协商、视频会话双向收发 RTP、视频呼叫降级为语音。视频使用测试画面，真实摄像头、麦克风和两台电脑之间的通话请按下表验收。

## 双机验收

两台电脑接入同一局域网，分别启动新编译的程序。服务器和密码留空，各自填写一个账号并点击「注册」。看到「直连就绪」后，把对端状态栏显示的完整 SIP 地址（含端口）填到呼叫栏。如果电脑有多个网卡，确认地址属于两台机器所在的局域网。

| 操作 | 预期结果 |
|---|---|
| 从 A 点「语音呼叫」，B 语音接听 | B 出现语音来电，接通后双方互相听见 |
| 接通后 A 按静音再取消 | B 先听不到 A，取消后恢复。A 一直能听到 B |
| 从 A 点「视频呼叫」，B 视频接听 | 双方都有声音，且两边都能看到对方的画面 |
| 从 A 点「视频呼叫」，B 语音接听 | 接通后双方都有声音，远端视频不显示 |
| A 在 B 接听前挂断，再立即重拨 | B 第一次来电弹窗和铃声结束，第二次能正常接听 |
| B 拒接，或任一端在通话中挂断 | 双方界面复位，可以发起新呼叫 |
| 接通后观察「通话网络状况」 | 语音通话显示语音统计，视频通话分别显示语音和视频。挂断后窗口关闭 |

呼叫超时时，先核对 SIP 地址和实际 UDP 端口。已接通但画面未建立时，检查双方的摄像头预览、日志中的编码器检测以及对端是否选择视频接听。日志页显示当前运行日志，程序也会写入 `myvoip_pjsua.log`。

网络窗口每秒读取当前 RTP 和 RTCP 统计。发送和接收码率、接收丢包参考最近约 3 秒。抖动取最新接收样本，RTT 是往返时延，收到对端报告后才显示。「良好」「有波动」「较差」为通话媒体的质量参考。短时无新收包也可能是静音或对端媒体未发送。
