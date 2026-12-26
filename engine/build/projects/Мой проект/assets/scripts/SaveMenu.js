// Сохранения: Tab открывает список с картинками. Повесь на любой объект сцены.
// F: быстро сохранить, G: быстро загрузить. Клавиши и число мест меняются справа.
export let menuKey = "tab";
export let saveKey = "f";
export let loadKey = "g";
export let slots = 5;
export let autosave = 60;      // через сколько секунд сохраняться самой, 0: никогда

let open = false;
let saving = true;
let mouse = false;

function Start() {
    Save.Auto(autosave);
}

function OnLoad() {
    // Сохраняли из открытого меню, поэтому его надо закрыть.
    open = false;
    UI.Message("Игра загружена");
}

function Update() {
    if (Input.GetKeyDown(menuKey) || (open && Input.GetKeyDown("escape"))) Toggle();
    if (Input.GetKeyDown(saveKey)) {
        Save.Game("quick", "Быстрое");
        UI.Message("Сохранено");
    }
    if (Input.GetKeyDown(loadKey) && Save.Has("quick")) Save.Load("quick");
    if (open) Draw();
}

function Toggle() {
    open = !open;
    Time.timeScale = open ? 0 : 1;
    if (open) mouse = Cursor.visible;
    Cursor.visible = open || mouse;
}

function Clock(seconds) {
    const m = Math.floor(seconds / 60);
    return m < 60 ? `${m} мин` : `${Math.floor(m / 60)} ч ${m % 60} мин`;
}

function Draw() {
    const all = Save.List();
    const names = [];
    for (let i = 1; i <= slots; i++) names.push(String(i));
    if (!saving) for (const s of all) if (!names.includes(s.name)) names.push(s.name);

    const w = 620;
    const x = (Screen.width - w) / 2;
    let y = Math.max(20, Screen.height / 2 - 40 - names.length * 41);
    UI.Box(0, 0, Screen.width, Screen.height, new Vector3(0, 0, 0), 0.6);
    if (UI.Button(x, y, 200, 36, saving ? "[Сохранить]" : "Сохранить")) saving = true;
    if (UI.Button(x + 208, y, 200, 36, saving ? "Загрузить" : "[Загрузить]")) saving = false;
    if (UI.Button(x + w - 120, y, 120, 36, "Закрыть")) Toggle();
    y += 50;

    for (const name of names) {
        const s = all.find(e => e.name == name);
        UI.Box(x, y, w, 76, new Vector3(0.1, 0.1, 0.11), 0.95);
        if (s) {
            UI.Image(s.picture, x + 6, y + 6, 114, 64);
            const title = name == "auto" ? "Сама сохранилась" : name == "quick" ? "Быстрое сохранение" : `Место ${name}`;
            UI.Text(x + 132, y + 10, title, 20);
            UI.Text(x + 132, y + 40, `${s.date}   ${s.scene}   ${Clock(s.time)}`, 16);
        } else {
            UI.Text(x + 132, y + 26, `Место ${name}: пусто`, 18);
        }
        if (saving && UI.Button(x + w - 130, y + 8, 122, 28, s ? "Переписать" : "Сохранить")) {
            Save.Game(name);
            UI.Message("Сохранено");
        }
        if (!saving && s && UI.Button(x + w - 130, y + 8, 122, 28, "Загрузить")) {
            Toggle();
            Save.Load(name);
        }
        if (s && UI.Button(x + w - 130, y + 42, 122, 26, "Стереть")) Save.Delete(name);
        y += 82;
    }
}
