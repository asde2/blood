// Dart. Кубик катится: крутится сразу по двум осям.
class LangDart extends Script {
  double speed = 80;
  int _touches = 0;

  void update() => transform.Rotate(speed * Time.deltaTime, speed * 0.5 * Time.deltaTime, 0);

  void onTriggerEnter(GameObject other) {
    if (!other.CompareTag('Player')) return;
    _touches++;
    speed = -speed;
    Events.Emit('привет', 'Dart, теперь кручусь ${speed > 0 ? 'вперёд' : 'назад'}, касаний $_touches');
  }
}
