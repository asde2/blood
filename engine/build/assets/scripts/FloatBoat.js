// Лодка: плавает в зоне «Вода» и слушается WASD. Физика: «Падает».
export let power = 9;
export let turns = 2.2;

function Update() {
    UI.Text(20, 20, "WASD: плыть", 16);
    if (!gameObject.inWater) return;
    const way = transform.forward;
    way.y = 0;
    rigidbody.AddForce(way.normalized * Input.GetAxis("Vertical") * power * Time.deltaTime);
    gameObject.AddTorque(new Vector3(0, -Input.GetAxis("Horizontal") * turns * Time.deltaTime, 0));
}
