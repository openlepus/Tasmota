# HYDIZI HY-ZGCZ008 智能插座固件

## TL;DR

本固件基于 [Tasmota 16.1.0](https://github.com/arendst/Tasmota/tree/v16.1.0)，适用于 **HY-ZGCZ008 第 27 批次（ESP32-C2 v2.0，4 MiB 闪存）**。针对默认模式下闪存读取结果不一致的问题，固件采用单线 Fast Read。实测设备能读取原有 Wi-Fi 和引脚配置，重启后保留设置。

**[下载 r1 固件（.bin）](https://github.com/openlepus/Tasmota/releases/download/hy-zgcz008-v16.1.0-1/HY-ZGCZ008-v16.1.0-fast-r1.bin)** · [发布说明与 SHA-256](https://github.com/openlepus/Tasmota/releases/tag/hy-zgcz008-v16.1.0-1) · [实测记录](#实测记录)

实测范围限于一台第 27 批次的插座。Fast Read 修复已在该设备上稳定运行，r1 发布镜像尚未单独上机复测。本项目不承诺持续维护或同步上游版本。

## 使用 AI Agent 安装或更新

适用于已运行 Tasmota 且可进入 Safeboot 的设备。点击代码框右上角的复制按钮，将完整提示词发送给能访问插座所在局域网、操作浏览器并上传文件的 AI Agent。

```text
请为 HYDIZI HY-ZGCZ008 智能插座安装或更新 Tasmota Fast Read r1。
操作前请完整阅读以下说明。
https://github.com/openlepus/Tasmota/blob/hy-zgcz008-v16.1.0-1/tools/openlepus/install.md

1. 准备
询问插座地址，只读核对设备身份、批次、硬件、分区和 Safeboot。
下载 r1 应用固件并核对发布页的 SHA-256。上述检查无法完成或不匹配时停止。
建议备份设置和原应用。说明跳过备份的风险后，由操作者决定是否备份。
报告检查结果。只有在操作者确认在场、已断开全部负载并同意刷机后，
才可操作继电器、重启或写入设备。

2. 安装
如果当前运行 app0，执行 Power1 OFF，核实输出关闭后执行一次 Restart 3。
如果已进入 Safeboot，跳过分区切换。确认设备身份和恢复页面后，
仅上传已校验的应用 .bin 文件，不要格式化。检查上传结果并等待自动重启。

3. 检查与确认
新应用启动后立即执行 Power1 OFF、Status 0 和 C2Probe，用 Status 11 查看 Uptime。
ReturnState=6 表示试运行。必须在新应用启动后未满 270 秒时完成确认。
未确认时，计时器将在 300 秒后触发重启并进入 Safeboot。原应用需手动恢复。
仅当 ReturnState=6、Magic=1、FastRead=1，且安装说明中的检查全部通过、
剩余时间充足时，才在网页控制台执行一次 C2Probe 161。
返回 ReturnState=8 表示确认成功。若初次查询已为 8，核实应用后跳过确认。

4. 复查
仅在检查通过且状态为 8 时执行 Restart 1。重启后复查 C2Probe 仍返回
ReturnState=8，设置保留且输出关闭。遇到检查失败、超时或响应不明的情况，
停止写入，报告设备状态和恢复方法。
```

## 设备与恢复条件

<p align="center">
  <img src="tools/openlepus/hy-zgcz008.webp" width="480" alt="HYDIZI 插座背面铭牌，标有 HY-ZGCZ008、ESP32C2、27 批次和 MAX 10A">
</p>

[实测设备的淘宝商品页（10A 中文固件，ESP32-C2）](https://item.taobao.com/item.htm?id=788172919569&skuId=5548256370096)。批次标识位于照片右上方。安装前请核对实物铭牌和[硬件及分区要求](tools/openlepus/install.md)。

**设备只有一个应用槽。** 上传固件会覆盖原应用。Safeboot 提供恢复入口，无法自动还原旧固件。建议离线备份设置和兼容的原应用。刷写期间请保持设备空载并在现场监护，切勿带电拆机或连接串口。

## 实测记录

设备信息页能列出分区，但通过 Berry 读取分区表起始地址 `0x8000` 时，返回值全为 `FF`。从 `0xe0000` 和 `0xe0004` 分别读取 32 字节，两次读取中重叠的 28 字节不一致。

以通过内存映射读取的分区表前 192 字节为参照，在 Tasmota 15.5.0 和 16.1.0 上运行 [C2Probe](tasmota/tasmota_support/support_command.ino)。两个版本的结果相同。

| 读取模式 | 与内存映射数据比对 | C2Probe 返回值 |
| --- | --- | --- |
| 默认模式 | 不一致 | `Default=0` |
| 单线 Fast Read | 一致 | `FastRead=1` |

- **完整闪存读取**　将 4 MiB 闪存分为 64 块，使用 Fast Read 正序、逆序各读取一次。全部数据块均与内存映射结果一致。
- **设置持久化**　修改设备名称后重启，再恢复原名并重启。两次读取的名称均与保存值一致，Wi-Fi 和引脚配置保留。
- **恢复环境**　原机恢复页面显示 `15.5.0 (tasmota32c2-h4-h4x-safeboot)`。相关资料见[乐鑫 H4 / H4X 产品变更通知（PDF）](https://documentation.espressif.com/PCN20250101%20Upgrade%20ESP32-C2%20Series%20Products_2.pdf)。

## 源码与许可

[Fast Read 实现](tasmota/c2_fast.h) · [启动与恢复逻辑](tasmota/c2_return.h) · [构建脚本](tools/openlepus/build.sh) · [固件校验](tools/openlepus/check.py)

本项目基于 Theo Arends 和 Tasmota 贡献者的工作，沿用 [GPL-3.0-only](LICENSE.txt)。
