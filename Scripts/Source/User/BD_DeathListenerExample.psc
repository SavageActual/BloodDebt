Scriptname BD_DeathListenerExample extends Quest
{Minimal example of the v2 death event. Attach to a start-game-enabled quest
 to test the DLL before the full death sequence exists.
 Respawns the player where they stand after 3 seconds.}

Event OnInit()
    Setup()
EndEvent

; Quest scripts do not receive OnPlayerLoadGame; a player alias script does.
; For this test, call Setup() again from the console after loading:
;   cqf <quest editor id> Setup
Function Setup()
    If BD_Native.GetVersion() < 2
        Debug.Trace("BloodDebt: v2 DLL not loaded")
        Return
    EndIf
    RegisterForExternalEvent("BloodDebt_PlayerDowned", "OnPlayerDowned")
    BD_Native.SetDeathInterception(True)
    Debug.Notification("Blood Debt v2: death interception on")
EndFunction

Function OnPlayerDowned(Actor akKiller, Float afDamage)
    Actor player = Game.GetPlayer()
    player.SetGhost(True)

    If akKiller
        Debug.Notification("Downed by " + akKiller.GetDisplayName())
        akKiller.StopCombat()
    Else
        Debug.Notification("Downed (no NPC killer)")
    EndIf

    Utility.Wait(3.0)
    player.ResetHealthAndLimbs()
    player.SetGhost(False)
    BD_Native.EndDeathSequence()
EndFunction
