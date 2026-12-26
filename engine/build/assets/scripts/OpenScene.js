// Кнопка: щелчок по объекту открывает другую сцену.
// Удобно для своего меню: повесь на «Надпись».
export let scene = "Сцена 1";

function OnMouseDown() {
    Sound.Play("click");
    SceneManager.LoadScene(scene);
}
