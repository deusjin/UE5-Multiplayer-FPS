# 网络同步与预测校正设计

本项目的联机逻辑采用 Unreal Engine 的 Server-Authoritative（服务端权威）复制与 RPC 模型，主要分布于：

- [`Source/FPS/Private/Combat/CombatComponent.cpp`](../Source/FPS/Private/Combat/CombatComponent.cpp)
- [`Source/FPS/Private/Weapon/Weapon.cpp`](../Source/FPS/Private/Weapon/Weapon.cpp)
- [`Source/FPS/Private/Health/HealthComponent.cpp`](../Source/FPS/Private/Health/HealthComponent.cpp)
- [`Source/FPS/Private/Elimination/EliminationComponent.cpp`](../Source/FPS/Private/Elimination/EliminationComponent.cpp)
- [`Source/FPS/Private/Player/ShooterPlayerState.cpp`](../Source/FPS/Private/Player/ShooterPlayerState.cpp)

---

## 1. 客户端弹药预测与服务端校正

### 问题

如果每次开火都等待服务端确认后再扣减弹药和更新 UI，高延迟下客户端会出现明显的反馈滞后；而直接用服务端返回的权威弹药覆盖本地弹药，又会在连续开火时因网络往返延迟导致弹药数字回跳。

### 实现方式

- **本地预扣**：客户端在 `AWeapon::Local_Fire` 中立即扣减本地 `Ammo`，并在 `NM_Client` 下递增未确认射击计数器 `Sequence`。
- **服务端权威扣减**：服务端在 `Server_FireWeapon_Implementation` 中校验存活状态与弹药后执行 `AuthFire()`，通过 `Multicast_FireWeapon(Hit, CurrentWeapon->Ammo)` 广播权威剩余弹药 `AuthAmmo`。
- **差值校正**：拥有者客户端收到 `Multicast_FireWeapon` 后调用 `AWeapon::Rep_Fire(AuthAmmo)`：

```cpp
Ammo = AuthAmmo;
--Sequence;
Ammo -= Sequence;
```

通过扣除尚未收到回包的 `Sequence` 次开火，将服务端历史状态与客户端当前预测对齐；仅当校正前后 `Ammo` 发生变化时，才触发 UI 委托刷新弹药计数器与备弹文本。

```mermaid
sequenceDiagram
    participant Client as 本地客户端 (Owning Client)
    participant Server as 服务端 (Authority)
    participant Remote as 其他客户端 (Simulated Proxy)

    Client->>Client: Local_Fire: Ammo--, Sequence++ (立即播放1P动画/特效并更新HUD)
    Client->>Server: Server_FireWeapon(Hit)
    Server->>Server: 校验存活与弹药, AuthFire(), 判定命中/爆头/击杀
    Server-->>Client: Multicast_FireWeapon(Hit, AuthAmmo)
    Server-->>Remote: Multicast_FireWeapon(Hit, AuthAmmo)
    Client->>Client: Rep_Fire: Sequence--, Ammo = AuthAmmo - Sequence (偏差时刷新HUD)
    Remote->>Remote: Local_Fire(..., false) + 播放3P开火蒙太奇
```

### 备弹同步策略

- 服务端在 `UCombatComponent::ReservedAmmo`（`TMap<FGameplayTag, int32>`）中按武器类型维护权威备弹。
- 仅将当前持有武器的备弹数 `CurrentReservedAmmo` 通过 `COND_OwnerOnly` 复制给拥有者客户端，减少无关流量。
- 换弹完成（`Notify_ReloadWeapon`）时，由服务端计算实际装填量并通过 `Client_ReloadWeapon(NewWeaponAmmo, NewCarriedAmmo)` 同步给拥有者。

---

## 2. 切枪动画与网络状态同步

### 问题

切枪流程同时依赖两个异步完成条件：本地第一人称切枪蒙太奇播完淡出，以及服务端切换 `CurrentWeapon` 后属性复制回客户端。若仅依赖其中一个条件，在网络抖动或连发状态下可能出现新武器尚未就绪就提前解禁开火，或切枪完成后玩家仍按住左键却无法继续射击。

### 实现方式

1. 玩家触发 `Initiate_CycleWeapon()` 后，本地立即播放切枪蒙太奇、将当前和目标武器状态置为 `WeaponStatus::Cycling`，绑定 `OnMontageBlendingOut`（`BlendOut_CycleWeapon`），并通过 `Server_CyclingWeapon` → `Multicast_StartCyclingWeapon` 通知远端播放第三人称切枪动作。
2. 动画通知 `Notify_CycleWeapon()` 触发时，标记 `bEquipRequested = true` 并请求服务端执行 `EquipWeapon`（客户端经 `Server_EquipWeapon`）。
3. 服务端切换 `CurrentWeapon` 并更新 `CurrentReservedAmmo`，客户端收到 `OnRep_CurrentWeapon` 后附着新武器、刷新准星与弹药 UI，并调用 `TryFinishedLocalCycle()`。
4. `BlendOut_CycleWeapon` 淡出时解除委托绑定并同样调用 `TryFinishedLocalCycle()`。
5. `TryFinishedLocalCycle()` 充当双条件汇合点：只有当**新武器已完成复制且切枪蒙太奇已淡出**时，才将武器恢复为 `WeaponStatus::Idle` 并更新 `CurrentWeaponIndex`；若此时 `bTriggerPressed` 为真且为全自动武器且有弹药，直接衔接 `Local_FireWeapon()`，若弹匣为空且有备弹则自动发起换弹。

---

## 3. 属性复制条件与表现同步

| 属性 / RPC | 复制方式 / 条件 | 说明 |
| --- | --- | --- |
| `Inventory`, `CurrentWeapon` | `DOREPLIFETIME` / `OnRep_CurrentWeapon` | 同步武器库存与当前装备状态 |
| `bAiming` | `COND_SkipOwner` | 本地由 `Local_Aim` 即时响应，跳过拥有者避免状态回弹 |
| `CurrentReservedAmmo` | `COND_OwnerOnly` | 仅当前玩家 HUD 需要显示备弹数 |
| `DeathState` | `DOREPLIFETIME` (`OnRep_DeathState`) | 广播死亡状态，触发输入禁用、碰撞屏蔽与死亡表现 |
| `CurrentHealth`, `MaxHealth` | `COND_OwnerOnly` | 仅向拥有者同步生命值用于血条更新 |
| `Multicast_HitReact` | `NetMulticast, Reliable` | 向非本地视角播放第三人称受击蒙太奇 |
| `Client_SpecialElim` / `Client_NormalElim` / `Client_LostTheLead` | `Client, Reliable` | 服务端向对应玩家推送得分更新与特殊击杀提示 |

---

## 4. 已知局限与后续可改进方向

- **命中判定信任客户端**：当前 `Server_FireWeapon(const FHitResult& Hit)` 直接接收客户端上传的射线命中结果，未实现服务端二次射线校验或延迟补偿（Server Rewind）。
- **高频表现类 RPC 通道**：`Multicast_FireWeapon` 当前标记为 `Reliable`，在生产环境中通常会将纯视觉/音效多播与权威弹药同步拆分为 `Unreliable` 多播 + `Client` 校正，以降低可靠通道阻塞风险。
- **准星瞄准敌人检测频率**：`UCombatComponent::UpdateTargetingPlayerStatus` 当前在本地客户端每帧执行一次射线检测，可进一步降频为固定间隔 Timer。
