# 核心玩法架构与模块说明

本项目以组件化与接口解耦的方式组织角色、战斗、后坐力、生命值、击杀统计与 HUD 模块。

---

## 1. 组件与职责划分

| 模块 | 主要源文件 | 职责 |
| --- | --- | --- |
| 角色控制与相机 | [`ShooterPlayerController.cpp`](../Source/FPS/Private/Player/ShooterPlayerController.cpp) | Enhanced Input 移动/视角/跳跃/蹲伏绑定；`UpdateRotation` 驱动后坐力与回正；死亡/重生时开关输入映射上下文 |
| 角色载体与动画参数 | [`ShooterCharacter.cpp`](../Source/FPS/Private/Character/ShooterCharacter.cpp) | 维护 `Mesh1P`（仅自己可见）与 `Mesh3P`（仅他人可见）；计算 `FABRIK_SocketTransform`、原地转身 `AO_Yaw` 与扫射偏移 `MovementOffsetYaw`；协调死亡与 3 秒重生请求 |
| 战斗管理 | [`CombatComponent.cpp`](../Source/FPS/Private/Combat/CombatComponent.cpp) | 管理武器库存生成与切换、开火定时器与全自动/半自动模式、瞄准、换弹、备弹池、命中上报及受击反应 |
| 武器对象 | [`Weapon.cpp`](../Source/FPS/Private/Weapon/Weapon.cpp) | 维护 1P/3P 武器骨骼网格体与动态材质实例（准星/弹药计数器）、视点球形扫掠检测（`ECC_Weapon`）、本地预测与校正 |
| 后坐力组件 | [`RecoilComponent.cpp`](../Source/FPS/Private/Recoil/RecoilComponent.cpp) | 曲线查表、分帧施加、停火自动回正与手动压枪抵消 |
| 生命与死亡 | [`HealthComponent.cpp`](../Source/FPS/Private/Health/HealthComponent.cpp) | 权威生命值扣减、血条变更委托与 `DeathState` 状态切换 |
| 击杀与特殊淘汰统计 | [`EliminationComponent.cpp`](../Source/FPS/Private/Elimination/EliminationComponent.cpp)、[`ShooterGameStateBase.cpp`](../Source/FPS/Private/Game/ShooterGameStateBase.cpp)、[`ShooterPlayerState.cpp`](../Source/FPS/Private/Player/ShooterPlayerState.cpp) | 服务端统计命中/未命中、爆头、3 秒内瞬时连杀、5 连杀 Streak、终结连杀、复仇、一血与领先者易主；以 `uint16` 位掩码编码并通过队列按间隔弹出提示 |
| 战斗 HUD | [`ShooterReticle.cpp`](../Source/FPS/Private/UI/ShooterReticle.cpp)、[`ReserveAmmo.cpp`](../Source/FPS/Private/UI/ReserveAmmo.cpp)、[`ScoreWidget.cpp`](../Source/FPS/Private/UI/Elims/ScoreWidget.cpp)、[`SpecialElim.cpp`](../Source/FPS/Private/UI/Elims/SpecialElim.cpp) | 动态材质驱动准星缩放与瞄准敌人变红、弹匣进度/备弹显示、分数与特殊击杀提示 |

---

## 2. 数据驱动与解耦方式

- **`UWeaponData`（`UDataAsset`）+ `FGameplayTag`**：使用原生 Gameplay Tag（`Weapon.Type.Rifle`、`Weapon.Type.Pistol`）作为索引键，将握持插槽名、第一/第三人称动画集（待机、瞄准偏移、扫射混合空间）及角色/武器蒙太奇与 C++ 逻辑解耦。
- **`IPlayerInterface`**：`UCombatComponent`、`AWeapon`、`URecoilComponent` 等模块通过接口访问角色的 1P/3P 骨骼网格体、武器附着点、瞄准状态、动画通知及伤害入口，避免组件之间直接耦合到具体蓝图或角色子类。
- **委托驱动 UI**：HUD 控件订阅 `OnPossessedPawnChanged` 自动完成新旧 `UCombatComponent` 的委托解绑与重绑，适配角色死亡重生后的 Pawn 替换。

---

## 3. 武器与动画表现

- **双骨骼网格体分离**：`AShooterCharacter` 与 `AWeapon` 均分别维护 `Mesh1P` 与 `Mesh3P`，通过 `bOnlyOwnerSee` / `bOwnerNoSee` 与 `SetHiddenInGame` 区分本地第一人称与远端第三人称显示。
- **左手握持对齐（FABRIK）**：每帧读取武器 `Mesh3P` 上的 `FABRIK_Socket` 世界变换，转换到角色右手骨骼局部空间供第三人称动画蓝图进行左手 IK 对齐。
- **动态准星反馈**：`UShooterReticle` 将开火扩散、开镜收缩与准星对准玩家三组偏移量分通道插值叠加，并动态更新材质参数 `RoundedCornerScale`、`ShapeCutThickness` 与 `Inner_RGBA`（瞄准玩家时变红）。
