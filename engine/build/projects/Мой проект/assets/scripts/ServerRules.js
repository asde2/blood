// Правила для отдельного сервера: приветствие, счётчик раунда и свои команды в консоли.
// Повесь на пустой объект с «По сети: общий». Без сервера скрипт просто ничего не делает.
export let roundSeconds = 120;
let left = 0;

function Start() {
    left = roundSeconds;
}

function OnPlayerJoined(id) {
    if (!Network.isDedicated) return;
    console.log(`Привет, игрок ${id}`);
    RpcTo(id, "Show", "Добро пожаловать на сервер");
}

// Команды в консоли сервера: round 60, gravity 5
function OnCommand(name, words) {
    if (name == "round") {
        left = words.length > 0 ? words[0] : roundSeconds;
        console.log(`Новый раунд: ${left} с`);
    }
    if (name == "gravity") Rpc("SetGravity", words[0]);
}

function Update() {
    if (!Network.isDedicated) return;
    if (Network.players.length == 0) return;
    const before = Math.ceil(left);
    left -= Time.deltaTime;
    if (Math.ceil(left) != before) Network.Set("время", Math.ceil(left));
    if (left > 0) return;
    left = roundSeconds;
    Rpc("Show", "Новый раунд");
}

function Show(text) {
    UI.Message(text);
}

function SetGravity(value) {
    World.gravity = value;
}
