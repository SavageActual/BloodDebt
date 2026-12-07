Scriptname BD_Native Native Hidden
{Natives provided by BloodDebt.dll v2 (F4SE, Fallout 4 1.10.163). Check GetVersion() >= 2 before relying on them.}

; Returns the DLL's API version (2 for this build). A call to a missing native
; fails and returns 0, so 0 means the DLL is not installed or did not load.
Int Function GetVersion() Global Native

; ---------------------------------------------------------------------------
; Weapon, ammo and XP (unchanged from v1)
; ---------------------------------------------------------------------------

; Moves akFrom's equipped primary weapon (exact instance) to akTo, equips it if
; abEquip, then adds the weapon's NPC Add Ammo List x aiAmmoMult.
; Returns: >= 0 ammo given | -1 no weapon | -2 quest item | -3 move failed
Int Function TransferWeaponAndAmmo(Actor akFrom, Actor akTo, Int aiAmmoMult = 10, Int aiFallbackRounds = 10, Bool abEquip = True) Global Native

; aiMode: 0 = auto, 1 = lifetime XP, 2 = XP into the current level
Int Function GetXPIntoCurrentLevel(Int aiMode = 0) Global Native
Int Function ResetXPToLevelFloor(Int aiMode = 0) Global Native

; ---------------------------------------------------------------------------
; v2: native death interception
;
; The DLL hooks the player's kill. When interception is on and the player would
; die, the death is cancelled, the player is held at 1 HP, and the external event
; "BloodDebt_PlayerDowned" fires. Register for it from any script:
;
;     RegisterForExternalEvent("BloodDebt_PlayerDowned", "OnPlayerDowned")
;
;     Function OnPlayerDowned(Actor akKiller, Float afDamage)
;         ; akKiller is None for falls, radiation, your own grenade, etc.
;     EndFunction
;
; While a death is pending, further lethal hits are swallowed. Finish every
; pending death with EndDeathSequence() (respawned) or KillPlayer() (true death).
; If neither happens within the timeout, the next lethal hit is a vanilla death.
; ---------------------------------------------------------------------------

; Off by default. Turn on after registering for the event (OnInit and OnPlayerLoadGame).
Function SetDeathInterception(Bool abEnabled) Global Native
Bool Function IsDeathInterceptionOn() Global Native

; True between the event firing and EndDeathSequence/KillPlayer.
Bool Function IsDeathPending() Global Native

; Real seconds a pending death may last before the fail-safe allows a vanilla death. 5-300, default 30.
Function SetDeathSequenceTimeout(Float afSeconds) Global Native

; Respawn done: the next lethal hit starts a new death sequence.
Function EndDeathSequence() Global Native

; True death: runs the game's own kill on the player, credited to akKiller.
Function KillPlayer(Actor akKiller) Global Native
