{
 "version": 1,
 "time": 2,
 "loops": true,
 "layers": [
  {
   "name": "Пламя",
   "source": "Ball",
   "area": {
    "x": 0.55,
    "y": 0.1,
    "z": 0.55
   },
   "rate": 30,
   "life": 0.8,
   "speed": 1.7,
   "spread": 10,
   "size": 0.85,
   "last_size": 0.25,
   "color": {
    "x": 1,
    "y": 0.46,
    "z": 0.1
   },
   "last_color": {
    "x": 0.8,
    "y": 0.1,
    "z": 0.02
   },
   "clear": 0.6,
   "glow": true,
   "bright": 1.0,
   "texture": "fx_flame.png",
   "turned": true,
   "spin": 60,
   "wind": 0.8,
   "lamp": 3.2,
   "lamp_range": 8
  },
  {
   "name": "Искры",
   "source": "Ball",
   "area": {
    "x": 0.5,
    "y": 0.2,
    "z": 0.5
   },
   "rate": 9,
   "life": 1.5,
   "speed": 2.6,
   "spread": 18,
   "size": 0.05,
   "last_size": 0.02,
   "color": {
    "x": 1,
    "y": 0.75,
    "z": 0.35
   },
   "last_color": {
    "x": 1,
    "y": 0.3,
    "z": 0.05
   },
   "glow": true,
   "bright": 3,
   "wind": 4
  },
  {
   "name": "Дым",
   "delay": 0.2,
   "rate": 7,
   "life": 2.4,
   "speed": 1.5,
   "spread": 10,
   "size": 0.5,
   "last_size": 1.7,
   "color": {
    "x": 0.22,
    "y": 0.21,
    "z": 0.2
   },
   "last_color": {
    "x": 0.12,
    "y": 0.12,
    "z": 0.12
   },
   "clear": 0.35,
   "texture": "fx_smoke.png",
   "turned": true,
   "spin": 20,
   "wind": 0.5,
   "rise": 0.35
  }
 ]
}