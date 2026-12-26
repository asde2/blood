' Visual Basic. Кубик поворачивается рывками, как стрелка часов.
Public Class LangBasic
    Inherits Script

    Public Pause As Single = 0.5
    Private nextTime As Single = 0
    Private turns As Integer = 0

    Sub Update()
        If Time.time < nextTime Then Exit Sub
        nextTime = Time.time + Pause
        turns += 1
        transform.eulerAngles = New Vector3(0, (turns Mod 12) * 30, 0)
    End Sub

    Sub OnTriggerEnter(other As GameObject)
        If Not other.CompareTag("Player") Then Return
        Events.Emit("привет", $"Visual Basic, сейчас {turns Mod 12} ч.")
    End Sub
End Class
