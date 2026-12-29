// День сменяет ночь. Солнце, небо, звёзды и туман меняются сами. Повесь на любой объект.
export let minutes = 3;
export let start = 9;
export let clock = true;
// Все лампы с этой меткой ночью включаются.
export let lamps = "Lamp";

function Start() {
    World.hour = start;
    World.dayLength = minutes * 60;
}

function Update() {
    if (Time.Ready("лампы", 1)) {
        for (const lamp of GameObject.FindGameObjectsWithTag(lamps)) lamp.intensity = World.isNight ? 2 : 0;
    }
    if (!clock) return;
    const h = Mathf.Floor(World.hour);
    const m = Mathf.Floor((World.hour - h) * 60);
    UI.Text(Screen.width - 90, 20, `${String(h).padStart(2, "0")}:${String(m).padStart(2, "0")}`, 28);
}
