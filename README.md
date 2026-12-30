# UE5 Multiplayer FPS

基于 Unreal Engine 5.8 与 C++ 的个人多人联机第一人称射击（FPS）原型，聚焦客户端战斗状态同步、弹药预测校正、视角后坐力与手动压枪补偿、第一/第三人称动作表现以及击杀统计系统。

<!-- COVER_VIDEO_BLOCK -->
[![观看实机技术演示](Media/Cover.jpg)](https://deusjin.github.io/UE5-Multiplayer-FPS/)

> **[在线观看实机演示视频（1080p 60fps · 含章节跳转）](https://deusjin.github.io/UE5-Multiplayer-FPS/)** · [查看/下载原片（Releases v1.0）](https://github.com/deusjin/UE5-Multiplayer-FPS/releases/tag/v1.0)

---

## 开发环境

- **引擎版本**：Unreal Engine 5.8（C++ / Blueprint 混合架构）
- **开发语言**：C++（核心玩法、网络同步、后坐力与 UI 绑定）
- **输入系统**：Enhanced Input（`UInputMappingContext` / `UInputAction`）
- **联机模式**：Listen Server / Client（基于 UE5 属性复制与 RPC）

---

## 核心功能

- **第一/第三人称分离表现**：独立 `Mesh1P` / `Mesh3P` 角色与武器骨骼、按 `FGameplayTag` 查表驱动动画资产与蒙太奇，第三人称通过 FABRIK 对齐左手握持点，并结合 Aim Offset、原地转身（TurnInPlace）与扫射混合空间。
- **步枪与手枪差异化战斗**：步枪支持全自动连发（`FireTime = 0.10 s`，开镜 FOV 60°），手枪为半自动点射（`FireTime = 0.16 s`，开镜 FOV 75°）；支持开火、开镜瞄准、换弹、切枪与备弹拾取。
- **视角后坐力与手动压枪补偿（独立扩展）**：基于连发序号的垂直/水平曲线、开镜按比例缩放、分帧平滑施加与停火延迟自动回正；支持根据玩家主动压枪输入按幅度抵消待恢复量。
- **多人联机同步与预测校正**：客户端开火即时表现并预扣弹药，收到服务端确认后按未确认射击次数校正；切枪等待本地蒙太奇淡出与服务端武器复制双条件汇合后无缝续接持续开火输入。
- **命中、受击与击杀统计反馈**：动态材质驱动准星缩放与瞄准玩家变红、第三人称受击蒙太奇、死亡 3 秒重生，以及服务端位掩码驱动的特殊击杀提示（First Blood、Headshot、瞬时连杀、连杀 Streak、复仇、领先状态变更）。

---

## 核心技术实现

### 1. 后坐力与玩家手动压枪补偿（独立设计）

- **遇到的问题**：直接单帧叠加后坐力会产生镜头跳变；若组件自行 Tick，执行顺序与玩家鼠标输入不同步；玩家连发过程中主动向下压枪后，若停火仍按全额累计量自动回正，会出现准星向下“过冲”。
- **处理方法**：关闭 `URecoilComponent` 自身 Tick，在 `AShooterPlayerController::UpdateRotation` 中统一按「保存原始鼠标输入 → `ConsumeRecoil` 按 `KickDuration` 分帧施加并累计待恢复量 → `ApplyRecoilCompensation` 用反向手动输入按幅值抵消待恢复量 → 满足 `RecoveryDelay` 后执行 `RecoverRecoil`」的顺序驱动；步枪与手枪各自绑定独立的垂直/水平 `UCurveFloat` 曲线及 `ADSMultiplier`。
- **实际效果**：连发视角上扬与水平摆动平滑自然，开镜后坐力收敛清晰；不压枪时停火自动回正，主动压枪时对应减小或消除自动回正幅度，避免反向过冲。
- **相关源码**：[`RecoilComponent.h`](Source/FPS/Public/Recoil/RecoilComponent.h) · [`RecoilComponent.cpp`](Source/FPS/Private/Recoil/RecoilComponent.cpp) · [`ShooterPlayerController.cpp`](Source/FPS/Private/Player/ShooterPlayerController.cpp) · 原理详见 [`Docs/Recoil.md`](Docs/Recoil.md)

### 2. 客户端弹药预测与服务端校正

- **遇到的问题**：等待服务端回包再扣弹药会导致高延迟下手感滞后；直接用服务端回传弹药覆盖本地值则会在连发期间引发 HUD 弹药回跳。
- **处理方法**：客户端在 `AWeapon::Local_Fire` 中立即预扣 `Ammo` 并递增未确认计数 `Sequence`；服务端权威扣弹后通过 `Multicast_FireWeapon` 返回 `AuthAmmo`，拥有者客户端在 `AWeapon::Rep_Fire` 中按 `Ammo = AuthAmmo - (--Sequence)` 对齐，并在发生偏差时刷新 UI。备弹池仅存服务端，按 `COND_OwnerOnly` 只复制当前武器备弹。
- **实际效果**：客户端开火与弹药显示即时响应，连续开火期间减少由网络往返导致的弹药数字回跳。
- **相关源码**：[`Weapon.cpp`](Source/FPS/Private/Weapon/Weapon.cpp) · [`CombatComponent.cpp`](Source/FPS/Private/Combat/CombatComponent.cpp) · 原理详见 [`Docs/Networking.md`](Docs/Networking.md)

### 3. 切枪动画、网络状态同步与持续开火衔接

- **遇到的问题**：切枪同时依赖本地第一人称切枪蒙太奇淡出与服务端 `CurrentWeapon` 属性复制到达，在网络延迟下若只判断单一条件，容易出现新武器未就绪或切枪后持续按住开火键中断射击。
- **处理方法**：`LocalCycleWeapon` 绑定 `OnMontageBlendingOut`，动画通知触发 `EquipWeapon` 请求服务端切换；在 `OnRep_CurrentWeapon` 与 `BlendOut_CycleWeapon` 两处共同汇入 `TryFinishedLocalCycle()`，仅当新武器已复制且蒙太奇已淡出时解除 `Cycling` 状态，并检查 `bTriggerPressed` 自动衔接全自动武器连发或空仓换弹。
- **实际效果**：按动画与复制状态双条件汇合切换武器，避免新武器未就绪时提前解锁开火，并可在持续按住开火键时衔接自动武器连发。
- **相关源码**：[`CombatComponent.cpp`](Source/FPS/Private/Combat/CombatComponent.cpp) · [`Networking.md`](Docs/Networking.md)

### 4. 武器配置、双视角表现与战斗 HUD

- **遇到的问题**：多武器动画、握持点、准星参数若硬编码在角色或战斗组件内，扩展武器与维护角色/UI 生命周期（如死亡重生更换 Pawn）成本高。
- **处理方法**：使用 `UWeaponData`（`UDataAsset`）配合原生 `FGameplayTag` 统一映射 1P/3P 动画、蒙太奇与握持插槽；通过 `IPlayerInterface` 解耦组件间依赖；`UShooterReticle` 与 `UReserveAmmo` 监听 `OnPossessedPawnChanged` 自动完成委托重绑，并驱动动态材质实现准星扩散、瞄准敌人变红与弹药弧更新。
- **实际效果**：步枪/手枪切换时动画、准星形态、动态材质与备弹显示自动联动，角色死亡重生后 HUD 订阅正常恢复。
- **相关源码**：[`WeaponData.h`](Source/FPS/Public/Data/WeaponData.h) · [`ShooterCharacter.cpp`](Source/FPS/Private/Character/ShooterCharacter.cpp) · [`ShooterReticle.cpp`](Source/FPS/Private/UI/ShooterReticle.cpp) · 详见 [`Docs/Gameplay.md`](Docs/Gameplay.md)

---

## 实机截图

| 第一人称战斗与动态 HUD | 后坐力与手动压枪对比 |
| :---: | :---: |
| ![第一人称战斗与动态HUD](Media/Screenshots/01_combat_hud.jpg) | ![后坐力与压枪对比](Media/Screenshots/02_recoil_compare.jpg) |
| **双端多人联机同步** | **命中受击与击杀反馈** |
| ![多人联机同步](Media/Screenshots/03_multiplayer_sync.jpg) | ![受击与击杀反馈](Media/Screenshots/04_hit_elim_feedback.jpg) |

---

## 项目结构

```text
UE5-Multiplayer-FPS/
├── README.md                  # 项目概览与演示入口
├── Source/                    # UE5 C++ 核心源码（43 个文件）
│   └── FPS/
│       ├── Public/            # 角色、战斗、武器、后坐力、生命、击杀、数据资产与 UI 头文件
│       └── Private/           # 对应 C++ 实现
├── Docs/                      # 与源码对应的专题技术文档
│   ├── Recoil.md              # 后坐力曲线与手动压枪补偿设计
│   ├── Networking.md          # 弹药预测校正、切枪同步与已知局限
│   └── Gameplay.md            # 组件架构、接口解耦与双视角表现
├── Media/                     # 演示视频封面与精选实机截图
│   ├── Cover.jpg
│   └── Screenshots/
└── .gitignore
```

---

## 运行条件与公开内容范围

- 本仓库为 **C++ 源码与技术展示版本**，仅包含自编与整理后的 `Source/` 源码、技术文档及实机演示素材。
- 为遵守引擎与第三方美术资产许可协议，仓库**不包含** `Content/` 中的模型、动画、贴图、音效、蓝图、关卡以及编辑器插件，因此**不保证仅凭本仓库即可独立编译并运行完整游戏**。
- 仓库暂不附加开源许可证，仅用于个人学习展示与求职技术交流。

---

## 学习参考与资源归属说明

- **课程参考**：项目的基础多人 FPS 框架（角色控制、双视角动画、开火/换弹/切枪流程、弹药预测、生命值与特殊击杀统计）参考并学习自 Stephen Ulibarri（Druid Mechanics）的 *Unreal Engine 5 C++ Multiplayer First Person Shooter* 课程。
- **个人扩展**：在此基础上独立设计并实现了视角后坐力与手动压枪补偿系统（`URecoilComponent`、`FRecoilSettings`、步枪/手枪四条连发后坐力曲线及 `ShooterPlayerController::UpdateRotation` 帧内有序驱动），并进行了本地双人联机实机测试与演示录制。
- **演示视频中的美术与音效资源**：演示画面与音频中使用的角色、武器、特效、基础地图网格与音效资产来源于 Unreal Engine / 课程示例资源，归原版权方所有，未随本仓库重新分发。
