// Когда касается Player, открывает другую сцену. Пусто: начать эту заново.
public string scene = "";

void OnTriggerEnter(Collider other)
{
    if (!other.CompareTag("Player")) return;
    Sound.Play("win");
    if (scene == "") Game.Restart();
    else SceneManager.LoadScene(scene);
}
