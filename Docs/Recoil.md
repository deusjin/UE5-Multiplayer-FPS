# 后坐力与手动压枪补偿系统

本项目在课程原有射击流程之外，独立设计与实现了视角后坐力与手动压枪补偿系统，核心代码位于：

- [`Source/FPS/Public/Recoil/RecoilComponent.h`](../Source/FPS/Public/Recoil/RecoilComponent.h)
- [`Source/FPS/Private/Recoil/RecoilComponent.cpp`](../Source/FPS/Private/Recoil/RecoilComponent.cpp)
- [`Source/FPS/Private/Player/ShooterPlayerController.cpp`](../Source/FPS/Private/Player/ShooterPlayerController.cpp)（`UpdateRotation`）
- [`Source/FPS/Public/Weapon/Weapon.h`](../Source/FPS/Public/Weapon/Weapon.h)（`FRecoilSettings`）

> 说明：本系统实现的是**基于控制旋转（`RotationInput`）的视角后坐力与回正**，不包含独立的弹道扩散或物理抛射体模拟。

---

## 设计目标与遇到的问题

1. **避免瞬时视角跳变**：若开火瞬间一次性叠加全部 Pitch/Yaw 偏移，镜头会出现明显跳帧感。
2. **避免组件 Tick 顺序不确定**：如果后坐力组件自行 Tick，可能与 `PlayerController` 消费鼠标输入的时间点错位，导致视角抖动或压枪抵消不准确。
3. **防止手动压枪后“向下回弹”**：玩家在连发过程中向下拉鼠标压枪，如果停火后仍按完整累计后坐力自动回正，准星会被拉到初始瞄准点下方。
4. **不同枪械与开镜状态差异化**：自动步枪连发与半自动手枪点射需要不同曲线与节奏，开镜（ADS）需要按比例收敛后坐力。

---

## 核心实现

### 1. 数据驱动参数与连发曲线

每把武器通过 `AWeapon::RecoilSettings`（`FRecoilSettings`）配置独立参数，并通过 `UCurveFloat` 资产按连发序号（`ShotIndex`）查表获取倍率：

| 参数 | 步枪（`BP_Rifle`） | 手枪（`BP_Pistol`） | 说明 |
| --- | ---: | ---: | --- |
| `FireTime` | `0.10 s` | `0.16 s` | 开火间隔（步枪全自动 / 手枪半自动） |
| `VerticalRecoil` / `MaxVerticalRecoil` | `0.60` / `1.50` | `1.40` / `3.00` | 单发基础垂直后坐力与对称限幅 |
| `HorizontalRecoil` / `MaxHorizontalRecoil` | `0.20` / `0.50` | `0.12` / `0.40` | 单发基础水平后坐力与对称限幅 |
| `KickDuration` | `0.07 s` | `0.055 s` | 单发后坐力分帧施加时长 |
| `RecoveryDelay` / `RecoverySpeed` | `0.20 s` / `10.0` | `0.10 s` / `10.0` | 停火后延迟回正时间与回正速率 |
| `ADSMultiplier` | `0.60` | `0.80` | 开镜状态下的后坐力缩放倍率 |
| `BurstResetTime` | `0.35 s` | `0.30 s` | 超过该停火间隔后重置 `ShotIndex` |

本地开火触发 `UCombatComponent::OnRecoilGenerated` 时，`URecoilComponent::OnRecoilGenerated` 判断距上次开火时间是否小于 `BurstResetTime` 以递增或重置 `ShotIndex`，通过 `IPlayerInterface::Execute_IsAiming` 读取开镜状态，采样垂直/水平曲线并对称 Clamp 到 `[-Max, Max]` 后压入 `ActiveRecoils` 队列。

### 2. 帧内确定性执行顺序

`URecoilComponent` 关闭自身 Tick（`PrimaryComponentTick.bCanEverTick = false`），统一由 `AShooterPlayerController::UpdateRotation(float DeltaTime)` 在调用 `Super::UpdateRotation` 前驱动：

```mermaid
flowchart LR
    A["保存本帧玩家原始鼠标输入 OriginRotationInput"] --> B{"ActiveRecoils 非空?"}
    B -- 是 --> C["ConsumeRecoil(DeltaTime)<br/>按时间片分帧施加并累计 RemainingRecoveryRecoil"]
    B -- 否 --> D["ApplyRecoilCompensation(OriginRotationInput)<br/>反向输入按幅度抵消待恢复量"]
    C --> D
    D --> E{"停火达到 RecoveryDelay<br/>且本帧未施加新后坐力?"}
    E -- 是 --> F["RecoverRecoil(DeltaTime)<br/>以 RecoverySpeed 平滑扣减 RemainingRecoveryRecoil"]
    E -- 否 --> G["Super::UpdateRotation(DeltaTime)"]
    F --> G
```

### 3. 多发重叠分帧施加（`ActiveRecoils`）

连发射击间隔（如 `0.10 s`）与单发后坐力持续时间（`KickDuration`）相互独立。`CalculateCurrentRecoils` 逆序遍历 `ActiveRecoils`，按 `min(DeltaTime, remaining) / Duration` 计算每发子弹本帧贡献的偏移量；已完成的条目用 `RemoveAtSwap` 移除，避免数组搬移。实际施加的增量同步累加到 `RemainingRecoveryRecoil`。

### 4. 手动压枪抵消自动回正（`ApplyRecoilCompensation`）

玩家输入与当前待恢复后坐力符号相反（`RemainingRecoveryRecoil * ManualCompensation < 0`）时，说明玩家正在主动反向压枪。此时调用 `CalculateSignedStep` 在不越过零点的前提下扣减对应轴的 `RemainingRecoveryRecoil`：

- 不压枪：停火满 `RecoveryDelay` 后，视角沿累计方向平滑回正。
- 部分压枪：自动回正只补足未被玩家手动抵消的剩余部分。
- 充分压枪：`RemainingRecoveryRecoil` 归零，停火后不会出现反向“点头”过冲。

### 5. 生命周期联动

在 `AShooterCharacter::BeginPlay()` 中绑定战斗与生命组件事件：

- `OnWeaponChanged` / `OnDeathStart` → `ResetRecoil()`（清空未施加队列、待恢复量与连发序号）
- `OnReloadStarted` → `ResetBurst()`（仅重置连发序号）
