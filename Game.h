#pragma once
#include "Framework.h"
#include "Animation.h"
#include "Sound.h"
#include <vector>
class Camera; class ParticleEmitter; class Object3d; class Model; class Sprite;
class Game : public Framework {
public:
	void Initialize() override; void Finalize() override; void Update() override; void Draw() override;
private:
	SoundData soundData_{}; Camera* camera_ = nullptr; ParticleEmitter* particleEmitter_ = nullptr; Object3d* object3d1_ = nullptr; Object3d* object3d2_ = nullptr; Model* animatedModel_ = nullptr; Sprite* sprite_ = nullptr; std::vector<Sprite*> sprites_; Animation animation_{}; float animationTime_ = 0.0f;
};
