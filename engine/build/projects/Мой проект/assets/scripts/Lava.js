// Обжигает объект с меткой Player: вызывает Hurt() в его скрипте.
function OnTriggerStay(other) {
    if (other.CompareTag("Player")) other.Hurt();
}
