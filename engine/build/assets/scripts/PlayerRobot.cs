// Ходьба в 3D с анимациями модели. Физика объекта: «Ходит», модель: robot.glb.
// WASD, пробел, Shift: бег, F: помахать.
public float speed = 3;
public float jump = 1.2f;
public int coins = 0;

void Update()
{
    var cam = Camera.main.transform;
    Vector3 dir = cam.right * Input.GetAxis("Horizontal") + cam.forward * Input.GetAxis("Vertical");
    dir.y = 0;
    bool moving = dir.magnitude > 0.1f;
    bool run = Input.GetKey(KeyCode.LeftShift);

    if (moving)
    {
        dir = dir.normalized;
        transform.LookAt(transform.position + dir);
        Move(dir * (run ? speed * 2 : speed));
    }
    if (Input.GetKeyDown(KeyCode.Space)) Jump(jump);
    if (Input.GetKeyDown(KeyCode.F)) PlayOnce("Wave", 0.2f);

    // Помахать можно только стоя: шаг прерывает.
    if (!transform.isGrounded) CrossFade("Jump", 0.1f);
    else if (moving) CrossFade(run ? "Run" : "Walk", 0.2f);
    else if (transform.currentAnimation != "Wave") CrossFade("Idle", 0.25f);

    UI.Text(20, 20, "WASD: идти   Shift: бежать   Пробел: прыжок   F: помахать   E: сундук");
}
