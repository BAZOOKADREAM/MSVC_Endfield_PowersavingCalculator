# MSVC_Endfield_PowersavingCalculator
# 12-bit Power Splitter Configurator

**switch_config_no_main** — 一个用于计算 12 个分流器（每级二分）的并路配置工具（控制台程序）。

当前情形：**主链末端接入回收**（默认主链不并到输出）。  
程序会根据输入总功率 `x`、目标输出功率 `t` 与所选的防断电等级（冗余），计算出最小满足条件的 12 位二进制开关 `f`（高位对应第1个分流器），并输出实际输出功率、相对于目标的冗余功率与回收功率。

---

## 特性
- 交互式控制台程序，MSVC / Windows 优先支持（也可以用 g++ 在其他平台编译）。
- 支持 4 档防断电等级（不同等级对应不同冗余百分比，可在源码中调整）。
- 输出 `f`（12 位）、`P_out`、冗余功率、回收功率。
- 提供 GitHub Actions 示例用于自动构建与发布。

---

## 快速开始（Windows / MSVC）

1. 克隆仓库：
   ```bash
   git clone https://github.com/yourname/your-repo.git
   cd your-repo
