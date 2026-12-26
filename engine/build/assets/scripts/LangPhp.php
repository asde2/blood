<?php
// PHP. Кубик перебирает цвета из списка.
class LangPhp extends Script {
    public $pause = 0.7;
    private $next = 0;
    private $now = 0;
    private $colors = ['красный' => [1, 0.3, 0.3], 'зелёный' => [0.3, 0.9, 0.4], 'синий' => [0.3, 0.5, 1]];

    function update() {
        if (Time::$time < $this->next) return;
        $this->next = Time::$time + $this->pause;
        $this->now = ($this->now + 1) % count($this->colors);
        [$r, $g, $b] = array_values($this->colors)[$this->now];
        $this->transform->color = new Color($r, $g, $b);
    }

    function onTriggerEnter($other) {
        if (!$other->CompareTag('Player')) return;
        $name = array_keys($this->colors)[$this->now];
        Events::Emit('привет', "PHP, сейчас я $name");
    }
}
