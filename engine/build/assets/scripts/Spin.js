// Крутит объект.
export let speed = 90;

function Update() {
    transform.Rotate(0, speed * Time.deltaTime, 0);
}
