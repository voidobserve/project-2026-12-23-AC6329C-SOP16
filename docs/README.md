# 工程文档索引（AC6329C-SOP16）

> 用途：RGBW 七彩灯 + 光纤流星灯 + 单线步进电机 + MIC 声控；输入为 2.4G 遥控和 BLE APP；本型号不带同步功能。
> 芯片：AC6329C-SOP16（AC632N 系列，SDK CPU 目录 `cpu/bd19`），应用模式 `CONFIG_APP_MULTI`。
> 本目录只描述本工程自己的代码（`apps/user_app/`、`apps/spp_and_le/` 的接线层与板级配置）；SDK 自带部分不展开。
> 出问题先看 [排查与已知坑.md](排查与已知坑.md)。

## 按目的选篇

| 你要做什么 | 读这篇 | 大约 |
|---|---|---|
| 第一次接手，搞清启动、任务、数据流和模块边界 | [程序框架.md](程序框架.md) | 20 分钟 |
| 查 APP/2.4G 帧、按键动作、灯效索引、433 与同步状态 | [通信与控制.md](通信与控制.md) | 15 分钟 |
| 改 2.4G 按键、APP 开关、亮度/速度、电机或声控 | 先看 [通信与控制.md](通信与控制.md)，改完回 [排查与已知坑.md](排查与已知坑.md) | 按需 |
| 灯不亮 / 遥控没反应 / APP 无回包 / 电机不动 / 声控异常 | [排查与已知坑.md](排查与已知坑.md) | 按需 |
| 找可调参数、状态结构或引脚的代码位置 | [程序框架.md](程序框架.md) 的参数索引、状态与引脚表 | 5 分钟 |
| 我是 agent，要改这个工程 | 先读 [程序框架.md](程序框架.md)，再按任务读篇，收尾对照 [排查与已知坑.md](排查与已知坑.md) 的自检清单 | — |

### 推荐阅读顺序（第一次接手）

1. [程序框架.md](程序框架.md) —— 启动顺序、执行体、2.4G/APP 两条输入和灯/电机输出，先建立骨架。
2. [通信与控制.md](通信与控制.md) —— 再对照协议帧、按键映射和灯效索引。
3. [排查与已知坑.md](排查与已知坑.md) —— 改之前先看已知风险，改完按自检清单回归。

## 常见改动入口

| 要改什么 | 先看代码 | 同步文档/注意 |
|---|---|---|
| 2.4G 按键动作 | [rf24g_key_handler.c](../apps/user_app/rf24g_key/rf24g_key_handler.c) | [通信与控制.md](通信与控制.md)；不要在驱动层加过滤 |
| 2.4G 帧/型号/事件 | [rf24g_key_driver.c](../apps/user_app/rf24g_key/rf24g_key_driver.c)、[rf24g_key_driver.h](../apps/user_app/rf24g_key/rf24g_key_driver.h) | [通信与控制.md](通信与控制.md)；帧只认 `SJ-01` |
| APP 命令/回包 | [dp_data_tran.c](../apps/user_app/protocol/dp_data_tran.c) | [通信与控制.md](通信与控制.md)；广播头与前缀是两处常量 |
| APP 广播头/广播与写回调 | [ble_multi_peripheral.c](../apps/spp_and_le/examples/multi_conn/ble_multi_peripheral.c) | [通信与控制.md](通信与控制.md)；`multi_make_set_adv_data()` |
| 灯效/模式索引 | [led_strand_effect.c](../apps/user_app/led_strip/led_strand_effect.c)、[ws2812fx_effect.c](../apps/user_app/ws2812-fx-lib/WS2812FX_C/ws2812fx_effect.c) | [通信与控制.md](通信与控制.md) 的灯效索引；模式表在 `base_Dynamic_Effect()` |
| 亮度/速度/灵敏度换算 | [led_strip_sys.c](../apps/user_app/led_strip/led_strip_sys.c)、[led_strip_voice.c](../apps/user_app/led_strip/led_strip_voice.c) | [程序框架.md](程序框架.md) 的参数索引；注意 K9 的 API 契约 |
| 电机模式/转速/单线波形 | [one_wire.c](../apps/user_app/one_wire/one_wire.c) | [通信与控制.md](通信与控制.md) 的电机模式；[排查与已知坑.md](排查与已知坑.md) 的 K5 |
| 引脚、PWM/LEDC/MIC 初始化 | [led_strip_drive.c](../apps/user_app/led_strip/led_strip_drive.c)、[one_wire.h](../apps/user_app/one_wire/one_wire.h) | [脚位和功能.md](../脚位和功能.md)、[程序框架.md](程序框架.md) 的引脚表 |
| 参数存盘/上电恢复 | [save_flash.c](../apps/user_app/save_flash/save_flash.c) | [程序框架.md](程序框架.md) 的 flash 存盘；K8、K10 |

## 三句话版本

1. 状态中心是 `fc_effect`（[led_strand_effect.h](../apps/user_app/led_strip/led_strand_effect.h)）；控制输入只有 2.4G 遥控（`rf24g_key_*`）和 BLE APP（`dp_data_tran.c`），433 已停用，MIC 只做声控采样；改行为 = 改 `fc_effect` + 调用 `set_fc_effect()`、`ls_meteor_stat_effect()`、`motor_*()`。
2. 2.4G 只认 `SJ-01` 伪 BLE 广播帧（扫描整帧 `adv_report_t.data`，`data[5..7]` 为 `SJ-`、`data[8..9]` 为两位十六进制型号、`data[10]` 为键值）；APP 走 BLE GATT 写入/通知，命令前缀 `01 03 E9`，广播头 `5A 44 00 01 03 E9 00 01`；两个常量分居两处源码。
3. 灯只走一条 `WS2812FX` 渲染链：第 0 颗像素经 MCPWM 输出七彩灯，其余像素经 LEDC 输出流星灯；电机是 `motor_package_data()` → `msg_task` → `motor_send_data()` → Timer2 中断里的 `one_wire_send()` 在 PB6 发出。

## 文档清单与更新时机

| 文件 | 写的是什么 | 什么时候必须回来改 |
|---|---|---|
| [README.md](README.md) | 索引、阅读顺序、事实来源、验证边界、写作约定 | 增删文档、验证边界变化、技术约定变化时 |
| [程序框架.md](程序框架.md) | 分层、启动顺序、执行体、数据流、段/通道、模块状态、状态与存盘、引脚、构建、参数索引 | 改初始化/任务、加模块、改输出通道、改存盘结构、改引脚或构建入口时 |
| [通信与控制.md](通信与控制.md) | 2.4G SJ-01 帧与 28 键动作、APP 前缀/广播头/命令与回包、灯效索引、433/同步状态 | 改协议、改广播头或前缀、改按键映射、增删灯效或模式索引时 |
| [排查与已知坑.md](排查与已知坑.md) | 现象→排查、已知坑（带状态标记）、待确认清单、调试手段、自检清单 | 每确认一个新坑、每关闭一个待确认项、每次改完功能时 |

配套材料只放链接，不搬进 docs：

| 材料 | 位置 | 用途 |
|---|---|---|
| 引脚表 | [脚位和功能.md](../脚位和功能.md) | 硬件脚位事实源；与代码宏冲突时以代码和板级配置为准，并核对原理图 |
| 历史需求/已知问题 | [README-additional.md](../README-additional.md) | 源工程带来的功能说明与问题记录；只是历史记录，不等于当前实现 |
| 遗留问题 | [question.md](../question.md) | 电机 IC 行为与声控检测的待优化点 |
| 开发记录 | 顶层项目目录的 `02-开发记录/开发记录.md`（在工程目录之外） | 时间线与决策因果；不替代当前源码 |
| 构建任务 | `.vscode/tasks.json` | VSCode + Task Manager 的编译/下载/清理任务定义 |
| 本机工具链说明 | `.agents/编译工具链.md` | 本地文件、不入库；命令与 key 配置以它和实际脚本为准 |

## 事实来源优先级

```
当前工作区源码（含配置头） > 本目录 docs > 开发记录 > 根目录 脚位和功能.md / README-additional.md / question.md 与旧工程
```

- 本文档不写行号，只写文件名、函数名、宏名；可调参数写符号，不写当前数值。
- 发现文档与代码不一致：以代码为准；本次 docs 不改代码与配置，只记录当前态和风险。
- 用户实测、构建产物与未验收项都只如实写；工程笔记里的旧结论要先对源码核实。

## 最容易踩的三件事

1. **2.4G 的“开关”不在板级配置里**：`board_ac632n_demo_cfg.h` 的 `TCFG_RF24GKEY_ENABLE` 是关的，真正启用的是 `rf24g_key_driver.h` 的 `RF24GKEY_ENABLE`；帧只认 `SJ-01`，事件表只登记 `*_PRESS`，不要在驱动层加过滤。
2. **改协议要同时改两处**：广播头是 `ble_multi_peripheral.c` 的 `multi_make_set_adv_data()` 里 `info[]`（`'Z'`、`'D'`、… + MAC）；命令前缀是 `dp_data_tran.c` 的 `zd_protocol_prefix[]`。只改一处会让“能收到广播”和“能解析命令”脱节。
3. **旧需求记录不等于当前实现**：`README-additional.md` 写“流星灯独立控制”“七彩灯与流星灯共用亮度”，但当前源码里七彩开关会同时改流星灯和电机，且流星灯多数效果走 `*_with_max_brightness`、不随全局亮度变化；详见 [排查与已知坑.md](排查与已知坑.md)。

## 命令与术语写法约定

- **命令名 + 码**：协议命令首次出现写“中文名（组/子码）”，如 设备信息与状态同步（组 `0x01` / 子码 `0x03`）；帧前缀统一写 `01 03 E9`。源码目前没有独立的 `*_cmd.h` 命令宏，命令码集中在 `parse_zd_data()` 的字面量里，协议表用“代码宏”列注明。
- **唯一协议事实源**：[通信与控制.md](通信与控制.md) 维护全量帧表、按键表和灯效索引；其他文档只留速查或结论，并链接过去。
- **别名先给身份**：七彩灯 = 第 0 颗像素（MCPWM，PB7/PA0/PA1/PA2）；流星灯 = 第 1 段（LEDC，PA7）；电机 = PB6 单线；MIC = PA8/ADC。`r1c1` 等是按键矩阵的行列，不是遥控器面板丝印。
- **代码标识符保持原文**：`fc_effect`、`Now_state`、`set_fc_effect()` 等直接写，不译成中文别名；可调参数只写宏名/表名/函数名，当前值看源码。
- **状态标记**：⚠️ 按代码推断/未单独验收；✅ 已验证或确认设计如此；❌ 已确认缺陷，或表中注明的确认停用/未接入；🚧 待办。标记只在有证据时使用，不把“代码能编译”写成“实机通过”。
- **双工具兼容**：只用标准 Markdown 与相对路径链接，不用 Obsidian 双链、嵌入语法或 callout；不写章节号或方位式引用，定位直接写文件名 + 函数名。

## 当前验证边界

| 项 | 结论 |
|---|---|
| 最新构建软件码 | `B43F-43C4851F`（2026-12-30 打包；本次只新增 docs，不改变固件源码） |
| 用户实测 | 2026-12-29 现场实测：2.4G 遥控器与设备响应基本正常 |
| 未单独验收 | APP 端通信/功能；`RF24G_KEY_PRINT_ENABLE=1` 时的按键串口打印输出 |
| 低功耗 | 不适用 |

> 因此：不能由 2.4G 实测外推 APP 通过，也不能说按键打印已通过；本文档的其余行为为按当前源码整理，未单独做上板逐项验收。

*文档建立：2026-12-30；最后核对：2026-12-30。*
