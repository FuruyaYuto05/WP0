#pragma once
#include "BaseScene.h"

class Sprite;

class TitleScene : public BaseScene {
public:
	void Initialize() override;
	void Finalize() override;
	void Update() override;
	void Draw() override;
private:
	Sprite* titleSprite_ = nullptr;
};
