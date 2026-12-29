// Замедление времени: держи Q. Повесь на игрока.
export let speed = 0.25;
export let seconds = 4;
let left = 4;

function Start() {
    left = seconds;
}

function Update() {
    if (Time.timeScale == 0) return;
    const on = Input.GetKey("q") && left > 0;
    left = Mathf.Clamp(left + (on ? -1 : 0.5) * Time.unscaledDeltaTime, 0, seconds);
    Time.timeScale = Mathf.MoveTowards(Time.timeScale, on ? speed : 1, Time.unscaledDeltaTime * 4);
    World.saturation = Mathf.Map(Time.timeScale, speed, 1, 0.5, 1);
    if (left < seconds) UI.Circle(Screen.width / 2, Screen.height - 60, 22, left / seconds, Color.cyan, 5);
}
