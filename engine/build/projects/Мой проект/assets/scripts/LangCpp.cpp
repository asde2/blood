// C++. Кубик ездит по точкам из списка.
#include <vector>

class LangCpp : public Script {
public:
    float speed = 1.5f;

private:
    std::vector<Vector3> points;
    int now = 0;

    void start() {
        Vector3 home = transform->position;
        points.push_back(home + Vector3(-0.7f, 0, 0));
        points.push_back(home + Vector3(0.7f, 0, 0));
        points.push_back(home + Vector3(0, 0.9f, 0));
    }

    void update() {
        Vector3 to = points[now];
        transform->position = Vector3::MoveTowards(transform->position, to, speed * Time::deltaTime);
        if (Vector3::Distance(transform->position, to) < 0.01f) now = (now + 1) % points.size();
    }

    void onTriggerEnter(GameObject* other) {
        if (other->CompareTag("Player")) Events::Emit("привет", "C++, точка " + to_string(now));
    }
};
