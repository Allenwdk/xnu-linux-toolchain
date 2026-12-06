# 在 Linux 上本地构建 macOS 27.3 (`arm64e` / `xnu-12377.121.6`)

本文记录使用 `xnu-linux-toolchain` 在 Linux 主机（Arch Linux / GCC 15 / 上游 `clang-23`）上本地编译 **`arm64e` macOS 27.3 (`26C5035r`, `xnu-12377.121.6`)** 内核，并在 **小米平板 7（`uke`，SM7675）** 真机上启动至完整图形桌面的关键修复与构建流程。

## 1. 关键根因：`arm64e` 下上游 clang 缺失 `__builtin_load_member_function_pointer`

### 现象
使用上游 Linux `clang-23`（开启 LTO）编出的 `arm64e` macOS 27.3 内核，能够正常挂载 APFS Root / SystemOS / AppCryptex / Data 并拉起 `launchd`、`WindowServer` 和 Adreno 732 GPU，但会在**开机白色进度条约 50% 处永久卡死**，不会进入锁屏/桌面（而同份源码用 macOS Xcode CI 编出的内核可正常进入桌面）。

通过诊断日志确认：`IOMobileFramebufferLegacy` 从未收到电源状态变更回调，`WindowServer` 从未提交过 swap（`ss=0,0,0,0,0,0`）。

### 根因
Apple Clang 提供了私有内置函数 `__builtin_load_member_function_pointer`，用于 `OSMemberFunctionCast` 在 `arm64e` PAC 环境下从对象虚表中解析成员函数指针。

上游 Linux Clang 没有该内置函数，`OSMemberFunctionCast` 回退到 `OSMetaClassBase::_ptmf2ptf(self, func)`。在 `arm64e` 虚函数表 thunk 模式下，`_ptmf2ptf` 忽略 `self` 并对两个不同对象返回**同一个 virtual thunk 地址**。开启 LTO 后，编译器将 IOKit 中 3 处关键的虚函数覆写检查直接常量折叠为 `false`：

| 位置 | 被比较的虚函数 | 虚表字节偏移 | 后果 |
| --- | --- | --- | --- |
| `iokit/Kernel/IOWorkLoop.cpp` (`eventSourcePerformsWork`) | `IOEventSource::checkForWork` | `0x140` | 未显式标 `kActive` 的事件源全部落入 `passiveEventChain`，永不触发 `checkForWork()` |
| `iokit/Kernel/IOServicePM.cpp` (`PMinit`) | `IOService::powerChangeDone` | `0x878` | `fPCDFunctionOverride` 恒为 `false` |
| `iokit/Kernel/IOServicePM.cpp` (`handleRegisterPowerDriver`) | `IOService::powerStateDidChangeTo` / `powerStateWillChangeTo` | `0x840` / `0x838` | `IOMobileFramebufferLegacy` 等驱动收不到电源状态通知，显示合成器卡死在进度条 |

### 修复
补丁 [`patches/xnu-12377/linux-iokit-vtable-compare.patch`](../patches/xnu-12377/linux-iokit-vtable-compare.patch) 在
`#if defined(HAS_APPLE_PAC) && !__has_builtin(__builtin_load_member_function_pointer)` 条件下，先用 `ptrauth_strip(..., ptrauth_key_cxx_vtable_pointer)` 剥离对象虚表指针签名，再对比目标槽位剥离函数指针签名后的真实函数地址。

- 对 Apple Xcode Clang（自带 `__builtin_load_member_function_pointer`）和非 PAC 目标**完全无影响**；
- 仅修改 3 个 hunk，可直接 `git apply` 到原版 `xnu-12377.121.6`。

## 2. 其他 Linux 工具链修复

1. **GCC 15 / C23 兼容（`bootstrap.sh`）**：Arch Linux 等发行版默认 GCC 15 使用 `-std=gnu23`，导致 `mig`、`unifdef`、`tcsh` 编译报错。`bootstrap.sh` 现显式传入 `CFLAGS="-std=gnu17"`，并在 `ldconfig -p` 检查处避免 `pipefail` 误中断。
2. **`xcrun -f` 兼容（`toolchain/xcrun`）**：`UniXNU` 的无线/USB 构建脚本（`build-ath11k-wifi.py`、`build-wcn6750-qmi.py`、`build-qcom-usb-debug.py`）调用 `xcrun -f clang`。现已支持 `-f` 作为 `-find` / `--find` 别名。

## 3. 真机验证结果

- **主机环境**：Arch Linux，`clang-23`，`xnu-linux-toolchain`（无 macOS 机器参与）
- **目标设备**：小米平板 7（`uke`，SM7675，Adreno 732，Novatek NT36532 触控）
- **目标系统**：macOS 27.3 (`26C5035r`，`xnu-12377.121.6`，`arm64e`)
- **已验证项**：
  - 本地完整编译 + LTO + `XnuPrelink`（0 unresolved / 0 stubbed）
  - 突破 50% 进度条并进入完整 macOS 27.3 图形桌面（Finder、Dock、控制中心、系统设置）
  - 原生触控指针/点击/拖拽、Adreno 732 Metal 渲染、SM7675 ADSP + PMIC GLINK 电池与充电显示
