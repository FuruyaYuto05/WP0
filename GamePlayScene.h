#pragma once

#include "BaseScene.h"
#include "Animation.h"
#include "Sound.h"
#include "Object3dCommon.h"
#include <vector>

class Camera;
class ParticleEmitter;
class Object3d;
class Model;
class Sprite;

class GamePlayScene : public BaseScene {
public:
	void Initialize() override;
	void Finalize() override;
	void Update() override;
	void Draw() override;

private:
	Object3dCommon* object3dCommon_ = nullptr;
	SoundData soundData_{};
	Camera* camera_ = nullptr;
	ParticleEmitter* particleEmitter_ = nullptr;
	Object3d* object3d1_ = nullptr;
	Object3d* object3d2_ = nullptr;
	Model* animatedModel_ = nullptr;
	Sprite* sprite_ = nullptr;
	std::vector<Sprite*> sprites_;
	Animation animation_{};
	float animationTime_ = 0.0f;
};
