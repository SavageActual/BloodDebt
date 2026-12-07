Scriptname BD_Native Native Hidden
{Natives provided by BloodDebt.dll (F4SE). Check GetVersion() > 0 before relying on them.}

; Returns the DLL's API version. A Papyrus call to a missing native fails and
; returns 0, so 0 means the DLL is not installed or did not load.
Int Function GetVersion() Global Native

; Moves akFrom's equipped primary weapon (exact instance: mods, legendary effect,
; name and condition kept) into akTo's inventory, equips it if abEquip, then adds
; the weapon's NPC Add Ammo List result x aiAmmoMult. If the list is missing or
; rolls nothing, aiFallbackRounds x aiAmmoMult of the weapon's own ammo is given.
; If a mod changed the caliber, the instance's ammo is used.
; Returns: >= 0 ammo given | -1 no weapon equipped | -2 quest item (left alone) | -3 move failed
Int Function TransferWeaponAndAmmo(Actor akFrom, Actor akTo, Int aiAmmoMult = 10, Int aiFallbackRounds = 10, Bool abEquip = True) Global Native

; aiMode: 0 = auto, 1 = Experience AV holds lifetime XP, 2 = it holds XP into the current level
Int Function GetXPIntoCurrentLevel(Int aiMode = 0) Global Native

; Sets the player's XP back to the floor of the current level (level never drops).
; Returns the XP removed.
Int Function ResetXPToLevelFloor(Int aiMode = 0) Global Native
