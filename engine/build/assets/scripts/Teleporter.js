// Переносит игрока к другому такому же объекту. Физика: «Сквозной». В поле to перетащи второй портал.
export let to;
export let wait = 1.5;

function OnTriggerEnter(other) {
    if (to == null || !other.CompareTag("Player") || Time.time < Save.Get("портал", 0)) return;
    // Не сразу обратно.
    Save.Set("портал", Time.time + wait);
    Effects.Play("Телепорт", transform.position);
    Effects.Play("Телепорт", to.position);
    Screen.Flash(Color.cyan, 0.4);
    Sound.Play("key", 0.7, 1.5);
    other.position = to.position;
}
