// Когда касается Player, открывает другую сцену. Пусто: начать эту заново.
export let scene = "";

function OnTriggerEnter(other) {
    if (!other.CompareTag("Player")) return;
    Sound.Play("win");
    if (scene == "") Game.Restart();
    else SceneManager.LoadScene(scene);
}
