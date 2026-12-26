// Кнопка: щелчок по объекту открывает другую сцену.
// Удобно для своего меню: повесь на «Надпись».
public string scene = "Сцена 1";

void OnMouseDown()
{
    Sound.Play("click");
    SceneManager.LoadScene(scene);
}
