// Ходьба в 2D с видом сверху. Физика объекта: «Ходит». WASD.
// Кадры ходьбы листаются, пока он идёт: первый и последний кадр в листе.
export let speed = 4;
export let firstFrame = 0;
export let lastFrame = 3;

function Update() {
    const dir = new Vector3(Input.GetAxis("Horizontal"), Input.GetAxis("Vertical"), 0);
    if (dir.magnitude > 0.1) {
        Move(dir.normalized * speed);
        if (dir.x != 0) transform.flipX = dir.x < 0;
        PlayFrames(firstFrame, lastFrame, 8);
    } else {
        PlayFrames(firstFrame, firstFrame, 1);
    }
}
