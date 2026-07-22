#include "Framework.h"
#include "WinApp.h"
#include "Input.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include "ImGuiManager.h"
#include "SpriteCommon.h"
#include "Object3dCommon.h"
#include "TextureManager.h"
#include "ModelManager.h"
#include "ParticleManager.h"
#include <cassert>
#include <mfapi.h>
#pragma comment(lib, "mfplat.lib")
void Framework::Run() { Initialize(); while (!IsEndRequest()) { Update(); if (!IsEndRequest()) { Draw(); } } Finalize(); }
void Framework::Initialize() {
	winApp_ = new WinApp(); winApp_->Initialize(); input_ = new Input(); input_->Initialize(winApp_);
	assert(SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET)));
	sound_ = new Sound(); sound_->Initialize();
	dxCommon_ = new DirectXCommon(); dxCommon_->Initialize(winApp_);
	srvManager_ = new SrvManager(); srvManager_->Initialize(dxCommon_);
	imguiManager_ = new ImGuiManager(); imguiManager_->Initialize(winApp_, dxCommon_, srvManager_);
	TextureManager::GetInstance()->Initialize(dxCommon_, srvManager_); ModelManager::GetInstance()->Initialize(dxCommon_, srvManager_); ParticleManager::GetInstance()->Initialize(dxCommon_, srvManager_);
	spriteCommon_ = new SpriteCommon(); spriteCommon_->Initialize(dxCommon_); object3dCommon_ = new Object3dCommon(); object3dCommon_->Initialize(dxCommon_);
}
void Framework::Update() { if (winApp_->ProcessMessage()) { endRequest_ = true; return; } input_->Update(); imguiManager_->Begin(); }
void Framework::Finalize() {
	delete object3dCommon_; delete spriteCommon_; ParticleManager::GetInstance()->Finalize(); TextureManager::GetInstance()->Finalize(); ModelManager::GetInstance()->Finalize();
	imguiManager_->Finalize(); delete imguiManager_; delete srvManager_; delete dxCommon_; sound_->Finalize(); delete sound_; MFShutdown(); delete input_; winApp_->Finalize(); delete winApp_;
}
