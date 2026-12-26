// C. Кубик мигает: то красный, то белый.
#define MOST 3

float pause = 0.5;
static float next = 0;
static int blinks = 0;
static int touches[MOST];

void update(void) {
    if (Time.time < next) return;
    next = Time.time + pause;
    blinks++;
    transform->color = blinks % 2 == 0 ? Color.red : Color.white;
}

void on_trigger_enter(GameObject *other) {
    char text[50];
    if (!other->CompareTag("Player")) return;
    touches[blinks % MOST]++;
    sprintf(text, "C, миганий: %d", blinks);
    Events.Emit("привет", text);
}
