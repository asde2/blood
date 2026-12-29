// Инвентарь: Tab открывает и закрывает, щелчок выбирает вещь. Повесь на игрока или любой объект.
export let slots = 12;
export let key = "tab";
let open = false;
let chosen = "";

function Start() {
    if (slots > 0) Inventory.Limit(slots);
}

function Update() {
    if (Input.GetKeyDown(key)) {
        open = !open;
        Cursor.visible = open;
    }
    if (!open) return;
    const x = Screen.width / 2 - 207;
    const y = Screen.height / 2 - 100;
    UI.Box(x - 16, y - 50, 446, 260, Color.black, 0.85);
    UI.Text(x, y - 38, "Инвентарь", 24);
    const hit = Inventory.Draw(x, y, 6, 64, chosen);
    if (hit != null) {
        chosen = hit;
        Events.Emit("вещь", hit);
    }
    if (chosen != "" && Inventory.Has(chosen)) {
        UI.Text(x, y + 160, `${chosen}: ${Inventory.Count(chosen)}`, 20);
        if (UI.Button(x + 290, y + 152, 124, 34, "Выбросить")) Inventory.Remove(chosen);
    }
}
