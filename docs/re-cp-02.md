# JDCloud RE-CP-02 / Padavan

目标入口：`trunk/configs/templates/RE-CP-02.config`。
板级配置：`trunk/configs/boards/RE-CP-02/`。

这是基于本仓库 Linux 3.4.113、MT7915 7.3.0.1 驱动的适配，已完成编译及离线检查，
**尚未在 RE-CP-02 上启动验证，也未测量无线性能或实际射频指标。**

硬件依据是 [OpenWrt v25.12.2 的 RE-CP-02 DTS](https://github.com/openwrt/openwrt/blob/v25.12.2/target/linux/ramips/dts/mt7621_jdcloud_re-cp-02.dts)、
[mt76 MT7915 EEPROM 定义](https://github.com/openwrt/mt76/blob/master/mt7915/eeprom.h)，
以及用户这台设备导出的 256 KiB `mtd2.bin`。
本仓库使用旧的非设备树平台代码，因此将 DTS 的硬件信息落实到 Kconfig、分区表和板级头文件，
没有把 Linux 6.x 的 DTS 直接塞进 Linux 3.4。

## 硬件配置

- MT7621，512 MiB RAM 配置，不覆盖 U-Boot 已设定的 CPU/DDR 时钟。
- 16 MiB SPI NOR，SPI 时钟上限 10 MHz；现有 Flash ID 表支持该设备的 `20 40 18`。
- LAN1/2/3 对应 MT7530 PHY1/2/3，WAN 对应 GMAC2 直连 PHY4。
  PHY0 没有外部网口，在旧驱动中保留为不对外展示的第四个 LAN 槽位。
- Reset GPIO18、WPS GPIO15；蓝灯 GPIO7 为电源灯，绿灯 GPIO8 为 WAN 状态灯。
  GPIO6 红灯启动时关闭，避免保留 U-Boot 的恢复指示。均为低电平有效。
- MT7915D DBDC，2.4 GHz / 5 GHz 均为 2×2；同时启用 PCIe0 和 PCIe1，
  原厂驱动支持日志中出现的 7916 辅助 HIF 与 7915 主设备。
- 不启用 USB、SD/MMC。保留 IPv6、中文 WebUI、Dropbear SSH，其他可选应用默认关闭。

## 分区与升级

U-Boot、其环境变量和 Factory 均设置为只读：

| 区域 | 起点 | 长度 |
| --- | --- | --- |
| Bootloader | `0x000000` | `0x040000` |
| U-Boot_env | `0x040000` | `0x010000` |
| Factory | `0x050000` | `0x040000` |
| Kernel + RootFS / Firmware_Stub | `0x090000` | `0xee0000` |
| Config（Padavan NVRAM） | `0xf70000` | `0x010000` |
| Storage（Padavan 持久文件） | `0xf80000` | `0x080000` |

OpenWrt 的 `Config` 位于 `0x40000`，内容是 U-Boot 环境变量；Padavan 同名的
`Config` 是路由器设置。两者不能共用同一扇区，所以这里把 Padavan Config 放到尾部。
保留 Padavan 原有 Kernel/RootFS/Storage/Firmware_Stub 的 MTD 编号，
另将 U-Boot_env 追加到分区表。升级分区及打包大小检查均排除尾部 Config/Storage。

生成的 `.trx` 是带标准 uImage 头和 Padavan 扩展的固件，最大 `0xee0000` 字节，
**不是完整 Flash 镜像、不是 U-Boot，也不是 OpenWrt sysupgrade 包**。
适用于当前从 `0x90000` 启动固件的 Web U-Boot，在“固件升级”入口使用；
不要放进 U-Boot/Factory 更新入口，不要用 OpenWrt 的 sysupgrade 强刷。
当前 U-Boot 的 `mtkboardboot` 会将超过 4 MiB 映射窗口的镜像通过 SPI 读入 RAM 后启动。

首次切换到 Padavan 会在尾部建立自己的设置及 Storage，不能继续保留原来的 OpenWrt overlay。
先保留 U-Boot、环境变量、Factory 和现有系统备份。首启通过串口观察，LAN 默认地址来自
本仓库的 `DEF_LAN_ADDR`，为 **192.168.2.1**；这与 U-Boot 的恢复地址无关。

## PA/LNA 与校准数据

此次 Factory 备份 SHA256：
`55c71688aae367ef729788964d671288cc954860473d55916ff3656da2bff8db`。

- EEPROM 从 Factory 相对偏移 `0` 开始，标识为 `0x7915`；mt76 基础 EEPROM 长度为 `0xe00`。
- 无线 MAC 在 `0x0004` / `0x000a`；有线 LAN/WAN MAC 在 `0x3fff4` / `0x3fffa`。
  已同时修正内核以太网驱动和用户空间的读取偏移，避免套用 MT7621 默认的 `0xe000`。
- `0x190..0x197` 为 `92 52 06 aa 28 00 00 15`；按 mt76 的字段定义对应双频 2×2。
  该配置块与本仓库 **iPA/iLNA** 参考 EEPROM 一致，但完整 `0xe00` 区域仍有 **260 字节差异**，
  不能用默认文件替代本机校准。这个比对不是对 PCB 上具体 FEM 器件型号的测量或鉴定。
- 保留 `CONFIG_FIRST_IF_IPAILNA=y` 这一匹配的模板选择，但 RE-CP-02 分支不允许使用通用
  默认 EEPROM 兜底。实际射频配置、功率和补偿参数来自设备上的原始 EEPROM，送给无线固件。
- `l1profile.dat` 使用 Factory 相对偏移 `0`，读取 `0x20000` 字节，沿用 MT7915 驱动的
  预校准缓冲区布局。该设备 `0x62` 预校准标记为 `0`；不伪造或强行开启预校准数据。
- EEPROM 读取失败或芯片 ID 不匹配时，失败会从 `eeinit` 传到 `WfEPROMSysInit`，
  拒绝继续初始化无线。原驱动原本会忽略此返回值并尝试写入默认 EEPROM，这里已针对本板阻止。
- Factory 分区只读，驱动的 `RtmpFlashWrite` 对本板也拒绝写入。
  没有把用户的 MAC 或 Factory 内容编进镜像，没有修改 PA/LNA 增益、功率表或天线数量来放大信号。

需要实机确认：驱动能正确加载 Factory、2.4 GHz 与 5 GHz 分别可连接、双向吞吐及 RSSI 正常，
没有默认 EEPROM 回退、MCU 超时或反复重启。串口输出中的 `invalid Factory EEPROM` 或
`cannot read Factory EEPROM` 表示校准读取未通过，应先检查分区和配置，不要写通用 EEPROM。

## 构建与离线检查

先按 [WSL 构建指南](build-wsl.md) 准备现有 GCC 7.4 工具链与 Make 4.3。
使用隔离副本，避免改动原仓库已有生成文件：

```sh
cd /home/dengxh/rt-n56u/trunk
sudo env PATH="$HOME/.local/padavan/bin:$PATH" LC_ALL=C \
  ./build_firmware_tmp RE-CP-02 /home/dengxh/padavan-builds
```

新增配置需要先被 Git 跟踪；当前新增板型文件已用 `git add -N` 纳入路径列表，未提交。
工具会打印构建目录，镜像位于该目录的 `trunk/images/`。

```sh
python3 tools/check_re_cp_02.py \
  --factory /mnt/d/Project/re-cp-02/mtd2.bin \
  --firmware /path/to/build/trunk/images/RE-CP-02_3.4.3.9-099.trx \
  --output /tmp/re-cp-02-validation.json
```

检查器编译并执行实际 C 分区定义，验证布局、只读标志及无重叠，另检查原通用 NOR 布局没有改变。
它还校验 Factory 标识、MAC/双频配置、镜像头及数据 CRC、LZMA 解压、内核入口和 SquashFS 边界。
这些检查不替代物理设备上的以太网、无线、LED、按键和升级测试。
