#pragma once
#include "Sound.h"
class WinApp; class Input; class DirectXCommon; class SrvManager; class ImGuiManager; class SpriteCommon; class Object3dCommon;
class Framework {
public:
	virtual ~Framework() = default;
	void Run();
	virtual void Initialize();
	virtual void Finalize();
	virtual void Update();
	virtual void Draw() = 0;
	bool IsEndRequest() const { return endRequest_; }
protected:
	WinApp* winApp_ = nullptr; Input* input_ = nullptr; DirectXCommon* dxCommon_ = nullptr;
	SrvManager* srvManager_ = nullptr; ImGuiManager* imguiManager_ = nullptr; Sound* sound_ = nullptr;
	SpriteCommon* spriteCommon_ = nullptr; Object3dCommon* object3dCommon_ = nullptr;
	bool endRequest_ = false;
};
