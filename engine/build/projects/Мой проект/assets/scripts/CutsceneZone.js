// Включает катсцену, когда сюда заходит игрок. Физика объекта: «Сквозной».
// Катсцена делается на панели «Проект», «Катсцены». Здесь впиши её имя.
export let cutscene = "Катсцена 1";
export let once = true;
export let need = "";          // имя значения: без него не включится, например ключ
export let message = "";       // что сказать, если его нет

let done = false;

function OnTriggerEnter(other) {
    if (done || !other.CompareTag("Player")) return;
    if (need != "" && !Save.Get(need, false)) {
        if (message != "") UI.Message(Lang.Get(message), 3);
        return;
    }
    done = once;
    Cutscene.Play(cutscene);
}
