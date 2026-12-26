// Показывает, какой кубик поздоровался. Каждый кубик написан на своём языке.
let text = "Подойди к любому кубику";

function Start() {
    Events.On("привет", x => { text = "Привет! Я " + x; Sound.Play("coin"); });
}

function Update() {
    UI.Box(20, 52, 520, 56, new Vector3(0, 0, 0), 0.55);
    UI.Text(36, 64, text, 26);
}
